// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/ProjectStore.h"

#include "engine/theory/time/Meter.h"
#include "plugin/audio/PlaybackSettings.h"
#include "plugin/audio/TransportText.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

session::SectionId previousOrFirst(const session::Session& session, const std::size_t removedIndex)
{
    const auto previous = removedIndex > 0 ? removedIndex - 1 : 0;
    return session.sections[std::min(previous, session.sections.size() - 1)].id;
}

session::SectionId existingOrFirst(const session::Session& session, const session::SectionId current)
{
    return session::indexOf(session, current) ? current : session.sections.front().id;
}

session::SectionId currentSectionAfterUndoOrRedo(const session::Session& session,
                                                 const session::ChangedSection& changed)
{
    return session::indexOf(session, changed.id) ? changed.id : previousOrFirst(session, changed.index);
}

void openSectionIn(ProjectState& project, const session::SectionId id)
{
    if (id != project.currentSectionId && session::indexOf(project.history.session(), id))
    {
        project.history.endPendingEdit(session::PendingEditKind::CancelledAtEnd);
        project.currentSectionId = id;
    }
}

void openAfterUndoOrRedo(ProjectState& project, const std::optional<session::StepChange>& change)
{
    if (change && change->section)
    {
        openSectionIn(project, currentSectionAfterUndoOrRedo(project.history.session(), *change->section));
    }
}

ProjectState projectStateFrom(SavedProject saved)
{
    ProjectState project{.history = session::History(std::move(saved.session)),
                         .recording = std::move(saved.recording),
                         .settings = std::move(saved.settings)};
    project.currentSectionId = existingOrFirst(project.history.session(), saved.currentSectionId);
    return project;
}

bool isValid(const PlaybackSettings& settings)
{
    return isInternalTempo(settings.internalBpm) && theory::isValid(settings.internalSignature);
}

bool isSameSession(const std::shared_ptr<const session::Session>& first,
                   const std::shared_ptr<const session::Session>& second)
{
    return first == second || *first == *second;
}

// Opening a section is navigation, so it needs no save.
// Pending edits can change the session many times, so only the result needs a save.
bool needsSave(const ProjectState& before, const ProjectState& after)
{
    return !isSameSession(before.history.committedSession(), after.history.committedSession()) ||
           before.recording != after.recording || before.settings != after.settings;
}

bool needsUpdate(const ProjectState& before, const ProjectState& after)
{
    return needsSave(before, after) || !isSameSession(before.history.shared(), after.history.shared()) ||
           before.history.stepNames() != after.history.stepNames() ||
           before.currentSectionId != after.currentSectionId ||
           before.scaleRankingRecordedChords != after.scaleRankingRecordedChords;
}

} // namespace

const session::Section& currentSectionIn(const ProjectState& project)
{
    return session::existingSection(project.history.session(), project.currentSectionId);
}

const session::Section& committedCurrentSectionIn(const ProjectState& project)
{
    return session::existingSection(*project.history.committedSession(), project.currentSectionId);
}

const PlaybackSettings& playbackSettingsIn(const ProjectState& project)
{
    return project.settings.playbackSettings;
}

SavedProject projectToSave(const ProjectState& project)
{
    return {.session = project.history.sessionToSave(),
            .currentSectionId = project.currentSectionId,
            .recording = project.recording,
            .settings = project.settings};
}

ProjectStore::ProjectStore(Callbacks callbacks) : callbacks_(std::move(callbacks)) {}

bool ProjectStore::changeProject(const std::function<void(ProjectState&)>& change)
{
    bool updateNeeded = false;
    bool saveNeeded = false;
    {
        const juce::ScopedLock lock(lock_);
        const auto before = project_;
        change(project_);
        updateNeeded = needsUpdate(before, project_);
        saveNeeded = needsSave(before, project_);
    }
    if (saveNeeded)
    {
        callbacks_.onSaveNeeded();
    }
    if (updateNeeded)
    {
        callbacks_.onUpdateNeeded();
    }
    return updateNeeded;
}

void ProjectStore::load(SavedProject saved)
{
    {
        const juce::ScopedLock lock(lock_);
        project_ = projectStateFrom(std::move(saved));
    }
    callbacks_.onUpdateNeeded();
}

void ProjectStore::startNewSession()
{
    changeProject([](ProjectState& project) { project = projectStateFrom(newProject()); });
}

void ProjectStore::openSection(const session::SectionId id)
{
    changeProject([id](ProjectState& project) { openSectionIn(project, id); });
}

void ProjectStore::editSessionWith(const std::string_view stepName,
                                   const std::function<void(session::Session&)>& change)
{
    changeProject(
        [stepName, &change](ProjectState& project)
        {
            const auto currentIndex = *session::indexOf(project.history.session(), project.currentSectionId);
            project.history.edit(stepName, change);
            if (!session::indexOf(project.history.session(), project.currentSectionId))
            {
                project.currentSectionId = previousOrFirst(project.history.session(), currentIndex);
            }
        });
}

void ProjectStore::addAndOpenSection(const std::string_view stepName,
                                     const std::function<std::optional<std::size_t>(session::Session&)>& add)
{
    changeProject(
        [stepName, &add](ProjectState& project)
        {
            // An edit runs twice while a shape is tried, which would give the new section two ids.
            project.history.endPendingEdit(session::PendingEditKind::CancelledAtEnd);
            std::optional<std::size_t> added;
            project.history.edit(stepName, [&add, &added](session::Session& session) { added = add(session); });
            if (added)
            {
                project.currentSectionId = project.history.session().sections[*added].id;
            }
        });
}

void ProjectStore::startPendingEdit(const std::string_view stepName, const session::PendingEditKind kind)
{
    changeProject([stepName, kind](ProjectState& project) { project.history.startPendingEdit(stepName, kind); });
}

void ProjectStore::changePendingEdit(const session::PendingEditKind kind,
                                     const std::function<void(session::Section&)>& change)
{
    changeProject(
        [kind, &change](ProjectState& project)
        {
            const auto changeCurrentSection = [&project, &change](session::Session& session)
            { change(session.sections[*session::indexOf(session, project.currentSectionId)]); };
            project.history.changePendingEdit(kind, changeCurrentSection);
        });
}

void ProjectStore::endPendingEdit(const session::PendingEditKind kind)
{
    changeProject([kind](ProjectState& project) { project.history.endPendingEdit(kind); });
}

void ProjectStore::keepEditInsteadOfCancelling()
{
    changeProject([](ProjectState& project) { project.history.keepEditInsteadOfCancelling(); });
}

void ProjectStore::undo()
{
    changeProject([](ProjectState& project) { openAfterUndoOrRedo(project, project.history.undo()); });
}

void ProjectStore::redo()
{
    changeProject([](ProjectState& project) { openAfterUndoOrRedo(project, project.history.redo()); });
}

void ProjectStore::changeRecording(const std::function<void(session::Recording&)>& change)
{
    // Stopping or clearing a take changes the window even when the stored recording stays the same.
    const bool updated = changeProject([&change](ProjectState& project) { change(project.recording); });
    if (!updated)
    {
        callbacks_.onUpdateNeeded();
    }
}

void ProjectStore::changeSettings(const std::function<void(ProjectSettings&)>& change)
{
    changeProject(
        [&change](ProjectState& project)
        {
            auto settings = project.settings;
            change(settings);
            if (!isValid(settings.playbackSettings))
            {
                return;
            }
            if (settings.instrument != project.settings.instrument)
            {
                project.history.endPendingEdit(session::PendingEditKind::CancelledAtEnd);
            }
            project.settings = std::move(settings);
        });
}

void ProjectStore::changeScaleAndRankingSource(const std::string_view stepName, const theory::Scale& scale,
                                               ScaleRankingSource rankingSource)
{
    changeProject(
        [&](ProjectState& project)
        {
            project.history.edit(stepName, [&scale](session::Session& session) { session.scale = scale; });
            project.settings.scaleRankingSections = std::move(rankingSource.sections);
            project.scaleRankingRecordedChords = std::move(rankingSource.recordedChords);
        });
}

} // namespace guitarcomposer::plugin

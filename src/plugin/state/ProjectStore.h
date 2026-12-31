// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/Chord.h"
#include "engine/session/History.h"
#include "engine/session/Recording.h"
#include "engine/session/Session.h"
#include "engine/theory/scales/Scale.h"
#include "plugin/chords/ScaleRanking.h"
#include "plugin/state/SavedProject.h"

#include <cstddef>
#include <functional>
#include <juce_core/juce_core.h>
#include <optional>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

struct ProjectState
{
    session::History history;
    /// Always names a section in the session.
    session::SectionId currentSectionId = history.session().sections.front().id;
    session::Recording recording{};
    ProjectSettings settings{};
    /// Not saved with the project.
    std::optional<std::vector<progression::Chord>> scaleRankingRecordedChords{};
};

[[nodiscard]] const session::Section& currentSectionIn(const ProjectState& project);
/// Leaves out every pending edit.
[[nodiscard]] const session::Section& committedCurrentSectionIn(const ProjectState& project);
[[nodiscard]] const PlaybackSettings& playbackSettingsIn(const ProjectState& project);
[[nodiscard]] SavedProject projectToSave(const ProjectState& project);

/// Readers and changes run under the store's lock.
class ProjectStore
{
  public:
    /// Called without the lock, on the thread that made the change.
    struct Callbacks
    {
        std::function<void()> onUpdateNeeded;
        std::function<void()> onSaveNeeded;
    };

    explicit ProjectStore(Callbacks callbacks);

    template <typename Reader> auto read(const Reader& reader) const
    {
        const juce::ScopedLock lock(lock_);
        return reader(std::as_const(project_));
    }

    void load(SavedProject saved);
    /// Resets the whole project and clears the undo history.
    void startNewSession();

    /// Leaving a section ends a pending session::PendingEditKind::CancelledAtEnd edit.
    void openSection(session::SectionId id);
    /// Runs \p change twice while a session::PendingEditKind::CancelledAtEnd edit is pending, so both runs must do the
    /// same.
    template <typename Change> auto editSession(std::string_view stepName, Change&& change);
    /// \p add returns the index of the added section.
    /// Ends a pending session::PendingEditKind::CancelledAtEnd edit.
    void addAndOpenSection(std::string_view stepName,
                           const std::function<std::optional<std::size_t>(session::Session&)>& add);
    void startPendingEdit(std::string_view stepName, session::PendingEditKind kind);
    /// Can run \p change twice, so both runs must do the same.
    void changePendingEdit(session::PendingEditKind kind, const std::function<void(session::Section&)>& change);
    void endPendingEdit(session::PendingEditKind kind);
    void keepEditInsteadOfCancelling();
    void undo();
    void redo();

    void changeRecording(const std::function<void(session::Recording&)>& change);
    /// A changed tuning or capo ends a pending session::PendingEditKind::CancelledAtEnd edit.
    /// An invalid tempo or time signature leaves every setting unchanged.
    void changeSettings(const std::function<void(ProjectSettings&)>& change);
    void changeScaleAndRankingSource(std::string_view stepName, const theory::Scale& scale,
                                     ScaleRankingSource rankingSource);

  private:
    /// Returns whether an update was needed.
    bool changeProject(const std::function<void(ProjectState&)>& change);
    void editSessionWith(std::string_view stepName, const std::function<void(session::Session&)>& change);

    Callbacks callbacks_;
    mutable juce::CriticalSection lock_;
    ProjectState project_;
};

template <typename Change> auto ProjectStore::editSession(const std::string_view stepName, Change&& change)
{
    using Result = std::invoke_result_t<Change&, session::Session&>;
    if constexpr (std::is_void_v<Result>)
    {
        editSessionWith(stepName, change);
    }
    else
    {
        Result result{};
        editSessionWith(stepName, [&change, &result](session::Session& session) { result = change(session); });
        return result;
    }
}

} // namespace guitarcomposer::plugin

// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/ProjectStore.h"

#include "SessionTestData.h"
#include "StateTestData.h"
#include "TestHelpers.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <future>
#include <limits>
#include <string_view>
#include <utility>
#include <vector>

using namespace guitarcomposer::plugin;

namespace
{

using guitarcomposer::session::newSectionId;
using guitarcomposer::session::PendingEditKind;
using guitarcomposer::session::Recording;
using guitarcomposer::session::Section;
using guitarcomposer::session::SectionId;
using guitarcomposer::session::Session;
using testdata::key;
namespace theory = guitarcomposer::theory;

constexpr auto kStep = "Edit";
constexpr std::int32_t kLoadCount = 200;
constexpr std::chrono::seconds kReadTimeout{5};
const Recording kRecording{.notes = {{.startBeats = 0.0, .durationBeats = 1.0, .note = 60}}};

SavedProject projectWithSections(const std::size_t count)
{
    auto project = newProject();
    while (project.session.sections.size() < count)
    {
        guitarcomposer::session::addSection(project.session);
    }
    return project;
}

struct StoreHarness
{
    explicit StoreHarness(const std::size_t sectionCount = 1)
    {
        store.load(projectWithSections(sectionCount));
        updateCount = 0;
    }

    [[nodiscard]] Session session() const
    {
        return store.read([](const ProjectState& project) { return project.history.session(); });
    }
    [[nodiscard]] SectionId currentSectionId() const
    {
        return store.read([](const ProjectState& project) { return project.currentSectionId; });
    }
    [[nodiscard]] ProjectSettings settings() const
    {
        return store.read([](const ProjectState& project) { return project.settings; });
    }
    [[nodiscard]] guitarcomposer::session::StepNames stepNames() const
    {
        return store.read([](const ProjectState& project) { return project.history.stepNames(); });
    }
    [[nodiscard]] SavedProject saved() const { return store.read(projectToSave); }
    [[nodiscard]] bool hasPendingShapeEdit() const
    {
        return store.read([](const ProjectState& project)
                          { return project.history.hasPendingEdit(PendingEditKind::CancelledAtEnd); });
    }
    [[nodiscard]] bool hasScaleRankingRecordedChords() const
    {
        return store.read([](const ProjectState& project) { return project.scaleRankingRecordedChords.has_value(); });
    }
    [[nodiscard]] SectionId idAt(const std::size_t index) const { return session().sections[index].id; }

    void deleteSectionAt(const std::size_t index)
    {
        store.editSession(kStep, [index](Session& session) { guitarcomposer::session::deleteSection(session, index); });
    }
    void renameSectionAt(const std::size_t index)
    {
        store.editSession(kStep, [index](Session& session) { session.sections[index].name = "Renamed"; });
    }

    std::size_t updateCount = 0;
    std::size_t saveCount = 0;
    ProjectStore store{{.onUpdateNeeded = [this] { ++updateCount; }, .onSaveNeeded = [this] { ++saveCount; }}};
};

void setOnlyChord(Section& section, const std::string_view symbol)
{
    section.slots = {testdata::slot(symbol, testdata::kCommonTimeBarBeats)};
}

void startTriedShapeEdit(ProjectStore& store, const std::string_view symbol)
{
    store.startPendingEdit("Change chord shape", PendingEditKind::CancelledAtEnd);
    store.changePendingEdit(PendingEditKind::CancelledAtEnd,
                            [symbol](Section& section) { setOnlyChord(section, symbol); });
}

void loadNewProject(ProjectStore& store)
{
    store.load(newProject());
}

void startNewSession(ProjectStore& store)
{
    store.startNewSession();
}

guitarcomposer::guitar::Tuning customTuning()
{
    return guitarcomposer::guitar::parseTuning("C2 G2 D3 G3 B3 E4").value();
}

void changeEverySetting(ProjectSettings& settings, const SectionId rankingSection)
{
    settings.instrument = settings.instrument.withTuning(customTuning()).withCapo(3);
    settings.playbackSettings = {.followHost = false,
                                 .internalBpm = 92.5,
                                 .internalSignature = {.numerator = 7, .denominator = 8},
                                 .loopSection = true,
                                 .previewSound = false};
    settings.scaleChordType = ScaleChordType::Sevenths;
    settings.scaleRankingSections = {rankingSection};
}

} // namespace

TEST_CASE("deleting the current section opens the previous one", "[project-store]")
{
    StoreHarness harness(3);
    harness.store.openSection(harness.idAt(2));

    harness.deleteSectionAt(2);

    CHECK(harness.currentSectionId() == harness.idAt(1));
}

TEST_CASE("deleting the current first section opens the new first", "[project-store]")
{
    StoreHarness harness(3);
    const auto second = harness.idAt(1);

    harness.deleteSectionAt(0);

    CHECK(harness.currentSectionId() == second);
}

TEST_CASE("deleting another section keeps the current one", "[project-store]")
{
    StoreHarness harness(3);
    const auto current = harness.idAt(2);
    harness.store.openSection(current);

    harness.deleteSectionAt(0);

    CHECK(harness.currentSectionId() == current);
}

TEST_CASE("undo opens the section it changed", "[project-store]")
{
    StoreHarness harness(3);
    harness.renameSectionAt(2);

    harness.store.undo();

    CHECK(harness.currentSectionId() == harness.idAt(2));
}

TEST_CASE("adding a section opens it with one update and one save", "[project-store]")
{
    StoreHarness harness(2);

    harness.store.addAndOpenSection(kStep, [](Session& session)
                                    { return guitarcomposer::session::duplicateSection(session, 0); });

    REQUIRE(harness.session().sections.size() == 3);
    CHECK(harness.currentSectionId() == harness.idAt(1));
    CHECK(harness.updateCount == 1);
    CHECK(harness.saveCount == 1);
}

TEST_CASE("adding a section to a full session keeps the current one", "[project-store]")
{
    StoreHarness harness(guitarcomposer::session::kMaxSections);
    const auto before = harness.currentSectionId();

    harness.store.addAndOpenSection(kStep,
                                    [](Session& session) { return guitarcomposer::session::addSection(session); });

    CHECK(harness.session().sections.size() == guitarcomposer::session::kMaxSections);
    CHECK(harness.currentSectionId() == before);
    CHECK(harness.updateCount == 0);
}

TEST_CASE("adding a section cancels a tried shape", "[project-store]")
{
    StoreHarness harness;
    startTriedShapeEdit(harness.store, "C");

    harness.store.addAndOpenSection(kStep,
                                    [](Session& session) { return guitarcomposer::session::addSection(session); });

    CHECK_FALSE(harness.hasPendingShapeEdit());
    CHECK(harness.session().sections[0].slots.empty());
    CHECK(harness.currentSectionId() == harness.idAt(1));
}

TEST_CASE("undoing an added current section opens the previous one", "[project-store]")
{
    StoreHarness harness(2);
    harness.store.editSession(kStep, [](Session& session) { guitarcomposer::session::addSection(session); });
    harness.store.openSection(harness.idAt(2));

    harness.store.undo();

    CHECK(harness.currentSectionId() == harness.idAt(1));
}

TEST_CASE("redoing a delete of the current section opens the previous one", "[project-store]")
{
    StoreHarness harness(3);
    harness.deleteSectionAt(1);
    harness.store.undo();
    harness.store.openSection(harness.idAt(1));

    harness.store.redo();

    CHECK(harness.currentSectionId() == harness.idAt(0));
}

TEST_CASE("redoing a delete of the current first section opens the new first", "[project-store]")
{
    StoreHarness harness(2);
    const auto second = harness.idAt(1);
    harness.deleteSectionAt(0);
    harness.store.undo();
    harness.store.openSection(harness.idAt(0));

    harness.store.redo();

    CHECK(harness.currentSectionId() == second);
}

TEST_CASE("undo that changed no section keeps the current one", "[project-store]")
{
    StoreHarness harness(2);
    harness.store.editSession(kStep, [](Session& session)
                              { session.scale = key(theory::Letter::E, theory::kNatural, "aeolian"); });
    const auto current = harness.idAt(1);
    harness.store.openSection(current);

    harness.store.undo();

    CHECK(harness.currentSectionId() == current);
}

TEST_CASE("loading a session without the saved current section opens the first", "[project-store]")
{
    StoreHarness harness;
    auto loaded = projectWithSections(2);
    loaded.currentSectionId = newSectionId();

    harness.store.load(loaded);

    CHECK(harness.currentSectionId() == loaded.session.sections.front().id);
}

TEST_CASE("loading or starting a new session clears undo and redo", "[project-store]")
{
    const auto replaceSession = GENERATE(&loadNewProject, &startNewSession);
    StoreHarness harness(2);
    harness.renameSectionAt(0);
    harness.renameSectionAt(1);
    harness.store.undo();

    replaceSession(harness.store);

    CHECK(harness.stepNames() == guitarcomposer::session::StepNames{});
}

TEST_CASE("loading or starting a new session drops a pending edit", "[project-store]")
{
    const auto replaceSession = GENERATE(&loadNewProject, &startNewSession);
    const auto kind = GENERATE(PendingEditKind::KeptAtEnd, PendingEditKind::CancelledAtEnd);
    const auto change = [](Section& section) { setOnlyChord(section, "C"); };
    StoreHarness harness;
    harness.store.startPendingEdit(kStep, kind);
    harness.store.changePendingEdit(kind, change);

    replaceSession(harness.store);
    const auto replaced = harness.session();
    harness.store.changePendingEdit(kind, change);
    harness.store.endPendingEdit(kind);

    CHECK(replaced.sections[0].slots.empty());
    CHECK(harness.session() == replaced);
    CHECK(harness.stepNames() == guitarcomposer::session::StepNames{});
}

TEST_CASE("opening an unknown section keeps the current one", "[project-store]")
{
    StoreHarness harness(2);
    const auto current = harness.currentSectionId();

    harness.store.openSection(newSectionId());

    CHECK(harness.currentSectionId() == current);
}

TEST_CASE("opening another section cancels a tried shape", "[project-store]")
{
    StoreHarness harness(2);
    const auto before = harness.session();
    startTriedShapeEdit(harness.store, "C");

    harness.store.openSection(harness.idAt(1));

    CHECK_FALSE(harness.hasPendingShapeEdit());
    CHECK(harness.session() == before);
}

TEST_CASE("undo in another section cancels a tried shape", "[project-store]")
{
    StoreHarness harness(2);
    harness.renameSectionAt(1);
    const auto before = harness.session();
    startTriedShapeEdit(harness.store, "C");

    harness.store.undo();

    CHECK(harness.currentSectionId() == harness.idAt(1));
    CHECK_FALSE(harness.hasPendingShapeEdit());
    harness.store.redo();
    CHECK(harness.session() == before);
}

TEST_CASE("a changed tuning or capo cancels a tried shape", "[project-store]")
{
    const auto changeInstrument = GENERATE(
        as<std::function<void(SongInstrument&)>>{},
        [](SongInstrument& instrument) { instrument = instrument.withTuning(customTuning()); },
        [](SongInstrument& instrument) { instrument = instrument.withCapo(3); });
    StoreHarness harness;
    const auto before = harness.session();
    startTriedShapeEdit(harness.store, "C");

    harness.store.changeSettings([&changeInstrument](ProjectSettings& settings)
                                 { changeInstrument(settings.instrument); });

    CHECK_FALSE(harness.hasPendingShapeEdit());
    CHECK(harness.session() == before);
}

TEST_CASE("choosing the tuning and capo already set keeps a tried shape", "[project-store]")
{
    StoreHarness harness;
    startTriedShapeEdit(harness.store, "C");
    const auto tried = harness.session();

    harness.store.changeSettings(
        [](ProjectSettings& settings)
        { settings.instrument = settings.instrument.withTuning(settings.instrument.tuning()).withCapo(0); });

    CHECK(harness.hasPendingShapeEdit());
    CHECK(harness.session() == tried);
}

TEST_CASE("a pending edit changes only the current section", "[project-store]")
{
    StoreHarness harness(2);
    const auto firstSection = harness.session().sections[0];
    harness.store.openSection(harness.idAt(1));

    harness.store.startPendingEdit(kStep, PendingEditKind::KeptAtEnd);
    harness.store.changePendingEdit(PendingEditKind::KeptAtEnd, [](Section& section) { section.name = "Pending"; });

    CHECK(harness.session().sections[0] == firstSection);
    CHECK(harness.session().sections[1].name == "Pending");
}

TEST_CASE("an edit returns what its change returns", "[project-store]")
{
    StoreHarness harness;

    CHECK(harness.store.editSession(kStep, [](Session& session)
                                    { return guitarcomposer::session::addSection(session); }) == 1);
}

TEST_CASE("each session change asks for one update and one save", "[project-store]")
{
    const auto changeSession = GENERATE(
        as<std::function<void(StoreHarness&)>>{}, [](StoreHarness& harness) { harness.renameSectionAt(0); },
        [](StoreHarness& harness) { harness.store.undo(); }, [](StoreHarness& harness) { harness.store.redo(); },
        [](StoreHarness& harness) { harness.store.startNewSession(); });
    StoreHarness harness;
    for (const std::string_view name : {"A", "B"})
    {
        harness.store.editSession(kStep, [name](Session& session) { session.sections[0].name = name; });
    }
    harness.store.undo();
    harness.updateCount = 0;
    harness.saveCount = 0;

    changeSession(harness);

    CHECK(harness.updateCount == 1);
    CHECK(harness.saveCount == 1);
}

TEST_CASE("an action that changes nothing asks for nothing", "[project-store]")
{
    StoreHarness harness;

    harness.store.editSession(kStep, [](Session&) {});
    harness.store.undo();
    harness.store.openSection(harness.currentSectionId());

    CHECK(harness.updateCount == 0);
    CHECK(harness.saveCount == 0);
}

TEST_CASE("opening another section asks for an update without a save", "[project-store]")
{
    StoreHarness harness(2);

    harness.store.openSection(harness.idAt(1));

    CHECK(harness.updateCount == 1);
    CHECK(harness.saveCount == 0);
}

TEST_CASE("loading a project asks for an update without a save", "[project-store]")
{
    StoreHarness harness;

    harness.store.load(projectWithSections(2));

    CHECK(harness.updateCount == 1);
    CHECK(harness.saveCount == 0);
}

TEST_CASE("a pending edit asks for one save when it is kept", "[project-store]")
{
    StoreHarness harness;
    harness.store.startPendingEdit(kStep, PendingEditKind::KeptAtEnd);
    for (const std::string_view symbol : {"C", "G"})
    {
        harness.updateCount = 0;
        harness.store.changePendingEdit(PendingEditKind::KeptAtEnd,
                                        [symbol](Section& section) { setOnlyChord(section, symbol); });
        CHECK(harness.updateCount > 0);
    }
    CHECK(harness.saveCount == 0);
    harness.updateCount = 0;

    harness.store.endPendingEdit(PendingEditKind::KeptAtEnd);

    CHECK(harness.updateCount > 0);
    CHECK(harness.saveCount == 1);
}

TEST_CASE("a tried shape asks for a save only when it is kept", "[project-store]")
{
    const bool kept = GENERATE(true, false);
    StoreHarness harness;
    startTriedShapeEdit(harness.store, "C");
    CHECK(harness.updateCount > 0);
    harness.updateCount = 0;

    if (kept)
    {
        harness.store.keepEditInsteadOfCancelling();
    }
    harness.store.endPendingEdit(PendingEditKind::CancelledAtEnd);

    CHECK(harness.updateCount > 0);
    CHECK(harness.saveCount == (kept ? 1 : 0));
    CHECK(harness.session().sections[0].slots.empty() != kept);
}

TEST_CASE("keeping a second tried shape asks for an update", "[project-store]")
{
    StoreHarness harness;
    startTriedShapeEdit(harness.store, "C");
    harness.store.keepEditInsteadOfCancelling();
    startTriedShapeEdit(harness.store, "D");
    harness.updateCount = 0;

    harness.store.keepEditInsteadOfCancelling();

    CHECK(harness.updateCount == 1);
}

TEST_CASE("saving during a tried shape saves the session from before it", "[project-store]")
{
    StoreHarness harness;
    const auto before = harness.session();

    startTriedShapeEdit(harness.store, "C");

    CHECK(harness.saved().session == before);
}

TEST_CASE("changed settings ask for one update and one save", "[project-store]")
{
    StoreHarness harness;
    const auto section = harness.idAt(0);
    const auto change = [section](ProjectSettings& settings) { changeEverySetting(settings, section); };

    harness.store.changeSettings(change);
    CHECK(harness.updateCount == 1);
    CHECK(harness.saveCount == 1);

    harness.store.changeSettings(change);
    CHECK(harness.updateCount == 1);
    CHECK(harness.saveCount == 1);
}

TEST_CASE("an invalid tempo or time signature changes no settings", "[project-store]")
{
    const auto invalid = GENERATE(PlaybackSettings{.internalBpm = 0.0},
                                  PlaybackSettings{.internalBpm = std::numeric_limits<double>::quiet_NaN()},
                                  PlaybackSettings{.internalSignature = {.numerator = 7, .denominator = 9}});
    StoreHarness harness;
    const auto before = harness.settings();

    harness.store.changeSettings([&invalid](ProjectSettings& settings) { settings.playbackSettings = invalid; });

    CHECK(harness.settings() == before);
    CHECK(harness.updateCount == 0);
    CHECK(harness.saveCount == 0);
}

TEST_CASE("setting the same recording again asks for an update but no save", "[project-store]")
{
    StoreHarness harness;
    const auto setRecording = [](Recording& recording) { recording = kRecording; };

    harness.store.changeRecording(setRecording);
    CHECK(harness.saved().recording == kRecording);
    CHECK(harness.updateCount == 1);
    CHECK(harness.saveCount == 1);

    harness.store.changeRecording(setRecording);
    CHECK(harness.updateCount == 2);
    CHECK(harness.saveCount == 1);
}

TEST_CASE("changing the scale and ranking source asks for one update and one save", "[project-store]")
{
    StoreHarness harness(2);
    const auto scale = key(theory::Letter::G, theory::kNatural, "major");

    harness.store.changeScaleAndRankingSource(
        kStep, scale, {.sections = {harness.idAt(1)}, .recordedChords = std::vector{testdata::chordNamed("Em")}});

    CHECK(harness.session().scale == scale);
    CHECK(harness.settings().scaleRankingSections == std::vector{harness.idAt(1)});
    CHECK(harness.hasScaleRankingRecordedChords());
    CHECK(harness.updateCount == 1);
    CHECK(harness.saveCount == 1);

    harness.store.undo();

    CHECK_FALSE(harness.session().scale);
    CHECK_FALSE(harness.stepNames().undo);
}

TEST_CASE("ranking by sections or loading a project ends ranking by recorded chords", "[project-store]")
{
    StoreHarness harness;
    const auto scale = key(theory::Letter::G, theory::kNatural, "major");
    harness.store.changeScaleAndRankingSource(
        kStep, scale, {.sections = {}, .recordedChords = std::vector{testdata::chordNamed("Em")}});
    harness.updateCount = 0;
    harness.saveCount = 0;

    SECTION("ranking by the same sections")
    {
        harness.store.changeScaleAndRankingSource(kStep, scale, {});
    }
    SECTION("loading")
    {
        harness.store.load(newProject());
    }

    CHECK_FALSE(harness.hasScaleRankingRecordedChords());
    CHECK(harness.updateCount == 1);
    CHECK(harness.saveCount == 0);
}

TEST_CASE("loading back a saved project gives every saved value", "[project-store]")
{
    StoreHarness original(2);
    original.store.editSession(kStep, [](Session& session) { setOnlyChord(session.sections[0], "Em"); });
    original.store.openSection(original.idAt(1));
    original.store.changeRecording([](Recording& recording) { recording = kRecording; });
    original.store.changeSettings([section = original.idAt(1)](ProjectSettings& settings)
                                  { changeEverySetting(settings, section); });

    StoreHarness reopened;
    reopened.store.load(testdata::restoredFrom(*projectXml(original.saved())));

    CHECK(reopened.session() == original.session());
    CHECK(reopened.currentSectionId() == original.currentSectionId());
    CHECK(reopened.saved().recording == kRecording);
    CHECK(reopened.settings() == original.settings());
}

TEST_CASE("a read during a load finds its current section in its session", "[project-store]")
{
    StoreHarness harness;
    const auto loads = std::async(std::launch::async,
                                  [&harness]
                                  {
                                      for (std::int32_t load = 0; load < kLoadCount; ++load)
                                      {
                                          harness.store.load(projectWithSections(2));
                                      }
                                  });

    bool alwaysFound = true;
    while (loads.wait_for(std::chrono::seconds{0}) != std::future_status::ready)
    {
        const auto [session, current] = harness.store.read(
            [](const ProjectState& project) { return std::pair(project.history.shared(), project.currentSectionId); });
        alwaysFound = alwaysFound && guitarcomposer::session::indexOf(*session, current).has_value();
    }
    CHECK(alwaysFound);
}

TEST_CASE("another thread can save during each callback", "[project-store]")
{
    std::vector<std::future<SavedProject>> saves;
    std::size_t savedInTimeCount = 0;
    const auto saveOnOtherThread = [&](const ProjectStore& store)
    {
        saves.push_back(std::async(std::launch::async, [&store] { return store.read(projectToSave); }));
        if (saves.back().wait_for(kReadTimeout) == std::future_status::ready)
        {
            ++savedInTimeCount;
        }
    };
    ProjectStore store(
        {.onUpdateNeeded = [&] { saveOnOtherThread(store); }, .onSaveNeeded = [&] { saveOnOtherThread(store); }});

    store.changeSettings([](ProjectSettings& settings) { settings.playbackSettings.loopSection = true; });

    CHECK(savedInTimeCount == 2);
}

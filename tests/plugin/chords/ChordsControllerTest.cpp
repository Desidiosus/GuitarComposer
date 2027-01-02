// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordsController.h"

#include "SessionTestData.h"
#include "plugin/state/ProjectStore.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace guitarcomposer::plugin;
using namespace testdata;
namespace progression = guitarcomposer::progression;
namespace session = guitarcomposer::session;

namespace
{

constexpr auto kStep = "Edit";
constexpr auto kNewName = "Renamed";

SavedProject projectWith(std::vector<session::Section> sections)
{
    auto project = newProject();
    project.session = withSectionIds({.sections = std::move(sections)});
    project.currentSectionId = project.session.sections.front().id;
    return project;
}

struct ControllerHarness
{
    explicit ControllerHarness(std::vector<session::Section> sections) { store.load(projectWith(std::move(sections))); }

    [[nodiscard]] session::Session session() const
    {
        return store.read([](const ProjectState& project) { return project.history.session(); });
    }
    [[nodiscard]] session::SectionId idAt(const std::size_t index) const { return session().sections[index].id; }
    [[nodiscard]] session::SectionId currentSectionId() const
    {
        return store.read([](const ProjectState& project) { return project.currentSectionId; });
    }
    [[nodiscard]] session::Section currentSection() const
    {
        return store.read([](const ProjectState& project) { return currentSectionIn(project); });
    }
    [[nodiscard]] std::vector<session::SectionId> selectedSections() const { return selectionAtLastUpdate.sections; }
    [[nodiscard]] std::optional<std::string> undoStepName() const
    {
        return store.read([](const ProjectState& project) { return project.history.stepNames().undo; });
    }

    void updateSelection()
    {
        slotsToSelect = controller.updateSelection().or_else([this] { return slotsToSelect; });
        selectionAtLastUpdate = controller.selection();
    }

    void insertChordAtStart(const std::size_t sectionIndex)
    {
        store.editSession(kStep,
                          [sectionIndex](session::Session& session)
                          {
                              auto& slots = session.sections[sectionIndex].slots;
                              slots.insert(slots.begin(), slot("Am", kCommonTimeBarBeats));
                          });
    }

    void finishTyping()
    {
        if (const auto chord = std::exchange(typedChord, std::nullopt))
        {
            store.editSession(kStep, [&chord](session::Session& session)
                              { session.sections.front().slots.push_back(*chord); });
        }
    }

    std::optional<progression::ChordSlot> typedChord;
    ChordsViewSelection selectionAtLastUpdate;
    std::optional<progression::SlotRange> slotsToSelect;
    ProjectStore store{{.onUpdateNeeded = [this] { updateSelection(); }, .onSaveNeeded = [] {}}};
    ChordsController controller{store,
                                {.onEditStart = [this] { finishTyping(); },
                                 .onUpdateNeeded = [this] { updateSelection(); },
                                 .songMeter = [] { return kCommonTime; }}};
};

struct SectionEditCase
{
    std::string stepName;
    std::function<void(ControllerHarness&)> edit;
};

SectionEditCase generateAddingEdit()
{
    return GENERATE(SectionEditCase{"Add section", [](ControllerHarness& harness) { harness.controller.addSection(); }},
                    SectionEditCase{"Duplicate section", [](ControllerHarness& harness)
                                    { harness.controller.duplicateSection(harness.idAt(0)); }},
                    SectionEditCase{"Import MIDI", [](ControllerHarness& harness)
                                    { harness.controller.addImportedSection(fourChords()); }});
}

SectionEditCase generateChangingEdit()
{
    return GENERATE(SectionEditCase{"Rename section", [](ControllerHarness& harness)
                                    { harness.controller.renameSection(harness.idAt(0), kNewName); }},
                    SectionEditCase{"Change role", [](ControllerHarness& harness)
                                    { harness.controller.changeRole(session::SectionRole::Chorus); }},
                    SectionEditCase{"Clear section", [](ControllerHarness& harness)
                                    { harness.controller.clearSection(harness.idAt(0)); }},
                    SectionEditCase{"Delete section", [](ControllerHarness& harness)
                                    { harness.controller.deleteSection(harness.idAt(0)); }});
}

SectionEditCase generateChordEdit()
{
    return GENERATE(
        SectionEditCase{"Add rest", [](ControllerHarness& harness) { harness.controller.addRest({.index = 1}); }},
        SectionEditCase{"Add rest", [](ControllerHarness& harness)
                        { harness.controller.commitTypedChord(fourChords().slots.size(), std::nullopt); }},
        SectionEditCase{"Type chord",
                        [](ControllerHarness& harness) { harness.controller.commitTypedChord(1, std::nullopt); }},
        SectionEditCase{"Type chord", [](ControllerHarness& harness)
                        { harness.controller.commitTypedChord(fourChords().slots.size(), chordNamed("Am")); }},
        SectionEditCase{"Change chord notes",
                        [](ControllerHarness& harness) { harness.controller.changeChordNotes(1, chordNamed("Am")); }},
        SectionEditCase{"Delete chord", [](ControllerHarness& harness) { harness.controller.deleteSlots({1}); }},
        SectionEditCase{"Delete chords", [](ControllerHarness& harness) { harness.controller.deleteSlots({1, 2}); }},
        SectionEditCase{"Cut chords", [](ControllerHarness& harness) { harness.controller.cutSlots({1}); }},
        SectionEditCase{"Double chord lengths", [](ControllerHarness& harness)
                        { harness.controller.multiplySlotLengths({.indices = {1}, .factor = 2.0}); }},
        SectionEditCase{"Halve chord lengths", [](ControllerHarness& harness)
                        { harness.controller.multiplySlotLengths({.indices = {1}, .factor = 0.5}); }});
}

SectionEditCase generateRepeatEdit()
{
    return GENERATE(
        SectionEditCase{"Remove repeat", [](ControllerHarness& harness) { harness.controller.removeRepeat(); }},
        SectionEditCase{"Add endings", [](ControllerHarness& harness) { harness.controller.addOrRemoveEndings(2); }},
        SectionEditCase{"Move repeat sign", [](ControllerHarness& harness)
                        { harness.controller.moveRepeatSign({.kind = SignKind::RepeatEnd, .index = 2}); }});
}

void checkTypedChordIsKept(const SectionEditCase& sectionEdit)
{
    ControllerHarness harness({fourChords(), fourChords()});
    const auto typed = slot("Am", kCommonTimeBarBeats);
    harness.typedChord = typed;

    sectionEdit.edit(harness);

    CHECK(harness.undoStepName() == sectionEdit.stepName);
    harness.store.undo();
    CHECK(harness.session().sections.front().slots.back() == typed);
}

} // namespace

TEST_CASE("adding a section opens it and selects it alone", "[chords-controller]")
{
    const auto adding = generateAddingEdit();
    ControllerHarness harness({fourChords(), fourChords()});
    const auto before = harness.session().sections;
    harness.controller.toggleSectionSelection(harness.idAt(1));

    adding.edit(harness);

    REQUIRE(harness.session().sections.size() == before.size() + 1);
    const auto current = harness.currentSectionId();
    CHECK(current != before[0].id);
    CHECK(current != before[1].id);
    CHECK(harness.selectedSections() == std::vector{current});
}

TEST_CASE("an imported section keeps its chords", "[chords-controller]")
{
    ControllerHarness harness({fourChords()});

    harness.controller.addImportedSection(unevenChords());

    CHECK(harness.currentSection().slots == unevenChords().slots);
}

TEST_CASE("duplicating another section opens a copy of it", "[chords-controller]")
{
    ControllerHarness harness({fourChords(), unevenChords()});

    harness.controller.duplicateSection(harness.idAt(1));

    CHECK(harness.currentSection().slots == unevenChords().slots);
}

TEST_CASE("adding a section keeps a typed chord as its own step", "[chords-controller]")
{
    checkTypedChordIsKept(generateAddingEdit());
}

TEST_CASE("changing a section keeps a typed chord as its own step", "[chords-controller]")
{
    checkTypedChordIsKept(generateChangingEdit());
}

TEST_CASE("opening a section keeps a typed chord", "[chords-controller]")
{
    ControllerHarness harness({fourChords(), fourChords()});
    const auto typed = slot("Am", kCommonTimeBarBeats);
    harness.typedChord = typed;

    harness.controller.openSection(harness.idAt(1));

    CHECK(harness.session().sections.front().slots.back() == typed);
    CHECK(harness.currentSectionId() == harness.idAt(1));
}

TEST_CASE("opening one of the selected sections selects it alone", "[chords-controller]")
{
    const auto opened = GENERATE(std::size_t{0}, std::size_t{1});
    ControllerHarness harness({fourChords(), fourChords()});
    harness.controller.toggleSectionSelection(harness.idAt(1));
    REQUIRE(harness.selectedSections().size() == 2);

    harness.controller.openSection(harness.idAt(opened));

    CHECK(harness.currentSectionId() == harness.idAt(opened));
    CHECK(harness.selectedSections() == std::vector{harness.idAt(opened)});
}

TEST_CASE("a section can't be opened during a resize", "[chords-controller]")
{
    ControllerHarness harness({fourChords(), fourChords()});
    harness.store.startPendingEdit(kStep, session::PendingEditKind::KeptAtEnd);

    harness.controller.openSection(harness.idAt(1));

    CHECK(harness.currentSectionId() == harness.idAt(0));
    CHECK(harness.selectedSections() == std::vector{harness.idAt(0)});
}

TEST_CASE("deleting a selected section drops it from the selection", "[chords-controller]")
{
    ControllerHarness harness({fourChords(), fourChords(), fourChords()});
    const auto first = harness.idAt(0);
    const auto last = harness.idAt(2);
    harness.controller.toggleSectionSelection(harness.idAt(1));
    harness.controller.toggleSectionSelection(last);

    harness.controller.deleteSection(harness.idAt(1));

    CHECK(harness.selectedSections() == std::vector{first, last});
}

TEST_CASE("loading a project drops selected sections that are gone", "[chords-controller]")
{
    ControllerHarness harness({fourChords(), fourChords(), fourChords()});
    harness.controller.toggleSectionSelection(harness.idAt(1));
    harness.controller.toggleSectionSelection(harness.idAt(2));
    auto loaded = harness.store.read(projectToSave);
    loaded.session.sections.pop_back();

    harness.store.load(loaded);

    CHECK(harness.selectedSections() == std::vector{harness.idAt(0), harness.idAt(1)});
}

TEST_CASE("loading another project selects its current section alone", "[chords-controller]")
{
    ControllerHarness harness({fourChords(), fourChords()});
    harness.controller.toggleSectionSelection(harness.idAt(1));

    harness.store.load(projectWith({fourChords()}));

    CHECK(harness.selectedSections() == std::vector{harness.currentSectionId()});
}

TEST_CASE("a role is given to the current section", "[chords-controller]")
{
    ControllerHarness harness({fourChords(), fourChords()});
    harness.controller.openSection(harness.idAt(1));

    harness.controller.changeRole(session::SectionRole::Chorus);

    CHECK_FALSE(harness.session().sections[0].role.has_value());
    CHECK(harness.session().sections[1].role == session::SectionRole::Chorus);
}

TEST_CASE("a section is renamed or cleared without opening it", "[chords-controller]")
{
    ControllerHarness harness({fourChords(), fourChords()});
    const auto other = harness.idAt(1);

    harness.controller.renameSection(other, kNewName);
    harness.controller.clearSection(other);

    const auto changed = harness.session().sections[1];
    CHECK(changed.name == kNewName);
    CHECK(changed.slots.empty());
    CHECK(harness.currentSectionId() == harness.idAt(0));
}

TEST_CASE("undoing a delete brings the section back as the current one", "[chords-controller]")
{
    ControllerHarness harness({fourChords(), fourChords(), fourChords()});
    const auto deleted = harness.idAt(1);
    harness.controller.toggleSectionSelection(harness.idAt(2));
    harness.controller.deleteSection(deleted);

    harness.controller.undo();

    CHECK(harness.idAt(1) == deleted);
    CHECK(harness.currentSectionId() == deleted);
    CHECK(harness.selectedSections() == std::vector{deleted});
}

TEST_CASE("undo that opens another selected section keeps both selected", "[chords-controller]")
{
    ControllerHarness harness({fourChords(), fourChords()});
    const auto first = harness.idAt(0);
    const auto second = harness.idAt(1);
    harness.controller.renameSection(second, kNewName);
    harness.controller.toggleSectionSelection(second);

    harness.controller.undo();

    CHECK(harness.currentSectionId() == second);
    CHECK(harness.selectedSections() == std::vector{first, second});
}

TEST_CASE("the selected chord stays selected when undo or redo moves it", "[chords-controller]")
{
    ControllerHarness harness({fourChords()});
    harness.insertChordAtStart(0);
    harness.controller.setSelectedSlotIndex(2);

    harness.controller.undo();
    CHECK(harness.controller.selection().slotIndex == 1);
    CHECK(harness.slotsToSelect == progression::SlotRange{.first = 1, .count = 1});

    harness.controller.redo();
    CHECK(harness.controller.selection().slotIndex == 2);
    CHECK(harness.slotsToSelect == progression::SlotRange{.first = 2, .count = 1});
}

TEST_CASE("undo that opens another section selects no chord there", "[chords-controller]")
{
    ControllerHarness harness({fourChords(), fourChords()});
    harness.insertChordAtStart(1);
    harness.controller.setSelectedSlotIndex(2);

    harness.controller.undo();

    CHECK(harness.currentSectionId() == harness.idAt(1));
    CHECK_FALSE(harness.slotsToSelect.has_value());
    CHECK_FALSE(harness.controller.selection().slotIndex.has_value());
}

TEST_CASE("the selected chord stays selected when its section is renamed", "[chords-controller]")
{
    ControllerHarness harness({fourChords()});
    harness.controller.setSelectedSlotIndex(2);

    harness.controller.renameSection(harness.currentSectionId(), kNewName);

    CHECK(harness.controller.selection().slotIndex == 2);
}

TEST_CASE("a change that changes nothing still selects its slots", "[chords-controller]")
{
    constexpr progression::SlotRange kSlotsToSelect{.first = 1, .count = 1};
    ControllerHarness harness({fourChords()});

    harness.controller.changeAndSelect([] {}, [kSlotsToSelect] { return kSlotsToSelect; });

    CHECK(harness.slotsToSelect == kSlotsToSelect);
    CHECK(harness.controller.selection().slotIndex == kSlotsToSelect.first);
}

TEST_CASE("undo first removes a chord that is being typed", "[chords-controller]")
{
    ControllerHarness harness({fourChords()});
    harness.controller.changeRole(session::SectionRole::Chorus);
    harness.typedChord = slot("Am", kCommonTimeBarBeats);

    harness.controller.undo();

    CHECK(harness.session().sections.front().slots == fourChords().slots);
    CHECK(harness.session().sections.front().role == session::SectionRole::Chorus);
}

TEST_CASE("a chord edit is one undo step", "[chords-controller]")
{
    const auto chordEdit = generateChordEdit();
    ControllerHarness harness({fourChords()});

    chordEdit.edit(harness);

    CHECK(harness.undoStepName() == chordEdit.stepName);
    CHECK(harness.currentSection().slots != fourChords().slots);
    harness.controller.undo();
    CHECK(harness.currentSection().slots == fourChords().slots);
}

TEST_CASE("a repeat edit is one undo step", "[chords-controller]")
{
    constexpr progression::Repeat kRepeat{.startSlot = 0, .bodySlotCount = 3};
    const auto repeatEdit = generateRepeatEdit();
    ControllerHarness harness({withRepeat(fourChords(), kRepeat)});

    repeatEdit.edit(harness);

    CHECK(harness.undoStepName() == repeatEdit.stepName);
    CHECK(harness.currentSection().repeat != kRepeat);
    harness.controller.undo();
    CHECK(harness.currentSection().repeat == kRepeat);
}

TEST_CASE("endings are removed from a repeat that has them", "[chords-controller]")
{
    ControllerHarness harness(
        {withRepeat(fourChords(), {.startSlot = 0, .bodySlotCount = 2, .firstEndingSlotCount = 1})});

    harness.controller.addOrRemoveEndings(0);

    CHECK(harness.undoStepName() == "Remove endings");
    CHECK_FALSE(session::hasEndings(harness.currentSection()));
}

TEST_CASE("chord edits change only the current section", "[chords-controller]")
{
    ControllerHarness harness({fourChords(), fourChords()});
    harness.controller.openSection(harness.idAt(1));

    harness.controller.deleteSlots({0});

    CHECK(harness.session().sections[0].slots == fourChords().slots);
    CHECK(harness.session().sections[1].slots.size() == fourChords().slots.size() - 1);
}

TEST_CASE("an added rest is selected", "[chords-controller]")
{
    ControllerHarness harness({fourChords()});

    harness.controller.addRest({.index = 2});

    CHECK(progression::isRestAt(harness.currentSection(), 2));
    CHECK(harness.slotsToSelect == progression::SlotRange{.first = 2, .count = 1});
}

TEST_CASE("a chord typed after the last one is not selected", "[chords-controller]")
{
    ControllerHarness harness({fourChords()});
    harness.controller.setSelectedSlotIndex(1);

    harness.controller.commitTypedChord(fourChords().slots.size(), chordNamed("Am"));

    CHECK(harness.controller.selection().slotIndex == 1);
}

TEST_CASE("cutting a chord keeps its rest selected", "[chords-controller]")
{
    ControllerHarness harness({fourChords()});
    harness.controller.setSelectedSlotIndex(1);

    harness.controller.cutSlots({1});

    CHECK(progression::isRestAt(harness.currentSection(), 1));
    CHECK(harness.controller.selection().slotIndex == 1);
}

TEST_CASE("deleting chords selects the chord that takes their place", "[chords-controller]")
{
    ControllerHarness harness({fourChords()});

    harness.controller.deleteSlots({1, 2});

    CHECK(harness.currentSection().slots[1] == fourChords().slots.back());
    CHECK(harness.slotsToSelect == progression::SlotRange{.first = 1, .count = 1});
    CHECK(harness.controller.selection().slotIndex == 1);
}

TEST_CASE("deleting the last chord selects nothing", "[chords-controller]")
{
    const auto lastSlot = fourChords().slots.size() - 1;
    ControllerHarness harness({fourChords()});
    harness.controller.setSelectedSlotIndex(lastSlot);

    harness.controller.deleteSlots({lastSlot});

    REQUIRE(harness.slotsToSelect.has_value());
    CHECK(harness.slotsToSelect->count == 0);
    CHECK_FALSE(harness.controller.selection().slotIndex.has_value());
}

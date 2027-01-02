// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordsController.h"

#include "SessionTestData.h"
#include "plugin/midi/MidiImport.h"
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
    bool isEditingChord = false;
    guitarcomposer::theory::Meter songMeter = kCommonTime;
    std::vector<std::string> problems;
    ProjectStore store{{.onUpdateNeeded = [this] { updateSelection(); }, .onSaveNeeded = [] {}}};
    ChordsController controller{
        store,
        {.onEditStart = [this] { finishTyping(); },
         .onUpdateNeeded = [this] { updateSelection(); },
         .songMeter = [this] { return songMeter; },
         .isEditingChord = [this] { return isEditingChord; },
         .onProblem = [this](const juce::String& message) { problems.push_back(message.toStdString()); }}};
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
                        { harness.controller.multiplySlotLengths({.indices = {1}, .factor = 0.5}); }},
        SectionEditCase{"Paste chords",
                        [](ControllerHarness& harness) { harness.controller.pasteSlots(unevenChords().slots, 1); }},
        SectionEditCase{"Import MIDI", [](ControllerHarness& harness)
                        { harness.controller.importSlots({.slots = unevenChords().slots}); }},
        SectionEditCase{"Move chord",
                        [](ControllerHarness& harness) { harness.controller.dropSlots({0}, {.index = 2}, false); }},
        SectionEditCase{"Move chords",
                        [](ControllerHarness& harness) { harness.controller.dropSlots({0, 1}, {.index = 3}, false); }},
        SectionEditCase{"Copy chord",
                        [](ControllerHarness& harness) { harness.controller.dropSlots({0}, {.index = 2}, true); }},
        SectionEditCase{"Copy chords",
                        [](ControllerHarness& harness) { harness.controller.dropSlots({0, 1}, {.index = 3}, true); }},
        SectionEditCase{"Add chord", [](ControllerHarness& harness)
                        { harness.controller.dropChords({chordNamed("Am")}, {.index = 2}); }},
        SectionEditCase{"Add chords", [](ControllerHarness& harness)
                        { harness.controller.dropChords({chordNamed("Am"), chordNamed("F")}, {.index = 2}); }},
        SectionEditCase{
            "Pick chord", [](ControllerHarness& harness)
            { harness.controller.dropChords({chordNamed("Am")}, {.kind = DropKind::Replace, .index = 2}); }});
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

TEST_CASE("moved chords are selected where they ended up", "[chords-controller]")
{
    const bool editingChord = GENERATE(false, true);
    ControllerHarness harness({fourChords()});
    harness.isEditingChord = editingChord;
    harness.controller.setSelectedSlotIndex(0);

    harness.controller.dropSlots({0}, {.index = 3}, false);

    CHECK(harness.currentSection().slots[2] == fourChords().slots[0]);
    CHECK(harness.slotsToSelect == progression::SlotRange{.first = 2, .count = 1});
    CHECK(harness.controller.selection().slotIndex == 2);
}

TEST_CASE("the edited chord stays selected when its move leaves a rest", "[chords-controller]")
{
    ControllerHarness harness(
        {withRepeat(fourChords(), {.startSlot = 0, .bodySlotCount = 2, .firstEndingSlotCount = 1})});
    harness.isEditingChord = true;
    harness.controller.setSelectedSlotIndex(2);

    harness.controller.dropSlots({2}, {.index = 4}, false);

    REQUIRE(progression::isRestAt(harness.currentSection(), 2));
    CHECK(harness.currentSection().slots[4] == fourChords().slots[2]);
    CHECK(harness.slotsToSelect == progression::SlotRange{.first = 4, .count = 1});
}

TEST_CASE("added chords are selected", "[chords-controller]")
{
    constexpr progression::SlotRange kAdded{.first = 2, .count = 2};
    ControllerHarness harness({fourChords()});

    SECTION("pasted")
    {
        const auto pasted = oneBarChords({"Am", "F"}).slots;
        CHECK(harness.controller.pasteSlots(pasted, 1) == kAdded);
    }
    SECTION("imported")
    {
        harness.controller.importSlots({.slots = oneBarChords({"Am", "F"}).slots, .target = {.index = 2}});
    }
    SECTION("copied in the chord row")
    {
        harness.controller.dropSlots({0, 1}, {.index = 2}, true);
    }
    SECTION("dropped from outside the chord row")
    {
        CHECK(harness.controller.dropChords({chordNamed("Am"), chordNamed("F")}, {.index = 2}) == kAdded);
    }

    CHECK(harness.slotsToSelect == kAdded);
    CHECK_FALSE(harness.controller.selection().slotIndex.has_value());
}

TEST_CASE("the edited chord stays selected when chords are added before it", "[chords-controller]")
{
    ControllerHarness harness({fourChords()});
    harness.isEditingChord = true;
    harness.controller.setSelectedSlotIndex(1);

    SECTION("pasted")
    {
        harness.controller.pasteSlots(oneBarChords({"Am", "F"}).slots, 0);
    }
    SECTION("imported")
    {
        harness.controller.importSlots({.slots = oneBarChords({"Am", "F"}).slots});
    }
    SECTION("copied in the chord row")
    {
        harness.controller.dropSlots({1, 2}, {.index = 0}, true);
    }
    SECTION("dropped from outside the chord row")
    {
        harness.controller.dropChords({chordNamed("Am"), chordNamed("F")}, {.index = 0});
    }

    CHECK(harness.slotsToSelect == progression::SlotRange{.first = 3, .count = 1});
    CHECK(harness.controller.selection().slotIndex == 3);
}

TEST_CASE("a chord dropped on an identical chord selects it", "[chords-controller]")
{
    ControllerHarness harness({fourChords()});

    harness.controller.dropChords({*fourChords().slots[1].chord}, {.kind = DropKind::Replace, .index = 1});

    CHECK_FALSE(harness.undoStepName().has_value());
    CHECK(harness.slotsToSelect == progression::SlotRange{.first = 1, .count = 1});
}

TEST_CASE("a chord dropped on the edited chord is selected", "[chords-controller]")
{
    ControllerHarness harness({fourChords()});
    harness.isEditingChord = true;
    harness.controller.setSelectedSlotIndex(1);

    harness.controller.dropChords({chordNamed("Am")}, {.kind = DropKind::Replace, .index = 1});

    CHECK(harness.slotsToSelect == progression::SlotRange{.first = 1, .count = 1});
    CHECK(harness.controller.selection().slotIndex == 1);
}

TEST_CASE("chords added to a full section change nothing and say it is full", "[chords-controller]")
{
    ControllerHarness harness({fullSection()});
    harness.controller.setSelectedSlotIndex(1);

    SECTION("pasted")
    {
        CHECK_FALSE(harness.controller.pasteSlots(fourChords().slots, 1).has_value());
    }
    SECTION("imported")
    {
        harness.controller.importSlots({.slots = fourChords().slots});
    }
    SECTION("copied in the chord row")
    {
        harness.controller.dropSlots({0}, {.index = 2}, true);
    }
    SECTION("dropped from outside the chord row")
    {
        CHECK_FALSE(harness.controller.dropChords({chordNamed("Am")}, {.index = 1}).has_value());
    }

    CHECK(harness.problems == std::vector<std::string>{kSectionFullMessage});
    CHECK(harness.currentSection().slots == fullSection().slots);
    CHECK_FALSE(harness.undoStepName().has_value());
    CHECK(harness.controller.selection().slotIndex == 1);
}

TEST_CASE("the message says how much was left out", "[chords-controller]")
{
    ControllerHarness harness({oneBarChords(kBarsInFullSection - 1)});

    SECTION("pasted")
    {
        harness.controller.pasteSlots(fourChords().slots, std::nullopt);
        CHECK(harness.problems == std::vector{leftOutMessage(3).toStdString()});
    }
    SECTION("imported")
    {
        harness.controller.importSlots({.slots = fourChords().slots});
        CHECK(harness.problems == std::vector{leftOutMessage(3).toStdString()});
    }
    SECTION("dropped from outside the chord row")
    {
        harness.controller.dropChords({chordNamed("Am"), chordNamed("F")}, {.index = 1});
        CHECK(harness.problems == std::vector{leftOutChordsMessage(1).toStdString()});
    }

    CHECK(harness.currentSection().slots.size() == kBarsInFullSection);
}

TEST_CASE("a chord moved to its own place keeps the selection", "[chords-controller]")
{
    ControllerHarness harness({fourChords()});
    harness.controller.setSelectedSlotIndex(1);

    harness.controller.dropSlots({1}, {.index = 2}, false);

    CHECK_FALSE(harness.undoStepName().has_value());
    CHECK(harness.controller.selection().slotIndex == 1);
    CHECK(harness.problems.empty());
}

TEST_CASE("a move that leaves a rest is rejected in a full section", "[chords-controller]")
{
    const auto lastSlot = kBarsInFullSection - 1;
    const auto section = withRepeat(oneBarChords(kBarsInFullSection),
                                    {.startSlot = 0, .bodySlotCount = lastSlot, .firstEndingSlotCount = 1});
    ControllerHarness harness({section});

    harness.controller.dropSlots({lastSlot}, {.index = 0}, false);

    CHECK(harness.problems == std::vector<std::string>{"The section is full, so nothing was moved."});
    CHECK(harness.currentSection().slots == section.slots);
}

TEST_CASE("each section past the max length is reported once", "[chords-controller]")
{
    ControllerHarness harness({fullSection(), fourChords(), fullSection()});
    harness.songMeter = kTwoFour;
    const auto openAndReport = [&harness](const std::size_t index)
    {
        harness.controller.openSection(harness.idAt(index));
        harness.controller.reportSectionPastMaxLength();
    };

    openAndReport(0);
    openAndReport(0);
    CHECK(harness.problems.size() == 1);
    openAndReport(1);
    CHECK(harness.problems.size() == 1);
    openAndReport(2);
    CHECK(harness.problems.size() == 2);
    openAndReport(0);
    openAndReport(2);
    CHECK(harness.problems.size() == 2);
}

TEST_CASE("a section that gets past the max length again is reported again", "[chords-controller]")
{
    ControllerHarness harness({fullSection()});
    const std::string message = "This section is longer than 64 bars, so no more chords can be added.";

    harness.songMeter = kTwoFour;
    harness.controller.reportSectionPastMaxLength();
    harness.songMeter = kCommonTime;
    harness.controller.reportSectionPastMaxLength();
    harness.songMeter = kTwoFour;
    harness.controller.reportSectionPastMaxLength();

    CHECK(harness.problems == std::vector{message, message});
}

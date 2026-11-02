// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/UserSettingsFile.h"

#include <catch2/catch_test_macros.hpp>
#include <tuple>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;

namespace
{

class ScratchFolder
{
  public:
    ScratchFolder() = default;
    ScratchFolder(const ScratchFolder&) = delete;
    ScratchFolder& operator=(const ScratchFolder&) = delete;
    ~ScratchFolder() { std::ignore = folder_.deleteRecursively(); }

    [[nodiscard]] juce::File settingsPath() const
    {
        return folder_.getChildFile("GuitarComposer").getChildFile("settings.json");
    }

    [[nodiscard]] juce::File blockSettingsFolder() const
    {
        const auto blocked = settingsPath().getParentDirectory();
        REQUIRE(blocked.getParentDirectory().createDirectory());
        REQUIRE(blocked.replaceWithText("not a folder"));
        return blocked;
    }

  private:
    juce::File folder_ = juce::File::createTempFile("");
};

const guitar::ShapeKey kOpenC =
    guitar::ShapeKey::of(guitar::Shape{{-1, 3, 2, 0, 1, 0}}, guitar::standardTuning());
const guitar::ShapeKey kOpenG =
    guitar::ShapeKey::of(guitar::Shape{{3, 2, 0, 0, 0, 3}}, guitar::standardTuning());

UserSettings currentOf(const UserSettingsFile& store)
{
    return store.read([](const UserSettings& stored) { return stored; });
}

void markKnown(UserSettingsFile& store, const guitar::ShapeKey& key)
{
    store.update([key](UserSettings& settings) { settings.knownShapes.insert(key); });
}

} // namespace

TEST_CASE("a missing settings file gives defaults and is not created", "[user-settings]")
{
    const ScratchFolder folder;
    const UserSettingsFile store(folder.settingsPath());
    CHECK(currentOf(store) == UserSettings{});
    CHECK_FALSE(folder.settingsPath().exists());
}

TEST_CASE("a change is written and read back by a new store", "[user-settings]")
{
    const ScratchFolder folder;
    UserSettingsFile store(folder.settingsPath());
    store.update([](UserSettings& settings) { settings.leftHanded = true; });
    CHECK(currentOf(UserSettingsFile(folder.settingsPath())).leftHanded);
}

TEST_CASE("shapes marked known in two stores both end up saved", "[user-settings]")
{
    const ScratchFolder folder;
    UserSettingsFile first(folder.settingsPath());
    UserSettingsFile second(folder.settingsPath());
    markKnown(first, kOpenC);
    markKnown(second, kOpenG);

    const guitar::KnownShapes both{kOpenC, kOpenG};
    CHECK(currentOf(UserSettingsFile(folder.settingsPath())).knownShapes == both);
    CHECK(first.reload());
    CHECK(currentOf(first).knownShapes == both);
}

TEST_CASE("a shape unmarked in one store keeps shapes marked in another", "[user-settings]")
{
    const ScratchFolder folder;
    UserSettingsFile first(folder.settingsPath());
    markKnown(first, kOpenC);
    UserSettingsFile second(folder.settingsPath());
    markKnown(first, kOpenG);

    second.update([](UserSettings& settings) { settings.knownShapes.erase(kOpenC); });
    CHECK(currentOf(UserSettingsFile(folder.settingsPath())).knownShapes == guitar::KnownShapes{kOpenG});
}

TEST_CASE("a same-size change by another store is picked up", "[user-settings]")
{
    const ScratchFolder folder;
    const auto path = folder.settingsPath();
    UserSettingsFile store(path);
    store.update([](UserSettings& settings) { settings.hand.highestFret = 13; });
    const auto size = path.getSize();

    UserSettingsFile(path).update([](UserSettings& settings) { settings.hand.highestFret = 15; });
    REQUIRE(path.getSize() == size);
    CHECK(store.reload());
    CHECK(currentOf(store).hand.highestFret == 15);
}

TEST_CASE("a change that leaves the settings as they were is not written", "[user-settings]")
{
    const ScratchFolder folder;
    UserSettingsFile store(folder.settingsPath());
    CHECK_FALSE(store.update([](UserSettings& settings) { settings.leftHanded = false; }));
    CHECK_FALSE(folder.settingsPath().exists());
}

TEST_CASE("the settings file holds exactly the written JSON", "[user-settings]")
{
    const ScratchFolder folder;
    UserSettingsFile store(folder.settingsPath());
    markKnown(store, kOpenC);
    CHECK(folder.settingsPath().loadFileAsString() == juce::String(toJson(currentOf(store))));
    CHECK(folder.settingsPath().getParentDirectory().getNumberOfChildFiles(juce::File::findFiles) == 1);
}

TEST_CASE("a change that cannot be saved is saved after the next reload", "[user-settings]")
{
    const ScratchFolder folder;
    const auto path = folder.settingsPath();
    const auto blocked = folder.blockSettingsFolder();

    UserSettingsFile store(path);
    store.update([](UserSettings& settings) { settings.leftHanded = true; });
    CHECK(currentOf(store).leftHanded);

    REQUIRE(blocked.deleteFile());
    UserSettingsFile(path).update([](UserSettings& settings)
                                  { settings.hand.highestFret = guitar::kFretLimit; });
    CHECK(store.reload());
    CHECK(currentOf(store).leftHanded);
    CHECK(currentOf(store).hand.highestFret == guitar::kFretLimit);

    const auto reread = currentOf(UserSettingsFile(path));
    CHECK(reread.leftHanded);
    CHECK(reread.hand.highestFret == guitar::kFretLimit);
}

TEST_CASE("a change that cannot be saved is saved by a reload of the same file", "[user-settings]")
{
    const ScratchFolder folder;
    const auto path = folder.settingsPath();
    const auto blocked = folder.blockSettingsFolder();

    UserSettingsFile store(path);
    store.update([](UserSettings& settings) { settings.leftHanded = true; });
    REQUIRE(blocked.deleteFile());

    CHECK_FALSE(store.reload());
    CHECK(currentOf(UserSettingsFile(path)).leftHanded);
}

TEST_CASE("a change undone before saving leaves another store's value", "[user-settings]")
{
    const ScratchFolder folder;
    const auto path = folder.settingsPath();
    const auto blocked = folder.blockSettingsFolder();

    UserSettingsFile store(path);
    store.update([](UserSettings& settings) { settings.leftHanded = true; });
    store.update([](UserSettings& settings) { settings.leftHanded = false; });

    REQUIRE(blocked.deleteFile());
    UserSettingsFile(path).update([](UserSettings& settings) { settings.leftHanded = true; });
    CHECK(store.reload());
    CHECK(currentOf(store).leftHanded);
}

TEST_CASE("a change keeps settings written by a newer build", "[user-settings]")
{
    const ScratchFolder folder;
    const auto path = folder.settingsPath();
    REQUIRE(path.getParentDirectory().createDirectory());
    REQUIRE(path.replaceWithText(R"({"version": 3, "beta": "on"})"));

    UserSettingsFile store(path);
    markKnown(store, kOpenC);
    CHECK(path.loadFileAsString().contains("\"beta\": \"on\""));
}

TEST_CASE("reloading an unchanged file reports no change", "[user-settings]")
{
    const ScratchFolder folder;
    UserSettingsFile store(folder.settingsPath());
    markKnown(store, kOpenC);
    CHECK_FALSE(store.reload());
}

TEST_CASE("a broken file at startup is left untouched until a change", "[user-settings]")
{
    const ScratchFolder folder;
    const auto path = folder.settingsPath();
    REQUIRE(path.getParentDirectory().createDirectory());
    REQUIRE(path.replaceWithText("{oops"));

    UserSettingsFile store(path);
    CHECK(currentOf(store) == UserSettings{});
    CHECK(path.loadFileAsString() == "{oops");

    markKnown(store, kOpenC);
    CHECK(userSettingsFromJson(path.loadFileAsString().toStdString()).has_value());
    CHECK(store.backupLocation().loadFileAsString() == "{oops");
}

TEST_CASE("a readable file is replaced without a backup", "[user-settings]")
{
    const ScratchFolder folder;
    UserSettingsFile store(folder.settingsPath());
    markKnown(store, kOpenC);
    markKnown(store, kOpenG);
    CHECK_FALSE(store.backupLocation().exists());
}

TEST_CASE("a file broken while running keeps the last good values", "[user-settings]")
{
    const ScratchFolder folder;
    const auto path = folder.settingsPath();
    UserSettingsFile store(path);
    markKnown(store, kOpenC);
    REQUIRE(path.replaceWithText("{oops"));

    CHECK_FALSE(store.reload());
    CHECK(currentOf(store).knownShapes == guitar::KnownShapes{kOpenC});

    markKnown(store, kOpenG);
    CHECK(currentOf(UserSettingsFile(path)).knownShapes == guitar::KnownShapes{kOpenC, kOpenG});
}

TEST_CASE("a settings file deleted while running is written again", "[user-settings]")
{
    const ScratchFolder folder;
    const auto path = folder.settingsPath();
    UserSettingsFile store(path);
    store.update([](UserSettings& settings) { settings.leftHanded = true; });
    REQUIRE(path.deleteFile());

    CHECK_FALSE(store.reload());
    CHECK(currentOf(store).leftHanded);

    store.update([](UserSettings& settings) { settings.hand.highestFret = guitar::kFretLimit; });
    const auto reread = currentOf(UserSettingsFile(path));
    CHECK(reread.leftHanded);
    CHECK(reread.hand.highestFret == guitar::kFretLimit);
}

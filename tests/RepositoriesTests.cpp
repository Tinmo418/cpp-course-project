#include "tests/TestFramework.h"
#include "src/data/Repositories.h"

#include <filesystem>
#include <fstream>

TEST_CASE(RepositoriesPersistAndLoadSettingsAndRecords) {
    const auto root = std::filesystem::temp_directory_path() / "maze_repo_test";
    std::filesystem::create_directories(root);

    data::SettingsRepository settingsRepo(root.string());
    data::RecordRepository recordsRepo(root.string());

    data::Settings settings;
    settings.playerName = "MazeRunner";
    settings.masterVolume = 72;
    settings.soundEnabled = false;
    settings.difficulty = "normal";
    settings.windowWidth = 1440;
    settings.windowHeight = 900;

    data::Records records;
    records.bestScore = 1234;
    records.highestLevel = 6;
    records.lastScore = 555;

    settingsRepo.save(settings);
    recordsRepo.save(records);

    const auto loadedSettings = settingsRepo.load();
    const auto loadedRecords = recordsRepo.load();

    ASSERT_EQ(loadedSettings.playerName, settings.playerName, "player name should round-trip");
    ASSERT_EQ(loadedSettings.masterVolume, settings.masterVolume, "volume should round-trip");
    ASSERT_EQ(loadedSettings.soundEnabled, settings.soundEnabled, "sound toggle should round-trip");
    ASSERT_EQ(loadedRecords.bestScore, records.bestScore, "best score should round-trip");
    ASSERT_EQ(loadedRecords.highestLevel, records.highestLevel, "highest level should round-trip");
}

TEST_CASE(CorruptedRepositoryFilesFallBackToDefaults) {
    const auto root = std::filesystem::temp_directory_path() / "maze_repo_corrupt";
    std::filesystem::create_directories(root);

    std::ofstream(root / "settings.json") << "{ bad json";
    std::ofstream(root / "records.json") << "{ bad json";

    data::SettingsRepository settingsRepo(root.string());
    data::RecordRepository recordsRepo(root.string());

    const auto settings = settingsRepo.load();
    const auto records = recordsRepo.load();

    ASSERT_EQ(settings.playerName, std::string("Player"), "corrupted settings should use defaults");
    ASSERT_EQ(records.bestScore, 0, "corrupted records should use defaults");
}

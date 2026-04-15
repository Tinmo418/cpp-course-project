#pragma once

#include <string>

namespace data {

struct Settings {
    std::string playerName = "Player";
    int masterVolume = 60;
    bool soundEnabled = true;
    std::string difficulty = "normal";
    int windowWidth = 1280;
    int windowHeight = 800;
};

struct Records {
    int bestScore = 0;
    int highestLevel = 0;
    int lastScore = 0;
};

class SettingsRepository {
public:
    explicit SettingsRepository(std::string rootPath);
    Settings load() const;
    void save(const Settings &settings) const;

private:
    std::string path() const;
    std::string rootPath_;
};

class RecordRepository {
public:
    explicit RecordRepository(std::string rootPath);
    Records load() const;
    void save(const Records &records) const;

private:
    std::string path() const;
    std::string rootPath_;
};

}  // namespace data

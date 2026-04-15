#include "src/data/Repositories.h"

#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>

namespace data {
namespace {

std::string readFile(const std::string &path) {
    std::ifstream input(path);
    if (!input) {
        return {};
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}

void writeFile(const std::string &path, const std::string &contents) {
    std::filesystem::create_directories(std::filesystem::path(path).parent_path());
    std::ofstream output(path, std::ios::trunc);
    output << contents;
}

std::string escape(const std::string &value) {
    std::string out;
    out.reserve(value.size());
    for (char ch : value) {
        if (ch == '\\' || ch == '"') {
            out.push_back('\\');
        }
        out.push_back(ch);
    }
    return out;
}

std::string extractString(const std::string &json, const std::string &key) {
    const std::regex pattern("\"" + key + "\"\\s*:\\s*\"([^\"]*)\"");
    std::smatch match;
    if (!std::regex_search(json, match, pattern)) {
        throw std::runtime_error("missing string key");
    }
    return match[1].str();
}

int extractInt(const std::string &json, const std::string &key) {
    const std::regex pattern("\"" + key + "\"\\s*:\\s*(-?\\d+)");
    std::smatch match;
    if (!std::regex_search(json, match, pattern)) {
        throw std::runtime_error("missing int key");
    }
    return std::stoi(match[1].str());
}

bool extractBool(const std::string &json, const std::string &key) {
    const std::regex pattern("\"" + key + "\"\\s*:\\s*(true|false)");
    std::smatch match;
    if (!std::regex_search(json, match, pattern)) {
        throw std::runtime_error("missing bool key");
    }
    return match[1].str() == "true";
}

}  // namespace

SettingsRepository::SettingsRepository(std::string rootPath) : rootPath_(std::move(rootPath)) {}

Settings SettingsRepository::load() const {
    Settings defaults;
    try {
        const auto json = readFile(path());
        if (json.empty()) {
            return defaults;
        }

        Settings settings;
        settings.playerName = extractString(json, "playerName");
        settings.masterVolume = extractInt(json, "masterVolume");
        settings.soundEnabled = extractBool(json, "soundEnabled");
        settings.difficulty = extractString(json, "difficulty");
        settings.windowWidth = extractInt(json, "windowWidth");
        settings.windowHeight = extractInt(json, "windowHeight");
        return settings;
    } catch (...) {
        return defaults;
    }
}

void SettingsRepository::save(const Settings &settings) const {
    std::ostringstream json;
    json << "{\n"
         << "  \"playerName\": \"" << escape(settings.playerName) << "\",\n"
         << "  \"masterVolume\": " << settings.masterVolume << ",\n"
         << "  \"soundEnabled\": " << (settings.soundEnabled ? "true" : "false") << ",\n"
         << "  \"difficulty\": \"" << escape(settings.difficulty) << "\",\n"
         << "  \"windowWidth\": " << settings.windowWidth << ",\n"
         << "  \"windowHeight\": " << settings.windowHeight << "\n"
         << "}\n";
    writeFile(path(), json.str());
}

std::string SettingsRepository::path() const {
    return (std::filesystem::path(rootPath_) / "settings.json").string();
}

RecordRepository::RecordRepository(std::string rootPath) : rootPath_(std::move(rootPath)) {}

Records RecordRepository::load() const {
    Records defaults;
    try {
        const auto json = readFile(path());
        if (json.empty()) {
            return defaults;
        }

        Records records;
        records.bestScore = extractInt(json, "bestScore");
        records.highestLevel = extractInt(json, "highestLevel");
        records.lastScore = extractInt(json, "lastScore");
        return records;
    } catch (...) {
        return defaults;
    }
}

void RecordRepository::save(const Records &records) const {
    std::ostringstream json;
    json << "{\n"
         << "  \"bestScore\": " << records.bestScore << ",\n"
         << "  \"highestLevel\": " << records.highestLevel << ",\n"
         << "  \"lastScore\": " << records.lastScore << "\n"
         << "}\n";
    writeFile(path(), json.str());
}

std::string RecordRepository::path() const {
    return (std::filesystem::path(rootPath_) / "records.json").string();
}

}  // namespace data

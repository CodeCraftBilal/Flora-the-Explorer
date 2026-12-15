#include "storage/ProgressManager.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>

#include "AndroidOut.h"

namespace flora {

void ProgressManager::init(const char* internalDataPath) {
    if (!internalDataPath || internalDataPath[0] == '\0') {
        saveFilePath_.clear();
        tempFilePath_.clear();
        return;
    }

    std::string dir(internalDataPath);
    if (!dir.empty() && dir.back() != '/') {
        dir.push_back('/');
    }
    saveFilePath_ = dir + "flora_progress.dat";
    tempFilePath_ = dir + "flora_progress.tmp";
}

bool ProgressManager::load(SaveData& outData) const {
    if (saveFilePath_.empty()) return false;

    std::ifstream in(saveFilePath_);
    if (!in.is_open()) {
        return false;
    }

    SaveData parsed;
    std::string line;
    bool foundAnyKey = false;

    while (std::getline(in, line)) {
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;

        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);

        if (key == "highestUnlockedStage") {
            try {
                parsed.highestUnlockedStage = std::clamp(std::stoi(val), 1, GameStateManager::kTotalStages);
                foundAnyKey = true;
            } catch (...) {}
        } else if (key == "stageStars") {
            for (size_t i = 0; i < parsed.stageStars.size() && i < val.size(); ++i) {
                parsed.stageStars[i] = (val[i] == '1') ? 1 : 0;
            }
            foundAnyKey = true;
        } else if (key == "musicEnabled") {
            parsed.musicEnabled = (val != "0");
            foundAnyKey = true;
        } else if (key == "sfxEnabled") {
            parsed.sfxEnabled = (val != "0");
            foundAnyKey = true;
        } else if (key == "voiceEnabled") {
            parsed.voiceEnabled = (val != "0");
            foundAnyKey = true;
        }
    }

    if (foundAnyKey) {
        outData = parsed;
        aout << "ProgressManager: loaded stage=" << outData.highestUnlockedStage
             << " music=" << outData.musicEnabled
             << " sfx=" << outData.sfxEnabled
             << " voice=" << outData.voiceEnabled << std::endl;
        return true;
    }
    return false;
}

bool ProgressManager::save(const SaveData& data) const {
    if (saveFilePath_.empty()) return false;

    std::ofstream out(tempFilePath_, std::ios::trunc);
    if (!out.is_open()) {
        aout << "ProgressManager: failed to open temp save file: " << tempFilePath_ << std::endl;
        return false;
    }

    out << "version=1\n";
    out << "highestUnlockedStage=" << std::clamp(data.highestUnlockedStage, 1, GameStateManager::kTotalStages) << "\n";
    out << "stageStars=";
    for (uint8_t s : data.stageStars) {
        out << (s != 0 ? '1' : '0');
    }
    out << "\n";
    out << "musicEnabled=" << (data.musicEnabled ? 1 : 0) << "\n";
    out << "sfxEnabled=" << (data.sfxEnabled ? 1 : 0) << "\n";
    out << "voiceEnabled=" << (data.voiceEnabled ? 1 : 0) << "\n";
    out.flush();

    bool ok = out.good();
    out.close();
    if (!ok) {
        return false;
    }

    if (std::rename(tempFilePath_.c_str(), saveFilePath_.c_str()) != 0) {
        aout << "ProgressManager: atomic rename failed for " << saveFilePath_ << std::endl;
        return false;
    }

    return true;
}

} // namespace flora

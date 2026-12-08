#include "FileManager.hpp"
#include <fstream>
#include <iostream>
#include <sstream>

static EntityType parseEnemyType(const std::string& str) {
    if (str == "WOLF_RIDER") return EntityType::WOLF_RIDER;
    if (str == "ORC_ARCHER") return EntityType::ORC_ARCHER;
    if (str == "WARLORD")    return EntityType::WARLORD;
    if (str == "CHIEFTAIN")  return EntityType::CHIEFTAIN;
    return EntityType::GRUNT;
}

std::vector<WaveSpawnGroup> FileManager::loadWaves(const std::string& filePath) {
    std::vector<WaveSpawnGroup> waves;
    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "[FileManager] Warning: Could not open " << filePath << ". Using fallback waves.\n";
        waves.push_back({1, EntityType::GRUNT, 5, 1.5});
        waves.push_back({2, EntityType::WOLF_RIDER, 4, 1.5});
        return waves;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream iss(line);
        int waveNum, count;
        std::string typeStr;
        double interval;
        if (iss >> waveNum >> typeStr >> count >> interval) {
            waves.push_back({waveNum, parseEnemyType(typeStr), count, interval});
        }
    }
    return waves;
}

void FileManager::saveHighScore(const std::string& filePath, int wavesSurvived, int goldRemaining, const std::string& result) {
    std::ofstream file(filePath, std::ios::app);
    if (!file.is_open()) {
        std::cerr << "[FileManager] Error: Failed to write high score to " << filePath << "\n";
        return;
    }
    file << "Result: " << result
         << " | Waves: " << wavesSurvived
         << " | Gold: " << goldRemaining << "\n";
}
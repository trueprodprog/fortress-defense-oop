#pragma once

#include "Types.hpp"
#include <string>
#include <vector>

struct WaveSpawnGroup {
    int waveNumber;
    EntityType enemyType;
    int count;
    double interval;
};

class FileManager {
public:
    static std::vector<WaveSpawnGroup> loadWaves(const std::string& filePath);
    static void saveHighScore(const std::string& filePath, int wavesSurvived, int goldRemaining, const std::string& result);
};
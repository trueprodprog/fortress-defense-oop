#pragma once

#include "Defenders.hpp"
#include "Enemies.hpp"
#include "Entity.hpp"
#include "FileManager.hpp"
#include "Types.hpp"
#include <memory>
#include <mutex>
#include <string>
#include <vector>

struct ProjectileVisual {
    std::string type;
    Vector2D pos;
};

class Game {
private:
    Grid<int> map; // 0 = empty, >0 = occupied by entity ID
    std::vector<std::unique_ptr<Entity>> entities;
    Fortress* fortress; // Non-owning pointer into entities
    int nextEntityId;

    int gold;
    int currentWave;
    int maxWaves;
    GameStatus status;

    std::vector<WaveSpawnGroup> waveConfigs;
    std::vector<WaveSpawnGroup> activeWaveQueue;
    double spawnTimer;

    std::vector<ProjectileVisual> projectiles;
    std::string lastEventMessage;
    double speedMultiplier;
    mutable std::mutex gameMutex;

    bool canPlace(int r, int c, int size) const;
    void markGrid(int r, int c, int size, int id);
    void spawnEnemy(EntityType type, double row, double col);


public:
    Game();
    ~Game();

    void update(double dt);
    bool buildEntity(EntityType type, int r, int c);
    bool upgradeAt(int r, int c);
    bool repairFortress();
    void startNextWave();
    void setSpeed(double mult);
    double getSpeed() const { return speedMultiplier; }

    // Console-only admin commands
    void addGold(int amount);
    void skipWave();
    void forceSpawn(EntityType type, int r, int c);
    std::string inspectTile(int r, int c) const;

    // Combat helpers used by polymorphic units
    Entity* findNearestEnemy(Vector2D origin, double maxRange);
    Entity* findNearestPlayerTarget(Vector2D origin, bool prioritizeMines);
    void damageEnemiesInRadius(Vector2D center, double radius, int damage);
    void addProjectile(const std::string& type, Vector2D from, Vector2D to);

    std::string getSnapshot() const;
    GameStatus getStatus() const { return status; }


};

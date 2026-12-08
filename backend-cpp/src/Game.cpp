#include "Game.hpp"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <sstream>

Game::Game()
    : map(30, 40, 0),
      fortress(nullptr),
      nextEntityId(1),
      gold(250),
      currentWave(0),
      maxWaves(20),
      status(GameStatus::WAITING),
      spawnTimer(0.0),
      speedMultiplier(1.0),
      lastEventMessage("Build defenses and press Start Wave!") {

    waveConfigs = FileManager::loadWaves("data/waves.txt");

    // Place 5x5 Fortress at rows 12..16, cols 33..37
    auto fort = std::make_unique<Fortress>(nextEntityId++, Vector2D(12, 33));
    fortress = fort.get();
    markGrid(12, 33, 5, fortress->getId());
    entities.push_back(std::move(fort));

    // Place 1 starter 2x2 Gold Mine at rows 13..14, cols 27..28
    auto starterMine = std::make_unique<GoldMine>(nextEntityId++, Vector2D(13, 27));
    markGrid(13, 27, 2, starterMine->getId());
    entities.push_back(std::move(starterMine));
}

Game::~Game() {
    std::cout << "[Game] Destructor called: cleaning up " << entities.size() << " entities.\n";
    entities.clear();
}

bool Game::canPlace(int r, int c, int size) const {
    if (c < 3) return false; // Keep left spawn zone clear
    for (int dr = 0; dr < size; ++dr) {
        for (int dc = 0; dc < size; ++dc) {
            if (!map.isValid(r + dr, c + dc) || map.at(r + dr, c + dc) != 0) {
                return false;
            }
        }
    }
    return true;
}

void Game::markGrid(int r, int c, int size, int id) {
    for (int dr = 0; dr < size; ++dr) {
        for (int dc = 0; dc < size; ++dc) {
            if (map.isValid(r + dr, c + dc)) {
                map.at(r + dr, c + dc) = id;
            }
        }
    }
}

bool Game::buildEntity(EntityType type, int r, int c) {
    std::lock_guard<std::mutex> lock(gameMutex);
    if (status == GameStatus::VICTORY || status == GameStatus::DEFEAT) return false;

    int size = (type == EntityType::MINE) ? 2 : 1;
    if (!canPlace(r, c, size)) {
        lastEventMessage = "Cannot build there: tile occupied or out of bounds.";
        return false;
    }

    int cost = 0;
    std::unique_ptr<Entity> created;
    int id = nextEntityId++;

    switch (type) {
        case EntityType::MINE:
            cost = 100;
            created = std::make_unique<GoldMine>(id, Vector2D(r, c));
            break;
        case EntityType::FOOTMAN:
            cost = 40;
            created = std::make_unique<MilitiaFootman>(id, Vector2D(r, c));
            break;
        case EntityType::ARCHER:
            cost = 70;
            created = std::make_unique<Archer>(id, Vector2D(r, c));
            break;
        case EntityType::CANNON:
            cost = 150;
            created = std::make_unique<BombardCannon>(id, Vector2D(r, c));
            break;
        default:
            return false;
    }

    if (gold < cost) {
        lastEventMessage = "Not enough gold!";
        return false;
    }

    gold -= cost;
    markGrid(r, c, size, id);
    entities.push_back(std::move(created));
    lastEventMessage = "Built " + entityTypeToString(type) + " at (" + std::to_string(r) + "," + std::to_string(c) + ")";
    return true;
}

bool Game::upgradeAt(int r, int c) {
    std::lock_guard<std::mutex> lock(gameMutex);
    if (!map.isValid(r, c)) return false;
    int targetId = map.at(r, c);
    if (targetId == 0) return false;

    for (auto& e : entities) {
        if (e->getId() == targetId) {
            if (e->getType() == EntityType::FORTRESS) {
                bool ok = fortress->upgrade(gold);
                lastEventMessage = ok ? "Fortress upgraded to Lvl " + std::to_string(fortress->getLevel())
                                      : "Cannot upgrade Fortress (insufficient gold or max level).";
                return ok;
            }
            if (auto* def = dynamic_cast<Defender*>(e.get())) {
                bool ok = def->upgrade(gold);
                lastEventMessage = ok ? "Defender upgraded to Lvl " + std::to_string(def->getLevel())
                                      : "Cannot upgrade unit.";
                return ok;
            }
        }
    }
    return false;
}

bool Game::repairFortress() {
    std::lock_guard<std::mutex> lock(gameMutex);
    if (!fortress) return false;
    bool ok = fortress->repair(gold);
    lastEventMessage = ok ? "Fortress repaired (+100 HP)." : "Cannot repair Fortress.";
    return ok;
}

void Game::startNextWave() {
    std::lock_guard<std::mutex> lock(gameMutex);
    if (status == GameStatus::RUNNING || status == GameStatus::VICTORY || status == GameStatus::DEFEAT) return;

    currentWave++;
    activeWaveQueue.clear();
    for (const auto& group : waveConfigs) {
        if (group.waveNumber == currentWave) {
            activeWaveQueue.push_back(group);
        }
    }
    // Fallback scaling for waves beyond waves.txt entries
    if (activeWaveQueue.empty()) {
        activeWaveQueue.push_back({currentWave, EntityType::GRUNT, 5 + currentWave, 1.1});
        activeWaveQueue.push_back({currentWave, EntityType::WOLF_RIDER, 2 + currentWave / 2, 1.5});
    }

    spawnTimer = 0.2;
    status = GameStatus::RUNNING;
    lastEventMessage = "Wave " + std::to_string(currentWave) + " started!";
}

void Game::setSpeed(double mult) {
    std::lock_guard<std::mutex> lock(gameMutex);
    if (mult >= 0.1 && mult <= 10.0) {
        speedMultiplier = mult;
        std::ostringstream oss;
        oss << "Game speed set to " << mult << "x";
        lastEventMessage = oss.str();
    }
}

void Game::spawnEnemy(EntityType type, double row, double col) {
    int id = nextEntityId++;
    Vector2D pos(row, col);
    switch (type) {
        case EntityType::WOLF_RIDER:
            entities.push_back(std::make_unique<OrcWolfRider>(id, pos));
            break;
        case EntityType::ORC_ARCHER:
            entities.push_back(std::make_unique<OrcArcher>(id, pos));
            break;
        default:
            entities.push_back(std::make_unique<OrcGrunt>(id, pos));
            break;
    }
}



void Game::update(double dt) {
    std::lock_guard<std::mutex> lock(gameMutex);
    projectiles.clear();

    if (status != GameStatus::RUNNING) return;
    dt *= speedMultiplier;
    // 1. Handle wave spawning
    if (!activeWaveQueue.empty()) {
        spawnTimer -= dt;
        if (spawnTimer <= 0.0) {
            auto& currentGroup = activeWaveQueue.front();
            double spawnRow = 3.0 + (std::rand() % 24);
            spawnEnemy(currentGroup.enemyType, spawnRow, 0.5);
            currentGroup.count--;
            spawnTimer = currentGroup.interval;

            if (currentGroup.count <= 0) {
                activeWaveQueue.erase(activeWaveQueue.begin());
            }
        }
    }

    // 2. Polymorphic update for all entities
    for (size_t i = 0; i < entities.size(); ++i) {
        if (entities[i]->isAlive()) {
            entities[i]->update(dt, *this);
        }
    }

    // 3. Award bounties & clean dead entities
    for (auto it = entities.begin(); it != entities.end();) {
        if (!(*it)->isAlive()) {
            if (auto* enemy = dynamic_cast<Enemy*>(it->get())) {
                gold += enemy->getBounty();
            } else {
                Vector2D p = (*it)->getPosition();
                markGrid(static_cast<int>(p.row), static_cast<int>(p.col), (*it)->getSize(), 0);
            }
            it = entities.erase(it);
        } else {
            ++it;
        }
    }

    // 4. Check defeat condition
    if (!fortress || !fortress->isAlive()) {
        status = GameStatus::DEFEAT;
        lastEventMessage = "DEFEAT! The Fortress has fallen.";
        FileManager::saveHighScore("data/highscores.txt", currentWave, gold, "DEFEAT");
        return;
    }

    // 5. Check wave completion using STL std::count_if
    int aliveEnemies = static_cast<int>(std::count_if(entities.begin(), entities.end(), [](const std::unique_ptr<Entity>& e) {
        return dynamic_cast<Enemy*>(e.get()) != nullptr && e->isAlive();
    }));

    if (activeWaveQueue.empty() && aliveEnemies == 0) {
        gold += 50; // Wave clear bonus
        if (currentWave >= maxWaves) {
            status = GameStatus::VICTORY;
            lastEventMessage = "VICTORY! You survived all 20 waves!";
            FileManager::saveHighScore("data/highscores.txt", currentWave, gold, "VICTORY");
        } else {
            status = GameStatus::WAITING;
            lastEventMessage = "Wave " + std::to_string(currentWave) + " cleared! (+50g bonus)";
        }
    }
}

Entity* Game::findNearestEnemy(Vector2D origin, double maxRange) {
    std::vector<Entity*> enemies;
    for (auto& e : entities) {
        if (e->isAlive() && dynamic_cast<Enemy*>(e.get()) != nullptr) {
            if (origin.distanceTo(e->getCenter()) <= maxRange) {
                enemies.push_back(e.get());
            }
        }
    }
    if (enemies.empty()) return nullptr;

    // STL std::min_element
    auto nearest = std::min_element(enemies.begin(), enemies.end(), [&origin](Entity* a, Entity* b) {
        return origin.distanceTo(a->getCenter()) < origin.distanceTo(b->getCenter());
    });
    return *nearest;
}

Entity* Game::findNearestPlayerTarget(Vector2D origin, bool prioritizeMines) {
    std::vector<Entity*> mines;
    std::vector<Entity*> allTargets;

    for (auto& e : entities) {
        if (!e->isAlive()) continue;
        if (dynamic_cast<Enemy*>(e.get()) == nullptr) {
            allTargets.push_back(e.get());
            if (e->getType() == EntityType::MINE) {
                mines.push_back(e.get());
            }
        }
    }

    auto& pool = (prioritizeMines && !mines.empty()) ? mines : allTargets;
    if (pool.empty()) return nullptr;

    auto nearest = std::min_element(pool.begin(), pool.end(), [&origin](Entity* a, Entity* b) {
        return origin.distanceTo(a->getCenter()) < origin.distanceTo(b->getCenter());
    });
    return *nearest;
}

void Game::damageEnemiesInRadius(Vector2D center, double radius, int damage) {
    for (auto& e : entities) {
        if (e->isAlive() && dynamic_cast<Enemy*>(e.get()) != nullptr) {
            if (center.distanceTo(e->getCenter()) <= radius) {
                e->takeDamage(damage);
            }
        }
    }
}

void Game::addProjectile(const std::string& type, Vector2D from, Vector2D to) {
    Vector2D mid((from.row + to.row) * 0.5, (from.col + to.col) * 0.5);
    projectiles.push_back({type, mid});
}

void Game::addGold(int amount) {
    gold += amount;
}

void Game::skipWave() {
    std::lock_guard<std::mutex> lock(gameMutex);
    activeWaveQueue.clear();
    for (auto it = entities.begin(); it != entities.end();) {
        if (dynamic_cast<Enemy*>(it->get()) != nullptr) {
            it = entities.erase(it);
        } else {
            ++it;
        }
    }
    status = GameStatus::WAITING;
    lastEventMessage = "[ADMIN] Skipped wave.";
}

void Game::forceSpawn(EntityType type, int r, int c) {
    std::lock_guard<std::mutex> lock(gameMutex);
    spawnEnemy(type, r, c);
}

std::string Game::inspectTile(int r, int c) const {
    std::lock_guard<std::mutex> lock(gameMutex);
    if (!map.isValid(r, c)) return "Out of bounds";
    int id = map.at(r, c);
    if (id == 0) return "Empty tile (" + std::to_string(r) + "," + std::to_string(c) + ")";
    for (const auto& e : entities) {
        if (e->getId() == id) return e->serialize();
    }
    return "Occupied by ID " + std::to_string(id);
}

std::string Game::getSnapshot() const {
    std::lock_guard<std::mutex> lock(gameMutex);
    std::ostringstream oss;

    std::string statusStr = "WAITING";
    if (status == GameStatus::RUNNING) statusStr = "RUNNING";
    else if (status == GameStatus::VICTORY) statusStr = "VICTORY";
    else if (status == GameStatus::DEFEAT) statusStr = "DEFEAT";

    int fHp = fortress ? fortress->getHp() : 0;
    int fMax = fortress ? fortress->getMaxHp() : 500;
    int fLvl = fortress ? fortress->getLevel() : 1;

    oss << "META|wave:" << currentWave
        << "|maxWaves:" << maxWaves
        << "|gold:" << gold
        << "|fortressHp:" << fHp
        << "|fortressMaxHp:" << fMax
        << "|fortressLvl:" << fLvl
        << "|status:" << statusStr << "\n";

    for (const auto& e : entities) {
        if (e->isAlive()) {
            oss << e->serialize() << "\n";
        }
    }

    for (const auto& p : projectiles) {
        oss << "PROJ|type:" << p.type << "|row:" << p.pos.row << "|col:" << p.pos.col << "\n";
    }

    oss << "EVENT|MSG:" << lastEventMessage << "\n";
    oss << "END_TICK\n";
    return oss.str();
}

#include "Entity.hpp"
#include "Game.hpp"
#include <algorithm>
#include <sstream>

Entity::Entity(int id, EntityType type, Vector2D pos, int hp, int size)
    : id(id), type(type), position(pos), hp(hp), maxHp(hp), size(size) {}

void Entity::takeDamage(int amount) {
    hp = std::max(0, hp - amount);
}

// --- Fortress ---
Fortress::Fortress(int id, Vector2D pos)
    : Entity(id, EntityType::FORTRESS, pos, 500, 5), level(1) {}

void Fortress::update(double /*dt*/, Game& /*world*/) {
    // Passive structure; upgraded/repaired via player actions
}

std::string Fortress::serialize() const {
    std::ostringstream oss;
    oss << "FORTRESS|id:" << id
        << "|row:" << position.row
        << "|col:" << position.col
        << "|hp:" << hp
        << "|maxHp:" << maxHp
        << "|lvl:" << level;
    return oss.str();
}

int Fortress::getUpgradeCost() const {
    switch (level) {
        case 1: return 150;
        case 2: return 300;
        case 3: return 500;
        case 4: return 800;
        default: return -1; // Max level 5
    }
}

bool Fortress::upgrade(int& playerGold) {
    int cost = getUpgradeCost();
    if (cost < 0 || playerGold < cost) return false;

    playerGold -= cost;
    level++;
    const int hpTable[] = {0, 500, 800, 1200, 1700, 2500};
    int diff = hpTable[level] - maxHp;
    maxHp = hpTable[level];
    hp += diff;
    return true;
}

bool Fortress::repair(int& playerGold) {
    if (hp >= maxHp || playerGold < 80) return false;
    playerGold -= 80;
    hp = std::min(maxHp, hp + 100);
    return true;
}

// --- GoldMine ---
GoldMine::GoldMine(int id, Vector2D pos)
    : Entity(id, EntityType::MINE, pos, 200, 2), incomeTimer(0.0) {}

void GoldMine::update(double dt, Game& world) {
    if (!isAlive() || world.getStatus() != GameStatus::RUNNING) return;
    incomeTimer += dt;
    if (incomeTimer >= 3.0) {
        incomeTimer -= 3.0;
        world.addGold(15);
    }
}

std::string GoldMine::serialize() const {
    std::ostringstream oss;
    oss << "MINE|id:" << id
        << "|row:" << position.row
        << "|col:" << position.col
        << "|hp:" << hp
        << "|maxHp:" << maxHp;
    return oss.str();
}

// --- Unit ---
Unit::Unit(int id, EntityType type, Vector2D pos, int hp, int damage, double range, double cooldown)
    : Entity(id, type, pos, hp, 1),
      damage(damage),
      range(range),
      attackCooldown(cooldown),
      cooldownTimer(0.0) {}
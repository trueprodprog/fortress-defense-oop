#include "Defenders.hpp"
#include "Enemies.hpp"
#include "Game.hpp"
#include <cmath>
#include <sstream>

Defender::Defender(int id, EntityType type, Vector2D pos, int cost, int hp, int damage, double range, double cooldown)
    : Unit(id, type, pos, hp, damage, range, cooldown), cost(cost), level(1) {}

void Defender::update(double dt, Game& world) {
    if (!isAlive()) return;
    if (cooldownTimer > 0.0) {
        cooldownTimer -= dt;
    }

    Entity* target = world.findNearestEnemy(getCenter(), range);
    if (target && cooldownTimer <= 0.0) {
        attack(*target, world);
        cooldownTimer = attackCooldown;
    }
}

bool Defender::upgrade(int& playerGold) {
    if (level >= 3) return false;
    int upgradeCost = static_cast<int>(cost * 0.5);
    if (playerGold < upgradeCost) return false;

    playerGold -= upgradeCost;
    level++;
    maxHp = static_cast<int>(maxHp * 1.3);
    hp = maxHp;
    damage = static_cast<int>(damage * 1.3);
    return true;
}

std::string Defender::serialize() const {
    std::ostringstream oss;
    oss << "UNIT|id:" << id
        << "|team:DEFENDER"
        << "|type:" << entityTypeToString(type)
        << "|row:" << position.row
        << "|col:" << position.col
        << "|hp:" << hp
        << "|maxHp:" << maxHp
        << "|lvl:" << level;
    return oss.str();
}

// --- MilitiaFootman ---
MilitiaFootman::MilitiaFootman(int id, Vector2D pos)
    : Defender(id, EntityType::FOOTMAN, pos, 40, 120, 12, 1.5, 1.0) {}

void MilitiaFootman::attack(Entity& target, Game& /*world*/) {
    target.takeDamage(damage);
}

// --- Archer ---
Archer::Archer(int id, Vector2D pos)
    : Defender(id, EntityType::ARCHER, pos, 70, 70, 18, 6.0, 1.2) {}

void Archer::attack(Entity& target, Game& world) {
    target.takeDamage(damage);
    world.addProjectile("ARROW", getCenter(), target.getCenter());
}

// --- BombardCannon ---
BombardCannon::BombardCannon(int id, Vector2D pos)
    : Defender(id, EntityType::CANNON, pos, 150, 90, 35, 7.0, 2.8), splashRadius(1.5) {}

void BombardCannon::attack(Entity& target, Game& world) {
    Vector2D impact = target.getCenter();
    world.damageEnemiesInRadius(impact, splashRadius, damage);
    world.addProjectile("CANNONBALL", getCenter(), impact);
}
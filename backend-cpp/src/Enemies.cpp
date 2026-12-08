#include "Enemies.hpp"
#include "Game.hpp"
#include <cmath>
#include <sstream>

Enemy::Enemy(int id, EntityType type, Vector2D pos, int hp, double speed, int damage, double range, double cooldown, int bounty)
    : Unit(id, type, pos, hp, damage, range, cooldown), speed(speed), bounty(bounty) {}

Entity* Enemy::selectTarget(Game& world) {
    return world.findNearestPlayerTarget(getCenter(), false);
}

void Enemy::update(double dt, Game& world) {
    if (!isAlive()) return;
    if (cooldownTimer > 0.0) {
        cooldownTimer -= dt;
    }

    Entity* target = selectTarget(world);
    if (!target) return;

    Vector2D myCenter = getCenter();
    Vector2D targetCenter = target->getCenter();
    double dist = myCenter.distanceTo(targetCenter);
    double effectiveRange = range + (target->getSize() * 0.4);

    if (dist <= effectiveRange) {
        if (cooldownTimer <= 0.0) {
            attack(*target, world);
            cooldownTimer = attackCooldown;
        }
    } else {
        Vector2D dir = targetCenter - myCenter;
        double len = std::sqrt(dir.row * dir.row + dir.col * dir.col);
        if (len > 1e-6) {
            position.row += (dir.row / len) * speed * dt;
            position.col += (dir.col / len) * speed * dt;
        }
    }
}

std::string Enemy::serialize() const {
    std::ostringstream oss;
    oss << "UNIT|id:" << id
        << "|team:ENEMY"
        << "|type:" << entityTypeToString(type)
        << "|row:" << position.row
        << "|col:" << position.col
        << "|hp:" << hp
        << "|maxHp:" << maxHp
        << "|lvl:1";
    return oss.str();
}

// --- OrcGrunt ---
OrcGrunt::OrcGrunt(int id, Vector2D pos)
    : Enemy(id, EntityType::GRUNT, pos, 80, 1.0, 10, 1.2, 1.2, 8) {}

void OrcGrunt::attack(Entity& target, Game& /*world*/) {
    target.takeDamage(damage);
}

// --- OrcWolfRider ---
OrcWolfRider::OrcWolfRider(int id, Vector2D pos)
    : Enemy(id, EntityType::WOLF_RIDER, pos, 65, 2.6, 14, 1.2, 1.0, 12) {}

Entity* OrcWolfRider::selectTarget(Game& world) {
    // Prioritizes 2x2 Gold Mines before Fortress/Defenders
    return world.findNearestPlayerTarget(getCenter(), true);
}

void OrcWolfRider::attack(Entity& target, Game& /*world*/) {
    target.takeDamage(damage);
}

// --- OrcArcher ---
OrcArcher::OrcArcher(int id, Vector2D pos)
    : Enemy(id, EntityType::ORC_ARCHER, pos, 60, 1.3, 12, 5.0, 1.5, 10) {}

void OrcArcher::attack(Entity& target, Game& world) {
    target.takeDamage(damage);
    world.addProjectile("ORC_ARROW", getCenter(), target.getCenter());
}


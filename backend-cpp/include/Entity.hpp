#pragma once

#include "Types.hpp"
#include <string>

class Game; // Forward declaration

class Entity {
protected:
    int id;
    EntityType type;
    Vector2D position;
    int hp;
    int maxHp;
    int size; // 1 for 1x1 units, 2 for 2x2 mines, 5 for 5x5 fortress

public:
    Entity(int id, EntityType type, Vector2D pos, int hp, int size);
    virtual ~Entity() = default;

    virtual void update(double dt, Game& world) = 0;
    virtual std::string serialize() const = 0;
    virtual void takeDamage(int amount);

    bool isAlive() const { return hp > 0; }
    int getId() const { return id; }
    EntityType getType() const { return type; }
    Vector2D getPosition() const { return position; }
    Vector2D getCenter() const { return Vector2D(position.row + size / 2.0, position.col + size / 2.0); }
    int getHp() const { return hp; }
    int getMaxHp() const { return maxHp; }
    int getSize() const { return size; }
};

class Fortress : public Entity {
private:
    int level;

public:
    Fortress(int id, Vector2D pos);

    void update(double dt, Game& world) override;
    std::string serialize() const override;

    int getUpgradeCost() const;
    bool upgrade(int& playerGold);
    bool repair(int& playerGold);
    int getLevel() const { return level; }
    double getArmorBonus() const { return (level - 1) * 0.05; }
};

class GoldMine : public Entity {
private:
    double incomeTimer;

public:
    GoldMine(int id, Vector2D pos);

    void update(double dt, Game& world) override;
    std::string serialize() const override;
};

class Unit : public Entity {
protected:
    int damage;
    double range;
    double attackCooldown;
    double cooldownTimer;

public:
    Unit(int id, EntityType type, Vector2D pos, int hp, int damage, double range, double cooldown);
    virtual void attack(Entity& target, Game& world) = 0;
};
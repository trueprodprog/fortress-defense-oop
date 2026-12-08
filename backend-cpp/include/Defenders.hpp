#pragma once

#include "Entity.hpp"

class Defender : public Unit {
protected:
    int cost;
    int level;

public:
    Defender(int id, EntityType type, Vector2D pos, int cost, int hp, int damage, double range, double cooldown);

    void update(double dt, Game& world) override;
    std::string serialize() const override;
    bool upgrade(int& playerGold);
    int getCost() const { return cost; }
    int getLevel() const { return level; }
};

class MilitiaFootman : public Defender {
public:
    MilitiaFootman(int id, Vector2D pos);
    void attack(Entity& target, Game& world) override;
};

class Archer : public Defender {
public:
    Archer(int id, Vector2D pos);
    void attack(Entity& target, Game& world) override;
};

class BombardCannon : public Defender {
private:
    double splashRadius;

public:
    BombardCannon(int id, Vector2D pos);
    void attack(Entity& target, Game& world) override;
};

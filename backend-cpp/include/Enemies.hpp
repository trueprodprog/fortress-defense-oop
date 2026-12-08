#pragma once

#include "Entity.hpp"

class Enemy : public Unit {
protected:
    double speed;
    int bounty;

    virtual Entity* selectTarget(Game& world);

public:
    Enemy(int id, EntityType type, Vector2D pos, int hp, double speed, int damage, double range, double cooldown, int bounty);

    void update(double dt, Game& world) override;
    std::string serialize() const override;
    int getBounty() const { return bounty; }
};

class OrcGrunt : public Enemy {
public:
    OrcGrunt(int id, Vector2D pos);
    void attack(Entity& target, Game& world) override;
};

class OrcWolfRider : public Enemy {
protected:
    Entity* selectTarget(Game& world) override; // Prioritizes Gold Mines

public:
    OrcWolfRider(int id, Vector2D pos);
    void attack(Entity& target, Game& world) override;
};

class OrcArcher : public Enemy {
public:
    OrcArcher(int id, Vector2D pos);
    void attack(Entity& target, Game& world) override;
};
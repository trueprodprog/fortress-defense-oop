#pragma once

#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

enum class EntityType {
    FORTRESS,
    MINE,
    FOOTMAN,
    ARCHER,
    WATCHTOWER,
    CANNON,
    KNIGHT,
    GRUNT,
    WOLF_RIDER,
    ORC_ARCHER,
    WARLORD,
    CHIEFTAIN
};

enum class GameStatus {
    WAITING,
    RUNNING,
    VICTORY,
    DEFEAT
};

struct Vector2D {
    double row;
    double col;

    Vector2D(double r = 0.0, double c = 0.0) : row(r), col(c) {}

    Vector2D operator+(const Vector2D& other) const {
        return Vector2D(row + other.row, col + other.col);
    }

    Vector2D operator-(const Vector2D& other) const {
        return Vector2D(row - other.row, col - other.col);
    }

    bool operator==(const Vector2D& other) const {
        return std::abs(row - other.row) < 1e-6 && std::abs(col - other.col) < 1e-6;
    }

    double distanceTo(const Vector2D& other) const {
        double dr = row - other.row;
        double dc = col - other.col;
        return std::sqrt(dr * dr + dc * dc);
    }
};

template <typename T>
class Grid {
private:
    int rows;
    int cols;
    std::vector<std::vector<T>> cells;

public:
    Grid(int r, int c, const T& defaultValue = T())
        : rows(r), cols(c), cells(r, std::vector<T>(c, defaultValue)) {
        if (r <= 0 || c <= 0) {
            throw std::invalid_argument("Grid dimensions must be positive");
        }
    }

    bool isValid(int r, int c) const {
        return r >= 0 && r < rows && c >= 0 && c < cols;
    }

    T& at(int r, int c) {
        if (!isValid(r, c)) {
            throw std::out_of_range("Grid coordinates out of bounds");
        }
        return cells[r][c];
    }

    const T& at(int r, int c) const {
        if (!isValid(r, c)) {
            throw std::out_of_range("Grid coordinates out of bounds");
        }
        return cells[r][c];
    }

    int getRows() const { return rows; }
    int getCols() const { return cols; }
};

inline std::string entityTypeToString(EntityType type) {
    switch (type) {
        case EntityType::FORTRESS:   return "FORTRESS";
        case EntityType::MINE:       return "MINE";
        case EntityType::FOOTMAN:    return "FOOTMAN";
        case EntityType::ARCHER:     return "ARCHER";
        case EntityType::WATCHTOWER: return "WATCHTOWER";
        case EntityType::CANNON:     return "CANNON";
        case EntityType::KNIGHT:     return "KNIGHT";
        case EntityType::GRUNT:      return "GRUNT";
        case EntityType::WOLF_RIDER: return "WOLF_RIDER";
        case EntityType::ORC_ARCHER: return "ORC_ARCHER";
        case EntityType::WARLORD:    return "WARLORD";
        case EntityType::CHIEFTAIN:  return "CHIEFTAIN";
    }
    return "UNKNOWN";
}
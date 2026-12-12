#pragma once

#include <cstddef>
#include <deque>
#include <vector>

struct Cell
{
    int x{};
    int y{};

    friend bool operator==(const Cell& a, const Cell& b) { return a.x == b.x && a.y == b.y; }
    friend bool operator!=(const Cell& a, const Cell& b) { return !(a == b); }
};

enum class Direction
{
    Up,
    Down,
    Left,
    Right
};

[[nodiscard]] Direction opposite(Direction direction);
[[nodiscard]] Cell      stepCell(Cell cell, Direction direction);

class Snake
{
public:
    void reset(int columns, int rows);
    void setDemoBody(std::vector<Cell> body);

    void queueDirection(Direction direction);
    Direction consumeDirection();

    [[nodiscard]] bool wouldHit(const Cell& next, bool growing) const;
    void               advance(Cell next, bool grow);
    void               grow(int extraCells);

    [[nodiscard]] const std::vector<Cell>& body() const { return body_; }
    [[nodiscard]] const std::vector<Cell>& previousBody() const { return previousBody_; }
    [[nodiscard]] Cell                     head() const { return body_.front(); }
    [[nodiscard]] Direction                direction() const { return direction_; }
    [[nodiscard]] std::size_t              size() const { return body_.size(); }

private:
    std::vector<Cell> body_;
    std::vector<Cell> previousBody_;
    std::deque<Direction> inputQueue_;
    Direction direction_ = Direction::Right;
};

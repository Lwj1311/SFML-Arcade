#include "Snake.hpp"

#include <algorithm>
#include <utility>

Direction opposite(Direction direction)
{
    switch (direction)
    {
        case Direction::Up: return Direction::Down;
        case Direction::Down: return Direction::Up;
        case Direction::Left: return Direction::Right;
        case Direction::Right: return Direction::Left;
    }
    return Direction::Right;
}

Cell stepCell(Cell cell, Direction direction)
{
    switch (direction)
    {
        case Direction::Up: --cell.y; break;
        case Direction::Down: ++cell.y; break;
        case Direction::Left: --cell.x; break;
        case Direction::Right: ++cell.x; break;
    }
    return cell;
}

void Snake::reset(int columns, int rows)
{
    body_.clear();
    inputQueue_.clear();
    direction_ = Direction::Right;

    const int headX = columns / 2;
    const int headY = rows / 2;
    for (int i = 0; i < 4; ++i)
        body_.push_back({headX - i, headY});

    previousBody_ = body_;
}

void Snake::setDemoBody(std::vector<Cell> body)
{
    body_ = std::move(body);
    previousBody_ = body_;
    inputQueue_.clear();
    if (body_.size() >= 2)
    {
        const Cell delta{body_[0].x - body_[1].x, body_[0].y - body_[1].y};
        if (delta.x > 0)
            direction_ = Direction::Right;
        else if (delta.x < 0)
            direction_ = Direction::Left;
        else if (delta.y > 0)
            direction_ = Direction::Down;
        else
            direction_ = Direction::Up;
    }
}

void Snake::queueDirection(Direction direction)
{
    const Direction reference = inputQueue_.empty() ? direction_ : inputQueue_.back();
    if (direction == reference || direction == opposite(reference))
        return;
    if (inputQueue_.size() < 3)
        inputQueue_.push_back(direction);
}

Direction Snake::consumeDirection()
{
    while (!inputQueue_.empty())
    {
        const Direction candidate = inputQueue_.front();
        inputQueue_.pop_front();
        if (candidate != direction_ && candidate != opposite(direction_))
        {
            direction_ = candidate;
            break;
        }
    }
    return direction_;
}

bool Snake::wouldHit(const Cell& next, bool growing) const
{
    const std::size_t count = growing ? body_.size() : body_.size() - 1;
    for (std::size_t i = 0; i < count; ++i)
    {
        if (body_[i] == next)
            return true;
    }
    return false;
}

void Snake::advance(Cell next, bool grow)
{
    previousBody_ = body_;

    body_.insert(body_.begin(), next);
    if (grow)
    {
        // The old tail stays in place, which makes the snake one cell longer.
        previousBody_.push_back(previousBody_.back());
    }
    else
    {
        body_.pop_back();
    }
}

void Snake::grow(int extraCells)
{
    for (int i = 0; i < extraCells && !body_.empty(); ++i)
    {
        body_.push_back(body_.back());
        if (!previousBody_.empty())
            previousBody_.push_back(previousBody_.back());
    }
}

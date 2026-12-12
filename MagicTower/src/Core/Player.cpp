#include "Player.hpp"

namespace mt {

bool Player::tryMove(const Level& level, Vec2i delta)
{
    const Vec2i target{position.x + delta.x, position.y + delta.y};
    if (!level.isWalkable(target))
        return false;

    position = target;
    return true;
}

}  // namespace mt
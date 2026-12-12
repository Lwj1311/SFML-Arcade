#include "Player.hpp"

namespace mt {

void Player::applyItem(const ItemDef& item)
{
    switch (item.effect)
    {
        case ItemEffect::Hp:
            hp += item.value;  // classic behaviour: potions may exceed the start value
            break;
        case ItemEffect::Atk:
            atk += item.value;
            break;
        case ItemEffect::Def:
            def += item.value;
            break;
        case ItemEffect::Gold:
            gold += item.value;
            break;
        case ItemEffect::KeyYellow:
            keys.yellow += item.value;
            break;
        case ItemEffect::KeyBlue:
            keys.blue += item.value;
            break;
        case ItemEffect::KeyRed:
            keys.red += item.value;
            break;
    }
}

}  // namespace mt
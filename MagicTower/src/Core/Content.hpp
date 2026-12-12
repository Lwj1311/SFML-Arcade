#pragma once

#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>

namespace mt {

// Item effects are a closed enum on purpose: adding a new *kind* of effect is a
// code change, adding a new item of an existing kind is a JSON edit.
enum class ItemEffect : std::uint8_t
{
    Hp,
    Atk,
    Def,
    Gold,
    KeyYellow,
    KeyBlue,
    KeyRed,
};

// 怪物技能位：全部是确定性的数值修正，没有随机与状态机，
// 这样"战前预估损失"才能和实战完全一致（见 magictower-rules）。
struct MonsterSkills
{
    bool firstStrike{false};    // 先攻：怪物多打一次
    bool doubleAttack{false};   // 连击：每回合攻击两次
    bool magicAttack{false};    // 魔法攻击：伤害无视勇士防御
    bool undead{false};         // 不死：勇士伤害减半（最少 1）
    int  drain{0};              // 吸血：怪物每回合回复的 HP
};

struct MonsterDef
{
    std::string   id;
    std::string   name;
    int           hp{};
    int           atk{};
    int           def{};
    int           gold{};
    MonsterSkills skills{};
};

struct ItemDef
{
    std::string id;
    std::string name;
    ItemEffect  effect{ItemEffect::Hp};
    int         value{};
};

// Global tables loaded from assets/data/*.json. Levels never carry stats, only
// type ids, so rebalancing touches one file (see magictower-level-data).
class Content
{
public:
    static bool load(const std::filesystem::path& dataDirectory, Content& out, std::string& error);

    [[nodiscard]] const MonsterDef* monster(std::string_view id) const;
    [[nodiscard]] const ItemDef*    item(std::string_view id) const;

    [[nodiscard]] std::size_t monsterCount() const { return monsters_.size(); }
    [[nodiscard]] std::size_t itemCount() const { return items_.size(); }

private:
    std::map<std::string, MonsterDef, std::less<>> monsters_;
    std::map<std::string, ItemDef, std::less<>>    items_;
};

// Exposed for the tests: maps a JSON effect name to the enum.
[[nodiscard]] bool parseItemEffect(std::string_view name, ItemEffect& out);

}  // namespace mt
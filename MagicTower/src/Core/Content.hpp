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

struct MonsterDef
{
    std::string id;
    std::string name;
    int         hp{};
    int         atk{};
    int         def{};
    int         gold{};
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
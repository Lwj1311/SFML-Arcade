#include "Content.hpp"

#include <nlohmann/json.hpp>

#include <fstream>
#include <string>

namespace mt {
namespace {

bool readJson(const std::filesystem::path& path, nlohmann::json& out, std::string& error)
{
    std::ifstream stream(path, std::ios::binary);
    if (!stream)
    {
        error = "无法打开 " + path.string();
        return false;
    }

    try
    {
        stream >> out;
    }
    catch (const std::exception& exception)
    {
        error = path.filename().string() + " 解析失败: " + exception.what();
        return false;
    }
    return true;
}

}  // namespace

bool parseItemEffect(std::string_view name, ItemEffect& out)
{
    if (name == "hp")
        out = ItemEffect::Hp;
    else if (name == "atk")
        out = ItemEffect::Atk;
    else if (name == "def")
        out = ItemEffect::Def;
    else if (name == "gold")
        out = ItemEffect::Gold;
    else if (name == "key_yellow")
        out = ItemEffect::KeyYellow;
    else if (name == "key_blue")
        out = ItemEffect::KeyBlue;
    else if (name == "key_red")
        out = ItemEffect::KeyRed;
    else
        return false;
    return true;
}

bool Content::load(const std::filesystem::path& dataDirectory, Content& out, std::string& error)
{
    out.monsters_.clear();
    out.items_.clear();

    nlohmann::json monsters;
    if (!readJson(dataDirectory / "monsters.json", monsters, error))
        return false;

    for (const auto& entry : monsters.at("monsters"))
    {
        MonsterDef def;
        def.id   = entry.at("id").get<std::string>();
        def.name = entry.at("name").get<std::string>();
        def.hp   = entry.at("hp").get<int>();
        def.atk  = entry.at("atk").get<int>();
        def.def  = entry.at("def").get<int>();
        def.gold = entry.at("gold").get<int>();
        out.monsters_.emplace(def.id, std::move(def));
    }

    nlohmann::json items;
    if (!readJson(dataDirectory / "items.json", items, error))
        return false;

    for (const auto& entry : items.at("items"))
    {
        ItemDef def;
        def.id   = entry.at("id").get<std::string>();
        def.name = entry.at("name").get<std::string>();
        if (!parseItemEffect(entry.at("effect").get<std::string>(), def.effect))
        {
            error = "items.json 中未知的 effect: " + entry.at("effect").get<std::string>();
            return false;
        }
        def.value = entry.at("value").get<int>();
        out.items_.emplace(def.id, std::move(def));
    }

    return true;
}

const MonsterDef* Content::monster(std::string_view id) const
{
    const auto it = monsters_.find(id);
    return it == monsters_.end() ? nullptr : &it->second;
}

const ItemDef* Content::item(std::string_view id) const
{
    const auto it = items_.find(id);
    return it == items_.end() ? nullptr : &it->second;
}

}  // namespace mt
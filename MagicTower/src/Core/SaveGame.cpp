#include "SaveGame.hpp"

#include "GameState.hpp"

#include <nlohmann/json.hpp>

#include <fstream>
#include <system_error>

namespace mt {
namespace {

using json = nlohmann::json;

// 只做"能读就读，读不出就报错"的严格解析：缺字段视为损坏，
// 免得半张存档被当成默认值悄悄载入。
bool readInt(const json& object, const char* key, int& out)
{
    if (!object.contains(key) || !object.at(key).is_number_integer())
        return false;
    out = object.at(key).get<int>();
    return true;
}

}  // namespace

bool saveFileExists(const std::filesystem::path& path)
{
    std::error_code error;
    return std::filesystem::exists(path, error) && std::filesystem::is_regular_file(path, error);
}

bool saveGame(const GameState& state, const std::filesystem::path& path, std::string& error)
{
    const Snapshot snapshot = state.snapshot();

    json document;
    document["version"] = SaveData::kVersion;
    document["player"]  = {
        {"hp", snapshot.player.hp},
        {"atk", snapshot.player.atk},
        {"def", snapshot.player.def},
        {"gold", snapshot.player.gold},
        {"keys",
         {
             {"yellow", snapshot.player.keys.yellow},
             {"blue", snapshot.player.keys.blue},
             {"red", snapshot.player.keys.red},
         }},
    };
    document["position"] = {
        {"floor", snapshot.floor},
        {"x", snapshot.player.position.x},
        {"y", snapshot.player.position.y},
    };

    document["consumed"] = json::array();
    for (const auto& entry : snapshot.consumed)
        document["consumed"].push_back(json::array({entry.first, entry.second}));

    std::error_code code;
    if (!path.parent_path().empty())
        std::filesystem::create_directories(path.parent_path(), code);

    std::filesystem::path temporary = path;
    temporary += ".tmp";

    {
        std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
        if (!stream)
        {
            error = "无法写入 " + temporary.string();
            return false;
        }
        stream << document.dump(2) << '\n';
        if (!stream)
        {
            error = "写入存档失败 " + temporary.string();
            return false;
        }
    }

    std::filesystem::rename(temporary, path, code);
    if (code)
    {
        std::filesystem::remove(temporary, code);
        error = "存档替换失败 " + path.string();
        return false;
    }
    return true;
}

bool loadGame(GameState& state, const std::filesystem::path& path, std::string& error)
{
    std::ifstream stream(path, std::ios::binary);
    if (!stream)
    {
        error = "找不到存档 " + path.string();
        return false;
    }

    json document;
    try
    {
        stream >> document;
    }
    catch (const std::exception& exception)
    {
        error = std::string("存档解析失败: ") + exception.what();
        return false;
    }

    if (!document.is_object() || !document.contains("version"))
    {
        error = "存档缺少 version 字段";
        return false;
    }
    const int version = document.at("version").get<int>();
    if (version != SaveData::kVersion)
    {
        // 目前只有 v1；真加字段时在这里写 migrate(v1 -> v2)，不要静默加载。
        error = "存档版本不支持: " + std::to_string(version);
        return false;
    }

    Snapshot snapshot;

    if (!document.contains("player") || !document.contains("position"))
    {
        error = "存档缺少 player 或 position";
        return false;
    }
    const json& player   = document.at("player");
    const json& position = document.at("position");
    if (!readInt(player, "hp", snapshot.player.hp) || !readInt(player, "atk", snapshot.player.atk) ||
        !readInt(player, "def", snapshot.player.def) ||
        !readInt(player, "gold", snapshot.player.gold))
    {
        error = "存档 player 字段不完整";
        return false;
    }
    if (player.contains("keys"))
    {
        const json& keys = player.at("keys");
        readInt(keys, "yellow", snapshot.player.keys.yellow);
        readInt(keys, "blue", snapshot.player.keys.blue);
        readInt(keys, "red", snapshot.player.keys.red);
    }

    if (!readInt(position, "floor", snapshot.floor) || !readInt(position, "x", snapshot.player.position.x) ||
        !readInt(position, "y", snapshot.player.position.y))
    {
        error = "存档 position 字段不完整";
        return false;
    }
    if (snapshot.floor < 1)
    {
        error = "存档楼层非法: " + std::to_string(snapshot.floor);
        return false;
    }

    if (document.contains("consumed"))
    {
        for (const auto& entry : document.at("consumed"))
        {
            if (!entry.is_array() || entry.size() != 2)
            {
                error = "存档 consumed 条目非法";
                return false;
            }
            snapshot.consumed.emplace_back(entry[0].get<int>(), entry[1].get<std::uint32_t>());
        }
    }

    return state.restore(snapshot, error);
}

}  // namespace mt
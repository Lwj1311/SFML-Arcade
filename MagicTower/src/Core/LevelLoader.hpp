#pragma once

#include "Content.hpp"
#include "Level.hpp"

#include <filesystem>
#include <string>

namespace mt {

struct LevelInfo
{
    int floor{1};
};

// Parses a level file: a small header (@floor, @legend) followed by exactly
// 11 map rows. Terrain comes from fixed glyphs, entities from the legend.
// Errors name the offending line so a broken level is never silently skipped.
bool loadLevel(const std::filesystem::path& path,
               const Content&                 content,
               Level&                         level,
               LevelInfo&                     info,
               std::string&                   error);

}  // namespace mt
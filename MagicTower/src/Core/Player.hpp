#pragma once

#include "Level.hpp"
#include "Types.hpp"

namespace mt {

// The hero. M0 carries attributes but only movement/keys are consumed yet;
// battle and pickup land in M1 (see magictower-rules).
struct Player
{
    int  hp{1000};
    int  atk{10};
    int  def{10};
    int  gold{0};
    Keys keys{};

    Vec2i position{};

    // Returns false when the move must be refused (out of bounds or wall).
    // Interaction dispatch (pickup / door / battle / talk / stairs / lever)
    // replaces the body of this function in M1 -- callers keep the same shape.
    bool tryMove(const Level& level, Vec2i delta);

    void placeAt(Vec2i spawn) { position = spawn; }
};

}  // namespace mt
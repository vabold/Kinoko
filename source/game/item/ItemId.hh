#pragma once

namespace Kinoko::Item {

/// @brief Unique identifiers for the different items in the game
/// @details We only care about triple mushrooms for the purposes of time trials.
enum class ItemId {
    TripleMushroom = 0x5, ///< Three mushroom boosts
    None = 0x14,          ///< No item
};

} // namespace Kinoko::Item

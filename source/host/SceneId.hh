#pragma once

namespace Kinoko::Host {

/// @brief The IDs of the scenes that @ref SceneCreatorDynamic can create
/// @details The values match the base game's scene IDs. Kinoko only implements two of them.
enum class SceneId {
    Root = 0, ///< The root scene, which is the parent of every other scene
    Race = 2, ///< The race scene
};

} // namespace Kinoko::Host

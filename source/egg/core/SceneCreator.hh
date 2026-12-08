#pragma once

namespace Kinoko::EGG {

class Scene;

/// @brief Interface for creating and destroying scenes by ID
/// @details Used by @ref SceneManager. Kinoko's implementation is @ref Host::SceneCreatorDynamic.
class SceneCreator {
public:
    /// @brief Creates a scene
    /// @param sceneID The ID of the scene to create
    /// @return The new scene
    [[nodiscard]] virtual Scene *create(int sceneID) const = 0;

    /// @brief Called when a scene is destroyed, to clean up anything the creator made for it
    /// @param sceneID The ID of the scene being destroyed
    virtual void destroy(int sceneID) const = 0;
};

} // namespace Kinoko::EGG

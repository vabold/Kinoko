#include "SceneCreatorDynamic.hh"

#include <egg/core/Heap.hh>

#include <game/scene/RaceScene.hh>
#include <game/scene/RootScene.hh>

namespace Kinoko::Host {

/// @brief Creates a scene
/// @param sceneId The ID of the scene to create, which must be a @ref SceneId
/// @return A pointer to the new scene
/// @details Calls @ref Create().
EGG::Scene *SceneCreatorDynamic::create(int sceneId) const {
    return Create(static_cast<SceneId>(sceneId));
}

/// @brief Destroys a scene
/// @param sceneId The ID of the scene to destroy, which must be a @ref SceneId
/// @details Calls @ref Destroy().
void SceneCreatorDynamic::destroy(int sceneId) const {
    Destroy(static_cast<SceneId>(sceneId));
}

/// @addr{0x8054AA64}
/// @brief Creates the scene for the given ID
/// @param sceneId The ID of the scene to create
/// @return A pointer to the new scene
/// @details Panics if Kinoko doesn't implement the scene.
EGG::Scene *SceneCreatorDynamic::Create(SceneId sceneId) {
    switch (sceneId) {
    case SceneId::Root:
        return EGG::egg_new<Scene::RootScene>();
    case SceneId::Race:
        return EGG::egg_new<Scene::RaceScene>();
    default:
        PANIC("Unreachable scene creation!");
    }
}

/// @addr{0x8054AB28}
/// @brief Destroys the scene for the given ID
/// @param sceneId The ID of the scene to destroy
/// @details The base game does nothing here, so neither does Kinoko. Panics if Kinoko doesn't
/// implement the scene.
void SceneCreatorDynamic::Destroy(SceneId sceneId) {
    switch (sceneId) {
    case SceneId::Root:
    case SceneId::Race:
        // The base game doesn't do anything, so we don't either
        break;
    default:
        PANIC("Unreachable scene deletion!");
    }
}

} // namespace Kinoko::Host

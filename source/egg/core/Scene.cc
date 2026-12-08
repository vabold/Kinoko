#include "Scene.hh"

#include "egg/core/SceneManager.hh"

namespace Kinoko::EGG {

/// @addr{0x8023AD10}
/// @brief Constructor
/// @details The scene uses the heap that @ref SceneManager::createScene() just created for it.
Scene::Scene() : m_heap(SceneManager::HeapForCreateScene()) {
    m_parent = nullptr;
    m_child = nullptr;
    m_id = -1;
    m_sceneMgr = nullptr;
}

/// @addr{0x8023AD84}
/// @brief Destructor
Scene::~Scene() = default;

/// @brief Updates the scene each frame
/// @details Does nothing by default.
void Scene::calc() {}

/// @brief Called after the scene is created, to set it up
/// @details Does nothing by default.
void Scene::enter() {}

/// @brief Called before the scene is destroyed, to clean it up
/// @details Does nothing by default.
void Scene::exit() {}

/// @brief Resets the scene to its starting state
/// @details Does nothing by default.
void Scene::reinit() {}

/// @brief Called when this scene becomes the current scene again after its child is destroyed
/// @details Does nothing by default.
void Scene::incoming_childDestroy() {}

/// @brief Called before a child scene is created on top of this scene
/// @details Does nothing by default.
void Scene::outgoing_childCreate() {}

} // namespace Kinoko::EGG

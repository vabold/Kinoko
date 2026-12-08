#include "SceneManager.hh"

#include "egg/core/ExpHeap.hh"
#include "egg/core/FrmHeap.hh"

namespace Kinoko::EGG {

/// @addr{0x8023ADDC}
/// @brief Constructor
/// @param creator Creates and destroys scenes by ID
SceneManager::SceneManager(SceneCreator *creator) : m_creator(creator) {
    m_currentScene = nullptr;
    m_prevSceneId = -1;
    m_currentSceneId = -1;
    m_nextSceneId = -1;
}

/// @brief Destructor
SceneManager::~SceneManager() = default;

/// @addr{0x8023AE60}
/// @brief Updates the scene manager each frame
/// @details Updates the current scene through @ref calcCurrentScene().
void SceneManager::calc() {
    calcCurrentScene();
}

/// @addr{0x8023B588}
/// @brief Updates the current scene, if there is one
void SceneManager::calcCurrentScene() {
    if (!m_currentScene) {
        return;
    }

    m_currentScene->calc();
}

/// @addr{0x8023B248}
/// @brief Creates a scene on top of another scene
/// @param id The ID of the scene to create
/// @param parent The scene to create it on top of
/// @details Calls @ref Scene::outgoing_childCreate() on the parent first.
void SceneManager::createChildScene(int id, Scene *parent) {
    outgoingParentScene(parent);
    setNextSceneId(id);
    setupNextSceneId();
    createScene(id, parent);
}

/// @addr{0x8023AF84}
/// @brief Destroys every scene, then creates a new root scene
/// @param nextSceneId The ID of the scene to create
void SceneManager::changeScene(int nextSceneId) {
    while (m_currentScene) {
        destroyCurrentSceneNoIncoming(true);
    }

    changeSiblingScene(nextSceneId);
}

/// @addr{0x8023AFE0}
/// @brief Replaces the current scene with a new scene that has the same parent
/// @param nextSceneId The ID of the scene to create
void SceneManager::changeSiblingScene(int nextSceneId) {
    setNextSceneId(nextSceneId);
    changeSiblingScene();
}

/// @addr{0x8023B0E4}
/// @brief Creates a scene and its heap, and makes it the current scene
/// @param id The ID of the scene to create
/// @param parent The scene's parent, or `nullptr` for a root scene
/// @details The scene's heap takes all of the parent scene's free memory, or all of
/// @ref s_rootHeap's for a root scene. It becomes the current heap, so the scene and everything it
/// allocates live in it. The parent heap is unlocked while the new heap is allocated, then locked
/// again if it was locked before. Finally, calls @ref Scene::enter() on the new scene.
void SceneManager::createScene(int id, Scene *parent) {
    Heap *parentHeap = parent ? parent->heap() : s_rootHeap;

    // We need to preserve the locked status to reinstate it later
    bool locked = parentHeap->tstDisableAllocation();
    if (locked) {
        parentHeap->enableAllocation();
    }

#ifdef BUILD_DEBUG
    ExpHeap *newHeap = ExpHeap::Create(-1, parentHeap, s_heapOptionFlg);
#else
    // Frame heaps are faster, but a scene heap that has child scene heaps must be able to free them
    Heap *newHeap = nullptr;
    if (parentHeap == s_rootHeap) {
        // The RootScene needs to have ExpHeap or else we can't delete the child FrmHeap
        newHeap = ExpHeap::Create(-1, parentHeap, s_heapOptionFlg);
    } else {
        newHeap = FrmHeap::Create(-1, parentHeap, s_heapOptionFlg);
    }
#endif
    s_heapForCreateScene = newHeap;

    if (locked) {
        parentHeap->disableAllocation();
    }

    newHeap->becomeCurrentHeap();
    newHeap->setName("DefaultSceneHeap");

    Scene *newScene = m_creator->create(id);

    if (parent) {
        parent->setChild(newScene);
    }

    m_currentScene = newScene;
    newScene->setId(id);
    newScene->setParent(parent);
    newScene->setSceneMgr(this);
    newScene->enter();
}

/// @addr{0x8023B3F0}
/// @brief Destroys a scene, its child scenes and its heap
/// @param scene The scene to destroy
/// @details Calls @ref Scene::exit() on the scene before destroying its children. The parent
/// scene, if there is one, becomes the current scene, and its heap becomes the current heap.
void SceneManager::destroyScene(Scene *scene) {
    scene->exit();
    if (scene->child()) {
        destroyScene(scene->child());
    }

    Scene *parent = scene->parent();
    m_creator->destroy(scene->id());

    // ADDED: The original library does not actually delete the scene, but we run into leaks
    // So, we delete the scene that's provided to the function
    auto *heap = scene->heap();
    EGG::egg_delete(scene);

    m_currentScene = nullptr;

    if (parent) {
        parent->setChild(nullptr);
        m_currentScene = parent;
    }

    heap->destroy();
    Heap *parentHeap = parent ? parent->heap() : s_rootHeap;
    parentHeap->becomeCurrentHeap();
}

/// @addr{0x8023AEF8}
/// @brief Calls @ref Scene::reinit() on the current scene, if there is one
void SceneManager::reinitCurrentScene() {
    if (m_currentScene) {
        m_currentScene->reinit();
    }
}

/// @addr{0x8023B064}
/// @brief Replaces the current scene with a new scene that has the same parent
/// @details The new scene's ID is @ref m_nextSceneId.
void SceneManager::changeSiblingScene() {
    Scene *parentScene = m_currentScene ? m_currentScene->parent() : nullptr;

    if (m_currentScene) {
        destroyScene(m_currentScene);
        m_currentScene = nullptr;
    }

    int nextSceneId = m_nextSceneId;
    setupNextSceneId();
    createScene(nextSceneId, parentScene);
}

/// @addr{0x8023B92C}
/// @brief Calls @ref Scene::outgoing_childCreate() on a scene
/// @param parent The scene that a child scene is about to be created on top of
void SceneManager::outgoingParentScene(Scene *parent) {
    parent->outgoing_childCreate();
}

/// @addr{0x8023B2AC}
/// @brief Destroys the current scene without notifying its parent
/// @param destroyRootIfNoParent Whether to destroy the current scene if it's a root scene
/// @return `true` if the current scene had a parent, which is now the current scene, `false`
/// otherwise
bool SceneManager::destroyCurrentSceneNoIncoming(bool destroyRootIfNoParent) {
    if (!m_currentScene) {
        return false;
    }

    Scene *parent = m_currentScene->parent();
    if (parent) {
        destroyScene(parent->child());
        setNextSceneId(parent->id());
        setupNextSceneId();
        return true;
    }

    if (destroyRootIfNoParent) {
        destroyScene(m_currentScene);
        setNextSceneId(-1);
        setupNextSceneId();
    }

    return false;
}

/// @addr{0x8023B910}
/// @brief Makes the next scene ID the current scene ID
/// @details The current ID becomes the previous ID, and the next ID is reset to -1.
void SceneManager::setupNextSceneId() {
    m_prevSceneId = m_currentSceneId;
    m_currentSceneId = m_nextSceneId;
    m_nextSceneId = -1;
}

Heap *SceneManager::s_heapForCreateScene = nullptr;
u16 SceneManager::s_heapOptionFlg = DEFAULT_OPT;
Heap *SceneManager::s_rootHeap = nullptr;

} // namespace Kinoko::EGG

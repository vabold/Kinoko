#pragma once

#include "egg/core/Scene.hh"
#include "egg/core/SceneCreator.hh"

namespace Kinoko {

namespace Host {

class Context;

} // namespace Host

namespace EGG {

/// @brief Manages the stack of scenes and the transitions between them
/// @details Scenes are created through a @ref SceneCreator. Each new scene gets its own heap,
/// allocated from its parent scene's heap, or from @ref s_rootHeap for a root scene.
class SceneManager {
    /// @brief Saves and restores @ref s_heapForCreateScene and @ref s_heapOptionFlg, and the
    /// contents of @ref s_rootHeap, when switching contexts
    friend class Host::Context;

public:
    SceneManager(SceneCreator *creator);
    ~SceneManager();

    void calc();
    void createChildScene(int id, Scene *parent);
    void changeScene(int nextSceneId);
    void changeSiblingScene(int nextSceneId);
    void createScene(int id, Scene *parent);
    void destroyScene(Scene *scene);
    void reinitCurrentScene();

    /// @beginSetters

    /// @brief Sets the ID of the scene to change to next
    /// @param id The scene ID
    void setNextSceneId(int id) {
        m_nextSceneId = id;
    }

    /// @brief Sets the heap that root scenes' heaps are allocated from
    /// @param heap The root heap
    static void SetRootHeap(Heap *heap) {
        s_rootHeap = heap;
    }

    /// @endSetters

    /// @beginGetters

    /// @brief Gets the current scene
    /// @return The scene at the top of the stack, or `nullptr` if there is none
    [[nodiscard]] Scene *currentScene() const {
        return m_currentScene;
    }

    /// @brief Gets the ID of the current scene
    /// @return The scene ID, or -1 if there is no current scene
    [[nodiscard]] int currentSceneId() const {
        return m_currentSceneId;
    }

    /// @brief Gets the heap for the scene being created
    /// @return The heap that @ref createScene() most recently created
    [[nodiscard]] static Heap *HeapForCreateScene() {
        return s_heapForCreateScene;
    }

    /// @endGetters

private:
    void calcCurrentScene();
    void changeSiblingScene();
    void outgoingParentScene(Scene *parent);
    bool destroyCurrentSceneNoIncoming(bool destroyRootIfNoParent);
    void setupNextSceneId();

    SceneCreator *const m_creator; ///< Creates and destroys scenes by ID
    Scene *m_currentScene;         ///< The scene at the top of the stack
    int m_nextSceneId;             ///< The ID of the scene to change to next
    int m_currentSceneId;          ///< The ID of @ref m_currentScene
    int m_prevSceneId;             ///< The ID of the previous current scene

    static Heap *s_heapForCreateScene; ///< The heap @ref createScene() most recently created
    static u16 s_heapOptionFlg;        ///< The option flags for new scene heaps

    static Heap *s_rootHeap; ///< The heap that root scenes' heaps are allocated from
};

} // namespace EGG

} // namespace Kinoko

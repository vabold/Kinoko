#pragma once

#include <Common.hh>

namespace Kinoko::EGG {

class SceneManager;

/// @brief Base class for all scenes
/// @details A scene holds one part of the game, such as the menu or the race. Each scene has its
/// own heap, created by @ref SceneManager, which is destroyed with the scene. That frees everything
/// the scene allocated when moving to a different scene. Scenes form a stack: a scene can have one
/// child scene running on top of it. Derived scenes override the virtual functions they need.
class Scene : Disposer {
public:
    Scene();
    virtual ~Scene();

    virtual void calc();
    virtual void enter();
    virtual void exit();
    virtual void reinit();
    virtual void incoming_childDestroy();
    virtual void outgoing_childCreate();

    /// @beginSetters

    /// @brief Sets the scene's parent
    /// @param parent The parent scene, or `nullptr` for a root scene
    void setParent(Scene *parent) {
        m_parent = parent;
    }

    /// @brief Sets the scene's child
    /// @param child The child scene, or `nullptr` for none
    void setChild(Scene *child) {
        m_child = child;
    }

    /// @brief Sets the scene's ID
    /// @param id The ID
    void setId(int id) {
        m_id = id;
    }

    /// @brief Sets the scene manager that owns the scene
    /// @param sceneMgr The scene manager
    void setSceneMgr(SceneManager *sceneMgr) {
        m_sceneMgr = sceneMgr;
    }

    /// @endSetters

    /// @beginGetters

    /// @brief Gets the scene's heap
    /// @return The heap the scene and its allocations live in
    [[nodiscard]] Heap *heap() const {
        return m_heap;
    }

    /// @brief Gets the scene's parent
    /// @return The parent scene, or `nullptr` for a root scene
    [[nodiscard]] Scene *parent() const {
        return m_parent;
    }

    /// @brief Gets the scene's child
    /// @return The child scene, or `nullptr` if it has none
    [[nodiscard]] Scene *child() const {
        return m_child;
    }

    /// @brief Gets the scene's ID
    /// @return The ID, or -1 if it hasn't been set
    [[nodiscard]] int id() const {
        return m_id;
    }

    /// @brief Gets the scene manager that owns the scene
    /// @return The scene manager
    [[nodiscard]] SceneManager *sceneMgr() const {
        return m_sceneMgr;
    }

    /// @endGetters

protected:
    Heap *const m_heap;       ///< The heap the scene and its allocations live in
    Scene *m_parent;          ///< The parent scene, or `nullptr` for a root scene
    Scene *m_child;           ///< The child scene, or `nullptr` if it has none
    int m_id;                 ///< The scene's ID, or -1 if it hasn't been set
    SceneManager *m_sceneMgr; ///< The scene manager that owns the scene
};

} // namespace Kinoko::EGG

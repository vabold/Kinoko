#pragma once

#include <Types.hh>

#include "game/system/MultiDvdArchive.hh"

#include <egg/core/Scene.hh>

#ifdef BUILD_DEBUG
#include <egg/core/ExpHeap.hh>
#endif // BUILD_DEBUG

/// @brief Pertains to scene handling
namespace Kinoko::Scene {

/// @brief Interface for menu and race scenes
class GameScene : public EGG::Scene {
public:
    GameScene();
    ~GameScene() override;

    void calc() final;
    void enter() final;
    void exit() final;
    void reinit() final;

    virtual void onReinit();

protected:
    /// @brief Creates the singletons that the scene needs to function
    virtual void createEngines() = 0;

    /// @brief Initializes the singletons created by @ref createEngines()
    virtual void initEngines() = 0;

    /// @brief Every frame, updates the singletons created by @ref createEngines()
    virtual void calcEngines() = 0;

    /// @brief Destroys the singletons created by @ref createEngines()
    virtual void destroyEngines() = 0;

    /// @brief Performs initial setup for the scene, such as loading its resources
    virtual void configure() = 0;

    void appendResource(System::MultiDvdArchive *archive, s32 id);

    static void InitCamera();

private:
    /// @brief An archive loaded by the scene, which is unmounted when the scene exits
    struct Resource {
        /// @addr{Inlined in 0x8051AA58}
        /// @brief Constructor
        /// @param archive The loaded archive
        /// @param id The ID of the archive
        Resource(System::MultiDvdArchive *archive, s32 id) : archive(archive), id(id) {}

        /// @brief Default destructor
        ~Resource() = default;

        System::MultiDvdArchive *archive; ///< The loaded archive
        s32 id;                           ///< The ID of the archive (see @ref System::ArchiveId)
    };

    void initScene();
    void deinitScene();
    void unmountResources();

#ifdef BUILD_DEBUG
    void checkMemory();
    void getMemoryLeakTags();
    [[nodiscard]] size_t getMemoryLeakTagCount();

    static void ViewTags(void *block, Abstract::Memory::MEMiHeapHead *heap, uintptr_t param);
    static void IncreaseTagCount(void *block, Abstract::Memory::MEMiHeapHead *heap,
            uintptr_t param);
#endif // BUILD_DEBUG

    static void CalcCamera();

    alloc_list<Resource *> m_resources; ///< List of all active resources in the scene

    /// @brief ID of the next scene to transition to, or -1 to reenter this scene on reinit
    int m_nextSceneId;

#ifdef BUILD_DEBUG
    /// @brief The memory used by each `GroupID` in the scene's heap
    EGG::ExpHeap::GroupSizeRecord m_groupSizeRecord;

    /// @brief The memory used in the scene's heap when the scene was constructed
    /// @details Used to detect memory leaks when the scene is destroyed.
    size_t m_totalMemoryUsed;
#endif // BUILD_DEBUG
};

} // namespace Kinoko::Scene

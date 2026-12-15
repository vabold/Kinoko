#include "RootScene.hh"

#include "game/system/KPadDirector.hh"
#include "game/system/RaceConfig.hh"
#include "game/system/ResourceManager.hh"

#include <egg/core/SceneManager.hh>
#include <host/SceneId.hh>

#include <ScopeLock.hh>

namespace Kinoko::Scene {

/// @addr{0x80542878}
/// @brief Constructor
/// @details Sets the heap's name to `"RootSceneHeap"` for logging purposes.
RootScene::RootScene() {
    m_heap->setName("RootSceneHeap");
}

/// @addr{0x805429A8}
/// @brief Default virtual destructor
RootScene::~RootScene() = default;

/// @addr{0x80543B84}
/// @brief Called when the scene is entered
/// @details Creates and initializes the root singletons via @ref allocate() and @ref init(), then
/// creates the race scene as a child scene. In debug builds, also logs the scene's memory usage.
void RootScene::enter() {
    allocate();
    init();
#ifdef BUILD_DEBUG
    checkMemory();
#endif // BUILD_DEBUG
    m_sceneMgr->createChildScene(static_cast<int>(Host::SceneId::Race), this);
}

/// @brief Called when the scene is destroyed
/// @details Destroys the singletons for @ref System::RaceConfig, @ref System::KPadDirector, and
/// @ref System::ResourceManager.
void RootScene::exit() {
    System::RaceConfig::DestroyInstance();
    System::KPadDirector::DestroyInstance();
    System::ResourceManager::DestroyInstance();
}

/// @addr{0x80542D4C}
/// @brief Creates the @ref System::ResourceManager, @ref System::KPadDirector, and
/// @ref System::RaceConfig singletons
/// @details Each singleton is created inside a `ScopeLock` for its `GroupID`, so that memory
/// allocations can be tracked per group for debugging purposes.
void RootScene::allocate() {
    {
        ScopeLock<GroupID> lock(GroupID::Resource);
        System::ResourceManager::CreateInstance();
    }

    {
        ScopeLock<GroupID> lock(GroupID::Race);
        System::KPadDirector::CreateInstance();
        System::RaceConfig::CreateInstance();
    }
}

/// @addr{0x805438B4}
/// @brief Initializes the @ref System::RaceConfig singleton
/// @details The initialization happens inside a `ScopeLock` for `GroupID::Race`, so that memory
/// allocations can be tracked per group for debugging purposes.
void RootScene::init() {
    {
        ScopeLock<GroupID> lock(GroupID::Race);
        System::RaceConfig::Instance()->init();
    }
}

#ifdef BUILD_DEBUG
/// @brief Logs the memory used by each group in the scene's heap
/// @details Warns if any memory besides the scene itself was allocated without a group ID.
void RootScene::checkMemory() {
    EGG::ExpHeap *heap = EGG::Heap::DynamicCastToExp(m_heap);
    ASSERT(heap);

    heap->calcGroupSize(&m_groupSizeRecord);
    size_t defaultSize = m_groupSizeRecord.getGroupSize(static_cast<u16>(GroupID::None));

    // The scene is the first, always group ID 0 allocation to happen in the scene's heap
    ASSERT(defaultSize >= sizeof(RootScene));
    defaultSize -= sizeof(RootScene);
    if (defaultSize > 0) {
        WARN("Default memory usage found! %zu bytes", defaultSize);
    }

    for (u16 groupID = 1; groupID < m_groupSizeRecord.size(); ++groupID) {
        size_t size = m_groupSizeRecord.getGroupSize(groupID);
        if (size == 0) {
            continue;
        }

        DEBUG("Group ID %d: Allocated %zu bytes", groupID, size);
    }
}
#endif // BUILD_DEBUG

} // namespace Kinoko::Scene

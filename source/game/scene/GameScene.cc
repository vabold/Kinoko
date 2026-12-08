#include "GameScene.hh"

#include "game/render/KartCamera.hh"

#include "game/system/KPadDirector.hh"
#include "game/system/ResourceManager.hh"

#include <egg/core/SceneManager.hh>

namespace Kinoko::Scene {

/// @addr{0x8051A1E0}
/// @brief Constructor
/// @details Sets the heap's name to `"DefaultGameSceneHeap"` for logging purposes and sets
/// @ref m_nextSceneId to -1. In debug builds, also records the memory currently used in the
/// scene's heap in @ref m_totalMemoryUsed.
GameScene::GameScene() {
    m_heap->setName("DefaultGameSceneHeap");
    m_nextSceneId = -1;

#ifdef BUILD_DEBUG
    m_totalMemoryUsed = 0;
    EGG::ExpHeap *heap = EGG::Heap::DynamicCastToExp(m_heap);
    ASSERT(heap);

    heap->calcGroupSize(&m_groupSizeRecord);
    for (u16 groupID = 0; groupID < m_groupSizeRecord.size(); ++groupID) {
        m_totalMemoryUsed += m_groupSizeRecord.getGroupSize(groupID);
    }
#endif // BUILD_DEBUG
}

/// @addr{0x8051A3C0}
/// @brief Virtual destructor
/// @details Clears the resource list. In debug builds, also warns if the scene's heap uses more
/// memory than it did when the scene was constructed, and prints the tags of the leaked blocks.
GameScene::~GameScene() {
    m_resources.clear();

#ifdef BUILD_DEBUG
    EGG::ExpHeap *heap = EGG::Heap::DynamicCastToExp(m_heap);
    ASSERT(heap);

    heap->calcGroupSize(&m_groupSizeRecord);
    size_t sum = 0;
    for (u16 groupID = 0; groupID < m_groupSizeRecord.size(); ++groupID) {
        sum += m_groupSizeRecord.getGroupSize(groupID);
    }

    if (sum > m_totalMemoryUsed) {
        WARN("MEMORY LEAK DETECTED: %zu bytes", sum - m_totalMemoryUsed);
        getMemoryLeakTags();
    }
#endif // BUILD_DEBUG
}

/// @addr{0x8051B3C8}
/// @brief Every frame, updates the scene
/// @details Updates the controller inputs via @ref System::KPadDirector::calc(), then the scene's
/// singletons via @ref calcEngines(), and finally the camera via @ref CalcCamera().
void GameScene::calc() {
    System::KPadDirector::Instance()->calc();
    calcEngines();
    CalcCamera();
}

/// @addr{0x8051AB58}
/// @brief Called when the scene is entered
/// @details Calls @ref configure() and then @ref initScene().
void GameScene::enter() {
    configure();
    initScene();
}

/// @addr{0x8051B250}
/// @brief Called when the scene is exited
/// @details Calls @ref deinitScene() and then @ref unmountResources().
void GameScene::exit() {
    deinitScene();
    unmountResources();
}

/// @addr{0x8051B7B0}
/// @brief Exits the scene, then either reenters it or switches to the next scene
/// @details If @ref m_nextSceneId is negative, reenters the scene via @ref onReinit() and
/// @ref initScene(). Otherwise, switches to the scene with ID @ref m_nextSceneId.
void GameScene::reinit() {
    exit();
    if (m_nextSceneId < 0) {
        onReinit();
        initScene();
    } else {
        m_sceneMgr->changeSiblingScene(m_nextSceneId);
    }
}

/// @brief Called by @ref reinit() before the scene is reentered
/// @details Does nothing by default.
void GameScene::onReinit() {}

/// @addr{0x805A1A8C}
/// @brief Initializes the camera
/// @details In the base game, this iterates over the cameras for every player. Since Kinoko only
/// has one player, @ref Render::KartCamera is a singleton instead.
void GameScene::InitCamera() {
    Render::KartCamera::Instance()->init();
}

/// @addr{0x805A1AF0}
/// @brief Every frame, updates the camera
/// @details In the base game, this iterates over the cameras for every player. Since Kinoko only
/// has one player, @ref Render::KartCamera is a singleton instead.
void GameScene::CalcCamera() {
    Render::KartCamera::Instance()->calc();
}

/// @addr{0x8051AA58}
/// @brief Adds an archive to the scene's resource list, so that it is unmounted when the scene
/// exits
/// @param archive The loaded archive
/// @param id The ID of the archive (see @ref System::ArchiveId)
void GameScene::appendResource(System::MultiDvdArchive *archive, s32 id) {
    m_resources.push_back(EGG::egg_new<Resource>(archive, id));
}

/// @addr{0x8051A4DC}
/// @brief Creates and initializes the scene's singletons
/// @details Calls @ref createEngines(), resets the player's inputs via
/// @ref System::KPadDirector::reset(), then calls @ref initEngines(). In debug builds, also logs
/// the scene's memory usage.
void GameScene::initScene() {
    createEngines();
    System::KPadDirector::Instance()->reset();
    initEngines();
#ifdef BUILD_DEBUG
    checkMemory();
#endif // BUILD_DEBUG
}

/// @addr{0x8051B0F4}
/// @brief Destroys the scene's singletons when exiting the scene
/// @details Does nothing if switching to another scene. Otherwise, calls @ref destroyEngines()
/// and @ref System::KPadDirector::clear().
void GameScene::deinitScene() {
    if (m_nextSceneId >= 0) {
        return;
    }

    destroyEngines();
    System::KPadDirector::Instance()->clear();
}

/// @addr{0x8051AAE8}
/// @brief Unmounts each archive in the resource list, then empties the list
void GameScene::unmountResources() {
    auto *resourceManager = System::ResourceManager::Instance();
    for (auto iter = m_resources.begin(); iter != m_resources.end();) {
        Resource *resource = *iter;
        resourceManager->unmount(resource->archive);
        iter = m_resources.erase(iter);
        EGG::egg_delete(resource);
    }
}

#ifdef BUILD_DEBUG
/// @brief Logs the memory used by each group in the scene's heap
/// @details Warns if any memory besides the scene itself was allocated without a group ID.
void GameScene::checkMemory() {
    EGG::ExpHeap *heap = EGG::Heap::DynamicCastToExp(m_heap);
    ASSERT(heap);

    heap->calcGroupSize(&m_groupSizeRecord);
    size_t defaultSize = m_groupSizeRecord.getGroupSize(static_cast<u16>(GroupID::None));

    // Because we're working with a class that can be inherited (but not doubly-inherited),
    // it's possible that derived classes can have a different size compared to GameScene
    // We don't need to know the exact derived class, though, as we have the memory block head
    // The scene is the first, always group ID 0 allocation to happen in the scene's heap
    Abstract::Memory::MEMiExpBlockHead *blockHead =
            static_cast<Abstract::Memory::MEMiExpBlockHead *>(
                    Abstract::Memory::SubOffset(this, sizeof(Abstract::Memory::MEMiExpBlockHead)));
    size_t initialAllocSize = blockHead->m_size;
    ASSERT(defaultSize >= initialAllocSize);

    defaultSize -= initialAllocSize;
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

/// @brief Prints the tag of every block still allocated in the scene's heap
void GameScene::getMemoryLeakTags() {
    size_t count = getMemoryLeakTagCount();
    if (count == 0) {
        return;
    }

    owning_span<u32> tags = owning_span<u32>(count);
    for (auto &tag : tags) {
        tag = 0; // empty tag
    }

    EGG::Heap::DynamicCastToExp(m_heap)->dynamicCastHandleToExp()->visitAllocated(ViewTags,
            Abstract::Memory::GetAddrNum(&tags));

    DEBUG("TAGGED MEMORY BLOCKS:");
    printf("[%d", tags[0]);
    for (u32 i = 1; i < tags.size(); ++i) {
        printf(", %d", tags[i]);
    }
    printf("]\n");
}

/// @brief Counts the blocks still allocated in the scene's heap
/// @return The number of allocated blocks
size_t GameScene::getMemoryLeakTagCount() {
    size_t count = 0;
    EGG::Heap::DynamicCastToExp(m_heap)->dynamicCastHandleToExp()->visitAllocated(IncreaseTagCount,
            Abstract::Memory::GetAddrNum(&count));
    return count;
}

/// @brief Heap visitor that stores a block's tag in the first empty slot of a tag list
/// @param block The allocated block
/// @param heap The heap being visited (unused)
/// @param param The address of the tag list
void GameScene::ViewTags(void *block, Abstract::Memory::MEMiHeapHead * /*heap*/, uintptr_t param) {
    Abstract::Memory::MEMiExpBlockHead *blockHead =
            static_cast<Abstract::Memory::MEMiExpBlockHead *>(
                    Abstract::Memory::SubOffset(block, sizeof(Abstract::Memory::MEMiExpBlockHead)));
    owning_span<u32> *span = reinterpret_cast<owning_span<u32> *>(param);
    for (auto &tag : *span) {
        if (tag == 0) {
            tag = blockHead->m_tag;
            break;
        }
    }
}

/// @brief Heap visitor that increments a block counter
/// @param block The allocated block (unused)
/// @param heap The heap being visited (unused)
/// @param param The address of the `size_t` counter
void GameScene::IncreaseTagCount(void * /*block*/, Abstract::Memory::MEMiHeapHead * /*heap*/,
        uintptr_t param) {
    size_t &count = *reinterpret_cast<size_t *>(param);
    ++count;
}
#endif // BUILD_DEBUG

} // namespace Kinoko::Scene

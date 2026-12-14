#include "Context.hh"

#include "host/Pages.hh"

#include <abstract/g3d/AnmObj.hh>

#include <egg/core/Archive.hh>
#include <egg/core/ExpHeap.hh>
#include <egg/core/FrmHeap.hh>
#include <egg/core/SceneManager.hh>

#include <game/field/BoxColManager.hh>
#include <game/field/CollisionDirector.hh>
#include <game/field/CourseColMgr.hh>
#include <game/field/ObjectCollisionBase.hh>
#include <game/field/ObjectDirector.hh>
#include <game/field/ObjectDrivableDirector.hh>
#include <game/field/RailManager.hh>
#include <game/field/jugem/JugemDirector.hh>
#include <game/field/obj/ObjectBasabasa.hh>
#include <game/field/obj/ObjectFlamePoleFoot.hh>

#include <game/item/ItemDirector.hh>

#include <game/kart/KartObjectManager.hh>
#include <game/kart/KartObjectProxy.hh>
#include <game/kart/KartParamFileManager.hh>

#include <game/render/KartCamera.hh>

#include <game/system/CourseMap.hh>
#include <game/system/KPadDirector.hh>
#include <game/system/RaceConfig.hh>
#include <game/system/RaceManager.hh>
#include <game/system/ResourceManager.hh>

#include <host/KHostSystem.hh>

#include <cstring>

namespace Kinoko::Host {

/// @brief Whether saved heaps are made read-only between copies
/// @details Building with `FAST_SAVESTATE` defined turns this off. Saving is faster, but a bad
/// memory write could corrupt a saved heap.
#ifdef FAST_SAVESTATE
static constexpr bool LOCK_CONTEXT_MEMORY = false;
#else
static constexpr bool LOCK_CONTEXT_MEMORY = true;
#endif

/// @brief Constructor
/// @details Saves the current state of the game. Copies the used portion of the root heap (see
/// @ref RootHeapSize()) into a newly allocated block, which is then made read-only (see
/// @ref LOCK_CONTEXT_MEMORY), and copies the static variables into @ref m_statics.
Context::Context() {
    m_contextMemoryHeapSize = RootHeapSize();

    m_contextMemory = Pages::Alloc(MEMORY_SPACE_SIZE);
    memcpy(m_contextMemory, static_cast<void *>(EGG::SceneManager::s_rootHeap),
            m_contextMemoryHeapSize);
    if constexpr (LOCK_CONTEXT_MEMORY) {
        Pages::Lock(m_contextMemory, MEMORY_SPACE_SIZE);
    }

    m_statics.m_rootList = Abstract::Memory::MEMiHeapHead::s_rootList;
    m_statics.m_archiveList = EGG::Archive::s_archiveList;
    m_statics.m_heapList = EGG::Heap::s_heapList;
    m_statics.m_currentHeap = EGG::Heap::s_currentHeap;
    m_statics.m_heapForCreateScene = EGG::SceneManager::s_heapForCreateScene;
    m_statics.m_heapOptionFlg = EGG::SceneManager::s_heapOptionFlg;
    m_statics.m_boxColMgr = Field::BoxColManager::s_instance;
    m_statics.m_colDir = Field::CollisionDirector::s_instance;
    m_statics.m_courseColMgr = Field::CourseColMgr::s_instance;
    m_statics.m_jugemDir = Field::JugemDirector::s_instance;
    m_statics.m_objDir = Field::ObjectDirector::s_instance;
    m_statics.m_objDrivableDir = Field::ObjectDrivableDirector::s_instance;
    m_statics.m_railMgr = Field::RailManager::s_instance;
    m_statics.m_itemDir = Item::ItemDirector::s_instance;
    m_statics.m_kartObjMgr = Kart::KartObjectManager::s_instance;
    m_statics.m_paramFileMgr = Kart::KartParamFileManager::s_instance;
    m_statics.m_courseMap = System::CourseMap::s_instance;
    m_statics.m_padDir = System::KPadDirector::s_instance;
    m_statics.m_raceConfig = System::RaceConfig::s_instance;
    m_statics.m_onInitCallback = System::RaceConfig::s_onInitCallback;
    m_statics.m_onInitCallbackArg = System::RaceConfig::s_onInitCallbackArg;
    m_statics.m_raceMgr = System::RaceManager::s_instance;
    m_statics.m_resMgr = System::ResourceManager::s_instance;
    m_statics.m_kartCamera = Render::KartCamera::s_instance;
    m_statics.m_thunderScaleUpAnmChr = Kart::KartObjectManager::s_thunderScaleUpAnmChr;
    m_statics.m_thunderScaleDownAnmChr = Kart::KartObjectManager::s_thunderScaleDownAnmChr;
    m_statics.m_pressScaleUpAnmChr = Kart::KartObjectManager::s_pressScaleUpAnmChr;
    m_statics.m_frameCtrlBaseUpdateRate = Abstract::g3d::FrameCtrl::s_baseUpdateRate;
    m_statics.m_dotProductCache = Field::ObjectCollisionBase::s_dotProductCache;
    m_statics.m_wanwanMaxPitch = Field::ObjectDirector::s_wanwanMaxPitch;
    m_statics.m_basabasaInitialXRange = Field::ObjectBasabasa::s_initialXRange;
    m_statics.m_basabasaInitialYRange = Field::ObjectBasabasa::s_initialYRange;
    m_statics.m_flamePoleCount = Field::ObjectFlamePoleFoot::s_flamePoleCount;
    memcpy(m_statics.m_proxyList.data(),
            static_cast<const void *>(&Kart::KartObjectProxy::ProxyList()),
            m_statics.m_proxyList.size());
    m_hostSceneCreator = KHostSystem::Instance()->m_sceneCreator;
    m_hostSceneMgr = KHostSystem::Instance()->m_sceneMgr;
}

/// @brief Copy constructor
/// @param c The context to copy
/// @details Allocates a new block, copies the used portion of `c`'s saved heap into it, and makes
/// it read-only (see @ref LOCK_CONTEXT_MEMORY).
Context::Context(const Context &c) {
    ASSERT(c.m_contextMemory);
    m_contextMemory = Pages::Alloc(MEMORY_SPACE_SIZE);

    // For performance, only memcpy the minimum required to recover the allocated region of the heap
    memcpy(m_contextMemory, c.m_contextMemory, c.m_contextMemoryHeapSize);
    if constexpr (LOCK_CONTEXT_MEMORY) {
        Pages::Lock(m_contextMemory, MEMORY_SPACE_SIZE);
    }

    m_contextMemoryHeapSize = c.m_contextMemoryHeapSize;
    m_statics = c.m_statics;

    m_hostSceneCreator = c.m_hostSceneCreator;
    m_hostSceneMgr = c.m_hostSceneMgr;
}

/// @brief Move constructor
/// @param c The context to move from
/// @details Takes ownership of `c`'s saved heap, and leaves `c` empty.
Context::Context(Context &&c) {
    m_contextMemory = c.m_contextMemory;
    c.m_contextMemory = nullptr;
    m_contextMemoryHeapSize = c.m_contextMemoryHeapSize;
    c.m_contextMemoryHeapSize = 0;
    m_statics = c.m_statics;
    c.m_statics = {};
    m_hostSceneCreator = c.m_hostSceneCreator;
    c.m_hostSceneCreator = nullptr;
    m_hostSceneMgr = c.m_hostSceneMgr;
    c.m_hostSceneMgr = nullptr;
}

/// @brief Destructor
/// @details Frees the saved heap. The live root heap is not affected.
Context::~Context() {
    Pages::Free(m_contextMemory, MEMORY_SPACE_SIZE);
}

/// @brief Copy assignment operator
/// @param rhs The context to copy
/// @return A reference to this context
/// @pre Both contexts must have a saved heap
/// @details Copies the used portion of `rhs`'s saved heap into this context's existing block. The
/// block is only writable during the copy (see @ref LOCK_CONTEXT_MEMORY).
Context &Context::operator=(const Context &rhs) {
    if (*this == rhs) {
        return *this;
    }

    // Copy-assigning to a moved-from Context will have an empty memory block
    if (!m_contextMemory) {
        m_contextMemory = Pages::Alloc(MEMORY_SPACE_SIZE);
    } else if constexpr (LOCK_CONTEXT_MEMORY) {
        Pages::Unlock(m_contextMemory, MEMORY_SPACE_SIZE);
    }

    ASSERT(rhs.m_contextMemory);

    // For performance, only memcpy the minimum required to recover the allocated region of the heap
    memcpy(m_contextMemory, rhs.m_contextMemory, rhs.m_contextMemoryHeapSize);
    if constexpr (LOCK_CONTEXT_MEMORY) {
        Pages::Lock(m_contextMemory, MEMORY_SPACE_SIZE);
    }

    m_contextMemoryHeapSize = rhs.m_contextMemoryHeapSize;
    m_statics = rhs.m_statics;

    m_hostSceneCreator = rhs.m_hostSceneCreator;
    m_hostSceneMgr = rhs.m_hostSceneMgr;

    return *this;
}

/// @brief Move assignment operator
/// @param rhs The context to move from
/// @return A reference to this context
/// @details Frees this context's saved heap, then takes ownership of `rhs`'s and leaves `rhs`
/// empty.
Context &Context::operator=(Context &&rhs) {
    if (*this == rhs) {
        return *this;
    }

    Pages::Free(m_contextMemory, MEMORY_SPACE_SIZE);
    m_contextMemory = rhs.m_contextMemory;
    rhs.m_contextMemory = nullptr;
    m_contextMemoryHeapSize = rhs.m_contextMemoryHeapSize;
    rhs.m_contextMemoryHeapSize = 0;
    m_statics = rhs.m_statics;
    rhs.m_statics = {};
    m_hostSceneCreator = rhs.m_hostSceneCreator;
    rhs.m_hostSceneCreator = nullptr;
    m_hostSceneMgr = rhs.m_hostSceneMgr;
    rhs.m_hostSceneMgr = nullptr;

    return *this;
}

/// @brief Equality operator
/// @param rhs The context to compare against
/// @return Whether the contexts are equal
/// @details Compares the saved heap pointers rather than their contents, so two contexts are only
/// equal if they share the same block. @ref Statics::m_onInitCallback is not compared, since
/// `std::function` has no equality operator.
bool Context::operator==(const Context &rhs) const {
    bool ret = m_contextMemory == rhs.m_contextMemory;
    ret = ret && m_contextMemoryHeapSize == rhs.m_contextMemoryHeapSize;
    ret = ret && m_statics.m_rootList == rhs.m_statics.m_rootList;
    ret = ret && m_statics.m_archiveList == rhs.m_statics.m_archiveList;
    ret = ret && m_statics.m_heapList == rhs.m_statics.m_heapList;
    ret = ret && m_statics.m_currentHeap == rhs.m_statics.m_currentHeap;
    ret = ret && m_statics.m_heapForCreateScene == rhs.m_statics.m_heapForCreateScene;
    ret = ret && m_statics.m_heapOptionFlg == rhs.m_statics.m_heapOptionFlg;
    ret = ret && m_statics.m_boxColMgr == rhs.m_statics.m_boxColMgr;
    ret = ret && m_statics.m_colDir == rhs.m_statics.m_colDir;
    ret = ret && m_statics.m_courseColMgr == rhs.m_statics.m_courseColMgr;
    ret = ret && m_statics.m_jugemDir == rhs.m_statics.m_jugemDir;
    ret = ret && m_statics.m_objDir == rhs.m_statics.m_objDir;
    ret = ret && m_statics.m_objDrivableDir == rhs.m_statics.m_objDrivableDir;
    ret = ret && m_statics.m_railMgr == rhs.m_statics.m_railMgr;
    ret = ret && m_statics.m_itemDir == rhs.m_statics.m_itemDir;
    ret = ret && m_statics.m_kartObjMgr == rhs.m_statics.m_kartObjMgr;
    ret = ret && m_statics.m_paramFileMgr == rhs.m_statics.m_paramFileMgr;
    ret = ret && m_statics.m_courseMap == rhs.m_statics.m_courseMap;
    ret = ret && m_statics.m_padDir == rhs.m_statics.m_padDir;
    ret = ret && m_statics.m_raceConfig == rhs.m_statics.m_raceConfig;
    ret = ret && m_statics.m_onInitCallbackArg == rhs.m_statics.m_onInitCallbackArg;
    ret = ret && m_statics.m_raceMgr == rhs.m_statics.m_raceMgr;
    ret = ret && m_statics.m_resMgr == rhs.m_statics.m_resMgr;
    ret = ret && m_statics.m_kartCamera == rhs.m_statics.m_kartCamera;
    ret = ret && m_statics.m_thunderScaleUpAnmChr == rhs.m_statics.m_thunderScaleUpAnmChr;
    ret = ret && m_statics.m_thunderScaleDownAnmChr == rhs.m_statics.m_thunderScaleDownAnmChr;
    ret = ret && m_statics.m_pressScaleUpAnmChr == rhs.m_statics.m_pressScaleUpAnmChr;
    ret = ret && m_statics.m_frameCtrlBaseUpdateRate == rhs.m_statics.m_frameCtrlBaseUpdateRate;
    ret = ret && m_statics.m_dotProductCache == rhs.m_statics.m_dotProductCache;
    ret = ret && m_statics.m_wanwanMaxPitch == rhs.m_statics.m_wanwanMaxPitch;
    ret = ret && m_statics.m_basabasaInitialXRange == rhs.m_statics.m_basabasaInitialXRange;
    ret = ret && m_statics.m_basabasaInitialYRange == rhs.m_statics.m_basabasaInitialYRange;
    ret = ret && m_statics.m_flamePoleCount == rhs.m_statics.m_flamePoleCount;
    ret = ret && m_statics.m_proxyList == rhs.m_statics.m_proxyList;
    ret = ret && m_hostSceneCreator == rhs.m_hostSceneCreator;
    ret = ret && m_hostSceneMgr == rhs.m_hostSceneMgr;

    return ret;
}

/// @brief Loads a context, like loading a savestate
/// @param rhs The context to load
/// @details Copies the saved heap back into the root heap and restores the static variables.
/// @warning This overwrites the current state of the game. To keep it, save it in another context
/// first.
void Context::SetActiveContext(const Context &rhs) {
    ASSERT(EGG::SceneManager::s_rootHeap && rhs.m_contextMemory);

    // For performance, only memcpy the minimum required to recover the allocated region of the heap
    memcpy(static_cast<void *>(EGG::SceneManager::s_rootHeap), rhs.m_contextMemory,
            rhs.m_contextMemoryHeapSize);

    Abstract::Memory::MEMiHeapHead::s_rootList = rhs.m_statics.m_rootList;
    EGG::Archive::s_archiveList = rhs.m_statics.m_archiveList;
    EGG::Heap::s_heapList = rhs.m_statics.m_heapList;
    EGG::Heap::s_currentHeap = rhs.m_statics.m_currentHeap;
    EGG::SceneManager::s_heapForCreateScene = rhs.m_statics.m_heapForCreateScene;
    EGG::SceneManager::s_heapOptionFlg = rhs.m_statics.m_heapOptionFlg;
    Field::BoxColManager::s_instance = rhs.m_statics.m_boxColMgr;
    Field::CollisionDirector::s_instance = rhs.m_statics.m_colDir;
    Field::CourseColMgr::s_instance = rhs.m_statics.m_courseColMgr;
    Field::JugemDirector::s_instance = rhs.m_statics.m_jugemDir;
    Field::ObjectDirector::s_instance = rhs.m_statics.m_objDir;
    Field::ObjectDrivableDirector::s_instance = rhs.m_statics.m_objDrivableDir;
    Field::RailManager::s_instance = rhs.m_statics.m_railMgr;
    Item::ItemDirector::s_instance = rhs.m_statics.m_itemDir;
    Kart::KartObjectManager::s_instance = rhs.m_statics.m_kartObjMgr;
    Kart::KartParamFileManager::s_instance = rhs.m_statics.m_paramFileMgr;
    System::CourseMap::s_instance = rhs.m_statics.m_courseMap;
    System::KPadDirector::s_instance = rhs.m_statics.m_padDir;
    System::RaceConfig::s_instance = rhs.m_statics.m_raceConfig;
    System::RaceConfig::s_onInitCallback = rhs.m_statics.m_onInitCallback;
    System::RaceConfig::s_onInitCallbackArg = rhs.m_statics.m_onInitCallbackArg;
    System::RaceManager::s_instance = rhs.m_statics.m_raceMgr;
    System::ResourceManager::s_instance = rhs.m_statics.m_resMgr;
    Render::KartCamera::s_instance = rhs.m_statics.m_kartCamera;
    Kart::KartObjectManager::s_thunderScaleUpAnmChr = rhs.m_statics.m_thunderScaleUpAnmChr;
    Kart::KartObjectManager::s_thunderScaleDownAnmChr = rhs.m_statics.m_thunderScaleDownAnmChr;
    Kart::KartObjectManager::s_pressScaleUpAnmChr = rhs.m_statics.m_pressScaleUpAnmChr;
    Abstract::g3d::FrameCtrl::s_baseUpdateRate = rhs.m_statics.m_frameCtrlBaseUpdateRate;
    Field::ObjectCollisionBase::s_dotProductCache = rhs.m_statics.m_dotProductCache;
    Field::ObjectDirector::s_wanwanMaxPitch = rhs.m_statics.m_wanwanMaxPitch;
    Field::ObjectBasabasa::s_initialXRange = rhs.m_statics.m_basabasaInitialXRange;
    Field::ObjectBasabasa::s_initialYRange = rhs.m_statics.m_basabasaInitialYRange;
    Field::ObjectFlamePoleFoot::s_flamePoleCount = rhs.m_statics.m_flamePoleCount;
    memcpy(static_cast<void *>(&Kart::KartObjectProxy::ProxyList()),
            rhs.m_statics.m_proxyList.data(), rhs.m_statics.m_proxyList.size());
    KHostSystem::Instance()->m_sceneCreator = rhs.m_hostSceneCreator;
    KHostSystem::Instance()->m_sceneMgr = rhs.m_hostSceneMgr;
}

/// @brief Finds how much of the root heap must be copied to save the game's state
/// @return The number of bytes from the start of the root heap to the end of its used memory
/// @details Finds the innermost heap that contains the root heap's last byte, and gets where that
/// heap's used memory ends. Everything after that point is free, so it doesn't need to be copied.
size_t Context::RootHeapSize() {
    auto *rootHeap = EGG::SceneManager::s_rootHeap;
    ASSERT(rootHeap);

    // Heaps are nested, but the last byte before the heap end will always belong to a leaf heap
    auto *lastHeap = EGG::Heap::FindContainHeap(static_cast<char *>(rootHeap->getEndAddress()) - 1);
    ASSERT(lastHeap);

    void *usedEnd = nullptr;

    auto *expHeap = EGG::Heap::DynamicCastToExp(lastHeap);
    auto *frmHeap = EGG::Heap::DynamicCastToFrm(lastHeap);
    ASSERT(expHeap || frmHeap);
    if (expHeap) {
        auto *expHeapHead = expHeap->dynamicCastHandleToExp();
        ASSERT(expHeapHead);
        usedEnd = expHeapHead->calcUsedEnd();
    } else {
        auto *frmHeapHead = frmHeap->dynamicCastHandleToFrm();
        ASSERT(frmHeapHead);
        usedEnd = frmHeapHead->calcUsedEnd();
    }

    intptr_t heapSize = reinterpret_cast<intptr_t>(usedEnd) - reinterpret_cast<intptr_t>(rootHeap);
    ASSERT(heapSize > 0 && static_cast<size_t>(heapSize) <= MEMORY_SPACE_SIZE);

    return static_cast<size_t>(heapSize);
}

} // namespace Kinoko::Host

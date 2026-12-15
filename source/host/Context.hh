#pragma once

#include <Common.hh>

#include <abstract/memory/List.hh>

#include <functional>

namespace Kinoko {

namespace Abstract::g3d {
class ResAnmChr;
} // namespace Abstract::g3d

namespace EGG {
class Heap;
class SceneManager;
} // namespace EGG

namespace Field {
class BoxColManager;
class CollisionDirector;
class CourseColMgr;
class ObjectDirector;
class ObjectDrivableDirector;
class JugemDirector;
class RailManager;
} // namespace Field

namespace Item {
class ItemDirector;
} // namespace Item

namespace Kart {
class KartObjectManager;
class KartObjectProxy;
class KartParamFileManager;
} // namespace Kart

namespace Render {
class KartCamera;
} // namespace Render

namespace System {
class CourseMap;
class KPadDirector;
class RaceConfig;
class RaceManager;
class ResourceManager;
} // namespace System

namespace Host {

class SceneCreatorDynamic;

/// @brief Stores the complete state of the game, including heap memory and static variables
/// @details Contexts can be thought of like savestates, where we can save and load a given
/// checkpoint. Contexts work by performing a `memcpy` of the entire game heap, which is reliable
/// since all game-specific allocations are made through the @ref EGG::Heap implementation. For
/// variables with static storage duration, they may exist out of the heap. Thus, we need to
/// manually copy those via @ref Statics.
class Context {
public:
    Context();
    Context(const Context &c);
    Context(Context &&c);
    ~Context();

    Context &operator=(const Context &rhs);
    Context &operator=(Context &&rhs);

    [[nodiscard]] bool operator==(const Context &rhs) const;

    static void SetActiveContext(const Context &rhs);

private:
    /// @brief The static variables that are part of the game's state
    /// @details Each member is a copy of the static variable it is named after.
    struct Statics {
        Abstract::Memory::MEMList m_rootList; ///< @ref Abstract::Memory::MEMiHeapHead::s_rootList
        Abstract::Memory::MEMList m_archiveList; ///< @ref EGG::Archive::s_archiveList
        Abstract::Memory::MEMList m_heapList;    ///< @ref EGG::Heap::s_heapList
        EGG::Heap *m_currentHeap;                ///< @ref EGG::Heap::s_currentHeap
        EGG::Heap *m_heapForCreateScene;         ///< @ref EGG::SceneManager::s_heapForCreateScene
        u16 m_heapOptionFlg;                     ///< @ref EGG::SceneManager::s_heapOptionFlg
        Field::BoxColManager *m_boxColMgr;       ///< @ref Field::BoxColManager::s_instance
        Field::CollisionDirector *m_colDir;      ///< @ref Field::CollisionDirector::s_instance
        Field::CourseColMgr *m_courseColMgr;     ///< @ref Field::CourseColMgr::s_instance
        Field::JugemDirector *m_jugemDir;        ///< @ref Field::JugemDirector::s_instance
        Field::ObjectDirector *m_objDir;         ///< @ref Field::ObjectDirector::s_instance

        /// @brief @ref Field::ObjectDrivableDirector::s_instance
        Field::ObjectDrivableDirector *m_objDrivableDir;

        Field::RailManager *m_railMgr;              ///< @ref Field::RailManager::s_instance
        Item::ItemDirector *m_itemDir;              ///< @ref Item::ItemDirector::s_instance
        Kart::KartObjectManager *m_kartObjMgr;      ///< @ref Kart::KartObjectManager::s_instance
        Kart::KartParamFileManager *m_paramFileMgr; ///< @ref Kart::KartParamFileManager::s_instance
        System::CourseMap *m_courseMap;             ///< @ref System::CourseMap::s_instance
        System::KPadDirector *m_padDir;             ///< @ref System::KPadDirector::s_instance
        System::RaceConfig *m_raceConfig;           ///< @ref System::RaceConfig::s_instance

        /// @brief @ref System::RaceConfig::s_onInitCallback
        std::function<void(System::RaceConfig *, void *)> m_onInitCallback;

        void *m_onInitCallbackArg;         ///< @ref System::RaceConfig::s_onInitCallbackArg
        System::RaceManager *m_raceMgr;    ///< @ref System::RaceManager::s_instance
        System::ResourceManager *m_resMgr; ///< @ref System::ResourceManager::s_instance
        Render::KartCamera *m_kartCamera;  ///< @ref Render::KartCamera::s_instance

        /// @brief @ref Kart::KartObjectManager::s_thunderScaleUpAnmChr
        Abstract::g3d::ResAnmChr *m_thunderScaleUpAnmChr;

        /// @brief @ref Kart::KartObjectManager::s_thunderScaleDownAnmChr
        Abstract::g3d::ResAnmChr *m_thunderScaleDownAnmChr;

        /// @brief @ref Kart::KartObjectManager::s_pressScaleUpAnmChr
        Abstract::g3d::ResAnmChr *m_pressScaleUpAnmChr;

        f32 m_frameCtrlBaseUpdateRate; ///< @ref Abstract::g3d::FrameCtrl::s_baseUpdateRate

        /// @brief @ref Field::ObjectCollisionBase::s_dotProductCache
        std::array<std::array<f32, 4>, 4> m_dotProductCache;

        f32 m_wanwanMaxPitch;        ///< @ref Field::ObjectDirector::s_wanwanMaxPitch
        f32 m_basabasaInitialXRange; ///< @ref Field::ObjectBasabasa::s_initialXRange
        f32 m_basabasaInitialYRange; ///< @ref Field::ObjectBasabasa::s_initialYRange
        u32 m_flamePoleCount;        ///< @ref Field::ObjectFlamePoleFoot::s_flamePoleCount

        /// @brief @ref Kart::KartObjectProxy::s_proxyList
        /// @details Stored as raw bytes, since copying a `std::list` would allocate new nodes. This
        /// relies on libstdc++ storing the list's sentinel node inside the list object, so the
        /// copied pointers stay valid within the process.
        std::array<u8, sizeof(alloc_list<Kart::KartObjectProxy *>)> m_proxyList;
    };

    [[nodiscard]] static size_t RootHeapSize();

    void *m_contextMemory;          ///< The saved copy of the root heap's memory
    size_t m_contextMemoryHeapSize; ///< The number of bytes of the root heap that were saved
    Statics m_statics;              ///< The saved copy of the static variables

    Host::SceneCreatorDynamic *m_hostSceneCreator; ///< Scene creator from @ref KHostSystem
    EGG::SceneManager *m_hostSceneMgr;             ///< Scene manager from @ref KHostSystem
};

} // namespace Host

} // namespace Kinoko

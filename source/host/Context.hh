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

/// @brief Stores the complete state of the game, including heap memory and static variables
/// @details Contexts can be thought of like savestates, where we can save and load a given
/// checkpoint. Contexts work by performing a `memcpy` of the entire game heap, which is reliable
/// since we override `operator new` with an @ref EGG::Heap implementation. For variables with
/// static storage duration, they may exist out of the heap. Thus, we need to manually copy those
/// via @ref Statics.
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
        Abstract::Memory::MEMList m_rootList;    ///< `Abstract::Memory::MEMiHeapHead::s_rootList`
        Abstract::Memory::MEMList m_archiveList; ///< `EGG::Archive::s_archiveList`
        Abstract::Memory::MEMList m_heapList;    ///< `EGG::Heap::s_heapList`
        EGG::Heap *m_currentHeap;                ///< `EGG::Heap::s_currentHeap`
        EGG::Heap *m_allocatableHeap;            ///< `EGG::Heap::s_allocatableHeap`
        EGG::Heap *m_heapForCreateScene;         ///< `EGG::SceneManager::s_heapForCreateScene`
        u16 m_heapOptionFlg;                     ///< `EGG::SceneManager::s_heapOptionFlg`
        Field::BoxColManager *m_boxColMgr;       ///< `Field::BoxColManager::s_instance`
        Field::CollisionDirector *m_colDir;      ///< `Field::CollisionDirector::s_instance`
        Field::CourseColMgr *m_courseColMgr;     ///< `Field::CourseColMgr::s_instance`
        Field::JugemDirector *m_jugemDir;        ///< `Field::JugemDirector::s_instance`
        Field::ObjectDirector *m_objDir;         ///< `Field::ObjectDirector::s_instance`

        /// @brief `Field::ObjectDrivableDirector::s_instance`
        Field::ObjectDrivableDirector *m_objDrivableDir;

        Field::RailManager *m_railMgr;              ///< `Field::RailManager::s_instance`
        Item::ItemDirector *m_itemDir;              ///< `Item::ItemDirector::s_instance`
        Kart::KartObjectManager *m_kartObjMgr;      ///< `Kart::KartObjectManager::s_instance`
        Kart::KartParamFileManager *m_paramFileMgr; ///< `Kart::KartParamFileManager::s_instance`
        System::CourseMap *m_courseMap;             ///< `System::CourseMap::s_instance`
        System::KPadDirector *m_padDir;             ///< `System::KPadDirector::s_instance`
        System::RaceConfig *m_raceConfig;           ///< `System::RaceConfig::s_instance`

        /// @brief `System::RaceConfig::s_onInitCallback`
        std::function<void(System::RaceConfig *, void *)> m_onInitCallback;

        void *m_onInitCallbackArg;         ///< `System::RaceConfig::s_onInitCallbackArg`
        System::RaceManager *m_raceMgr;    ///< `System::RaceManager::s_instance`
        System::ResourceManager *m_resMgr; ///< `System::ResourceManager::s_instance`
        Render::KartCamera *m_kartCamera;  ///< `Render::KartCamera::s_instance`

        /// @brief `Kart::KartObjectManager::s_thunderScaleUpAnmChr`
        Abstract::g3d::ResAnmChr *m_thunderScaleUpAnmChr;

        /// @brief `Kart::KartObjectManager::s_thunderScaleDownAnmChr`
        Abstract::g3d::ResAnmChr *m_thunderScaleDownAnmChr;

        /// @brief `Kart::KartObjectManager::s_pressScaleUpAnmChr`
        Abstract::g3d::ResAnmChr *m_pressScaleUpAnmChr;

        f32 m_frameCtrlBaseUpdateRate; ///< `Abstract::g3d::FrameCtrl::s_baseUpdateRate`

        /// @brief `Field::ObjectCollisionBase::s_dotProductCache`
        std::array<std::array<f32, 4>, 4> m_dotProductCache;

        f32 m_wanwanMaxPitch;        ///< `Field::ObjectDirector::s_wanwanMaxPitch`
        f32 m_basabasaInitialXRange; ///< `Field::ObjectBasabasa::s_initialXRange`
        f32 m_basabasaInitialYRange; ///< `Field::ObjectBasabasa::s_initialYRange`
        u32 m_flamePoleCount;        ///< `Field::ObjectFlamePoleFoot::s_flamePoleCount`
    };

    [[nodiscard]] static size_t RootHeapSize();

    void *m_contextMemory;          ///< The saved copy of the root heap's memory
    size_t m_contextMemoryHeapSize; ///< The number of bytes of the root heap that were saved
    Statics m_statics;              ///< The saved copy of the static variables
};

} // namespace Host

} // namespace Kinoko

#include "RaceScene.hh"

#include "game/field/BoxColManager.hh"
#include "game/field/CollisionDirector.hh"
#include "game/field/ObjectDirector.hh"
#include "game/field/RailManager.hh"
#include "game/field/jugem/JugemDirector.hh"
#include "game/item/ItemDirector.hh"
#include "game/kart/KartObjectManager.hh"
#include "game/render/KartCamera.hh"
#include "game/system/CourseMap.hh"
#include "game/system/KPadDirector.hh"
#include "game/system/RaceConfig.hh"
#include "game/system/RaceManager.hh"
#include "game/system/ResourceManager.hh"

#include <ScopeLock.hh>

namespace Kinoko::Scene {

/// @addr{0x80553B88}
/// @brief Constructor
/// @details Sets the heap's name to `"RaceSceneHeap"` for logging purposes.
RaceScene::RaceScene() {
    m_heap->setName("RaceSceneHeap");
}

/// @addr{0x80553BD4}
/// @brief Default virtual destructor
RaceScene::~RaceScene() = default;

/// @addr{0x80554208}
/// @brief Creates the singletons needed for the race
/// @details Each singleton is created inside a `ScopeLock` for its `GroupID`, so that memory
/// allocations can be tracked per group for debugging purposes.
void RaceScene::createEngines() {
    {
        ScopeLock<GroupID> lock(GroupID::Gfx);
        Render::KartCamera::CreateInstance();
    }

    {
        ScopeLock<GroupID> lock(GroupID::Course);
        System::CourseMap::CreateInstance()->init();
    }

    {
        ScopeLock<GroupID> lock(GroupID::Race);
        System::RaceManager::CreateInstance();
    }

    {
        ScopeLock<GroupID> lock(GroupID::Object);
        Field::BoxColManager::CreateInstance();
        Field::JugemDirector::CreateInstance();
    }

    {
        ScopeLock<GroupID> lock(GroupID::Kart);
        Kart::KartObjectManager::CreateInstance();
    }

    {
        ScopeLock<GroupID> lock(GroupID::Course);
        Field::CollisionDirector::CreateInstance();
    }

    {
        ScopeLock<GroupID> lock(GroupID::Item);
        Item::ItemDirector::CreateInstance();
    }

    {
        ScopeLock<GroupID> lock(GroupID::Object);
        Field::RailManager::CreateInstance();
        Field::ObjectDirector::CreateInstance();
    }
}

/// @addr{0x8055472C}
/// @brief Initializes the singletons needed for the race
/// @details Each singleton is initialized inside a `ScopeLock` for its `GroupID`, so that memory
/// allocations can be tracked per group for debugging purposes. Finally, disables further
/// allocations from the scene's heap.
void RaceScene::initEngines() {
    {
        ScopeLock<GroupID> lock(GroupID::Kart);
        Kart::KartObjectManager::Instance()->init();
    }

    {
        ScopeLock<GroupID> lock(GroupID::Gfx);
        InitCamera();
    }

    {
        ScopeLock<GroupID> lock(GroupID::Race);
        System::RaceManager::Instance()->init();
    }

    {
        ScopeLock<GroupID> lock(GroupID::Item);
        Item::ItemDirector::Instance()->init();
    }

    {
        ScopeLock<GroupID> lock(GroupID::Object);
        Field::ObjectDirector::Instance()->init();
        Field::JugemDirector::Instance()->init();
    }

    m_heap->disableAllocation();
}

/// @addr{0x80554E6C}
/// @brief Every frame, updates the singletons needed for the race
/// @details Finally, advances the random number generator.
/// @note In Kinoko, it is not possible to pause the race scene, so Kinoko's implementation for
/// this function is really the base game's `calcEnginesUnpaused` located at `0x80554AD4`.
void RaceScene::calcEngines() {
    auto *raceMgr = System::RaceManager::Instance();
    raceMgr->calc();
    Field::BoxColManager::Instance()->calc();
    Field::ObjectDirector::Instance()->calc();
    Kart::KartObjectManager::Instance()->calc();
    Field::JugemDirector::Instance()->calc();
    Item::ItemDirector::Instance()->calc();
    raceMgr->random().next();
}

/// @addr{0x805549B0}
/// @brief Destroys the singletons needed for the race
/// @details First stops the ghost inputs via @ref System::KPadDirector::endGhostProxies().
void RaceScene::destroyEngines() {
    System::KPadDirector::Instance()->endGhostProxies();
    Render::KartCamera::DestroyInstance();
    Kart::KartObjectManager::DestroyInstance();
    Field::JugemDirector::DestroyInstance();
    Field::ObjectDirector::DestroyInstance();
    Field::RailManager::DestroyInstance();
    Field::CollisionDirector::DestroyInstance();
    Item::ItemDirector::DestroyInstance();
    Field::BoxColManager::DestroyInstance();
    System::RaceManager::DestroyInstance();
    System::CourseMap::DestroyInstance();
}

/// @addr{0x80553C50}
/// @brief Sets up the race and loads its archives
/// @details Initializes the race via @ref System::RaceConfig::initRace(). Then loads `Common.szs`
/// and the course archive, adding both to the scene's resource list.
void RaceScene::configure() {
    auto *raceCfg = System::RaceConfig::Instance();
    auto *resMgr = System::ResourceManager::Instance();

    raceCfg->initRace();

    // Normally, the resources are loaded into a specific archive heap
    // For now, tag them with the resource group ID
    {
        ScopeLock<GroupID> lock(GroupID::Resource);
        auto *commonArc = resMgr->load(0, nullptr);
        appendResource(commonArc, 0);

        auto *courseArc = resMgr->load(raceCfg->raceScenario().course);
        appendResource(courseArc, 1);
    }
}

/// @addr{0x80554A94}
/// @brief Prepares for the next race when the race scene is reentered
/// @details Simply calls @ref configure().
void RaceScene::onReinit() {
    configure();
}

} // namespace Kinoko::Scene

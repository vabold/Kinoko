#pragma once

#include <egg/core/Scene.hh>

#ifdef BUILD_DEBUG
#include <egg/core/ExpHeap.hh>
#endif // BUILD_DEBUG

namespace Kinoko::Scene {

/// @brief The parent scene for all other scenes
class RootScene final : public EGG::Scene {
public:
    RootScene();
    ~RootScene() override;

    void enter() override;
    void exit() override;

private:
    void allocate();
    void init();

#ifdef BUILD_DEBUG
    void checkMemory();

    /// @brief The memory used by each `GroupID` in the scene's heap
    EGG::ExpHeap::GroupSizeRecord m_groupSizeRecord;
#endif // BUILD_DEBUG
};

} // namespace Kinoko::Scene

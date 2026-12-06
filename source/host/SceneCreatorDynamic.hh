#pragma once

#include <Common.hh>

#include "host/SceneId.hh"

#include <egg/core/SceneCreator.hh>

/// @brief Represents the host application
namespace Kinoko::Host {

/// @brief Creates and destroys scenes by their @ref SceneId
class SceneCreatorDynamic final : public EGG::SceneCreator {
public:
    [[nodiscard]] EGG::Scene *create(int sceneId) const override;
    void destroy(int sceneId) const override;

private:
    [[nodiscard]] static EGG::Scene *Create(SceneId sceneId);
    static void Destroy(SceneId sceneId);
};

} // namespace Kinoko::Host

#pragma once

#include "game/field/obj/ObjectCollidable.hh"

#include "game/system/map/MapdataGeoObj.hh"

namespace Kinoko::Field {

/// @brief Abstract class that represents an object thrown by an @ref ObjectProjectileLauncher.
class ObjectProjectile : public ObjectCollidable {
public:
    /// @brief Constructor
    /// @param params The parameters used to initialize the object
    /// @details Initializes @ref m_idx based on param setting 1.
    ObjectProjectile(const System::MapdataGeoObj &params)
        : ObjectCollidable(params), m_idx(params.setting(0)) {}

    /// @brief Default virtual destructor
    ~ObjectProjectile() override = default;

    /// @brief Callback function called by the managing @ref ObjectSniper
    /// @param pos The position the projectile is launched from
    virtual void initProjectile(const EGG::Vector3f &pos) = 0;

    /// @brief Callback function used by the @ref ObjectSniper that wants to throw this projectile
    virtual void onLaunch() = 0;

    /// @beginGetters

    /// @brief Gets the index of the launcher's rail point this projectile is launched from
    /// @return The rail point index
    [[nodiscard]] s16 idx() const {
        return m_idx;
    }

    /// @endGetters

protected:
    const s16 m_idx; ///< The index of the launcher's rail point this projectile is launched from
};

} // namespace Kinoko::Field

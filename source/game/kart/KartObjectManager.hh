#pragma once

#include <Types.hh>

namespace Kinoko {

namespace Abstract::g3d {

class ResAnmChr;

} // namespace Abstract::g3d

namespace Host {

class Context;

} // namespace Host

namespace Kart {

class KartObject;

/// @brief Manages the lifecycle and per-frame calculation of @ref KartObject objects
class KartObjectManager : EGG::Disposer {
    friend class Host::Context;

public:
    void init();
    void calc();

    /// @beginGetters

    /// @addr{0x80590100}
    /// @brief Gets the @ref KartObject for the given player index
    /// @param i The player index
    /// @return A pointer to the @ref KartObject for the given player index
    [[nodiscard]] KartObject *object(size_t i) const {
        return m_objects[i];
    }

    /// @brief Gets the shock unshrink animation's data
    /// @return Pointer to the shock unshrink animation's data, @ref s_thunderScaleUpAnmChr
    [[nodiscard]] static const Abstract::g3d::ResAnmChr *ThunderScaleUpAnmChr() {
        return s_thunderScaleUpAnmChr;
    }

    /// @brief Gets the shock shrink animation's data
    /// @return Pointer to the shock shrink animation's data, @ref s_thunderScaleDownAnmChr
    [[nodiscard]] static const Abstract::g3d::ResAnmChr *ThunderScaleDownAnmChr() {
        return s_thunderScaleDownAnmChr;
    }

    /// @brief Gets the stomper uncrush animation's data
    /// @return Pointer to the stomper uncrush animation's data, @ref s_pressScaleUpAnmChr
    [[nodiscard]] static const Abstract::g3d::ResAnmChr *PressScaleUpAnmChr() {
        return s_pressScaleUpAnmChr;
    }

    /// @endGetters

    /// @beginSingletonFuncs

    static KartObjectManager *CreateInstance();
    static void DestroyInstance();

    /// @brief Gets the singleton instance of the @ref KartObjectManager
    /// @return A pointer to the singleton instance of the @ref KartObjectManager
    [[nodiscard]] static KartObjectManager *Instance() {
        return s_instance;
    }

    /// @endSingletonFuncs

private:
    EGG_NEW_DELETE_FRIEND

    KartObjectManager();
    ~KartObjectManager() override;

    void loadScaleAnimations();

    fixed_vector<KartObject *> m_objects; ///< Array of pointers to each player's @ref KartObject

    /// @addr{0x809C18A0}
    /// @brief The scale animation when the shrunken kart returns to full size
    static Abstract::g3d::ResAnmChr *s_thunderScaleUpAnmChr;

    /// @addr{0x809C18A4}
    /// @brief The scale animation when the kart shrinks
    static Abstract::g3d::ResAnmChr *s_thunderScaleDownAnmChr;

    /// @addr{0x809C18B0}
    /// @brief The scale animation when the crushed kart returns to full size
    static Abstract::g3d::ResAnmChr *s_pressScaleUpAnmChr;

    /// @addr{0x809C18F8}
    /// @brief Pointer to the @ref KartObjectManager singleton
    static KartObjectManager *s_instance;
};

} // namespace Kart

} // namespace Kinoko

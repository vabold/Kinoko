#pragma once

#include "game/kart/KartObjectProxy.hh"

namespace Kinoko::Kart {

/// @brief The highest level abstraction for a kart
class KartObject : public KartObjectProxy {
public:
    void init();
    void initCollision();
    void initPhysics();
    void createModel();
    void calcSub();
    void calc();

    /// @beginGetters

    /// @brief Gets a pointer to the collection of associated kart subsystems
    /// @return Const pointer to the collection of associated kart subsystems, @ref m_pointers
    [[nodiscard]] const KartAccessor *accessor() const {
        return &m_pointers;
    }

    /// @endGetters

    [[nodiscard]] static KartObject *Create(Character character, Vehicle vehicle, u8 playerIdx);

protected:
    EGG_NEW_DELETE_FRIEND

    KartObject(KartParam *param);
    ~KartObject() override;

    KartAccessor m_pointers; ///< The collection of pointers to the various subsystems of the kart

private:
    [[nodiscard]] virtual KartBody *createBody(KartPhysics *physics);
    virtual void createTires();

    void prepareTiresAndSuspensions();
    void createSub();
};

/// @brief The highest level abstraction for a bike
class KartObjectBike final : public KartObject {
private:
    EGG_NEW_DELETE_FRIEND

    KartObjectBike(KartParam *param);
    ~KartObjectBike() override;

    [[nodiscard]] KartBody *createBody(KartPhysics *physics) override;
    void createTires() override;
};

} // namespace Kinoko::Kart

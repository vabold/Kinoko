#pragma once

#include "host/Context.hh"
#include "host/KSystem.hh"

#include <egg/core/SceneManager.hh>

#include <game/system/KPadController.hh>
#include <game/system/RaceConfig.hh>

namespace Kinoko {

namespace Host {

class SceneCreatorDynamic;

} // namespace Host

/// @brief Kinoko system designed for an external host to interface with
/// @details A host can interface with Kinoko via the public virtual functions, @ref configure(),
/// and the `setInputs*` functions.
class KHostSystem : public KSystem {
    friend class Host::Context;

public:
    /// @brief The configuration to apply for an instance of a race
    struct Config {
        Course course = Course::GCN_Mario_Circuit;  ///< The course to select
        Character character = Character::Mario;     ///< The character to select
        Vehicle vehicle = Vehicle::Standard_Kart_M; ///< The vehicle to select
        bool driftIsAuto = false;                   ///< The transmission mode to select
    };

    void init() override;
    void calc() override;
    bool run() override;
    [[nodiscard]] bool parseOptions(int argc, char **argv) override;

    [[nodiscard]] bool configure(const Config &config);
    bool reset();

    bool setInputs(u16 buttons, f32 stickX, f32 stickY, System::Trick trick);
    bool setInputsRawStick(u16 buttons, u8 stickXRaw, u8 stickYRaw, System::Trick trick);
    bool setInputsRawStickZeroCenter(u16 buttons, s8 stickXRaw, s8 stickYRaw, System::Trick trick);

    [[nodiscard]] bool hasCountdownStarted() const;
    [[nodiscard]] bool hasRaceStarted() const;
    [[nodiscard]] bool hasRaceFinished() const;

    [[nodiscard]] Host::Context saveState() const;
    void loadState(const Host::Context &state);

    /// @brief Checks whether @ref init() has been called
    /// @return `true` if @ref init() has been called already, `false` otherwise
    [[nodiscard]] bool isInitialized() const {
        return m_sceneMgr != nullptr;
    }

    /// @brief Gets the race settings
    /// @return A const ref to the race settings, @ref m_config
    /// @details If @ref configure() was called after the current race was created, these are the
    /// settings that the next @ref reset() will use, not the ones the current race uses.
    [[nodiscard]] const Config &config() const {
        return m_config;
    }

    /// @beginSingletonFuncs

    static KHostSystem *CreateInstance();
    static void DestroyInstance();

    /// @brief Returns the singleton instance of the @ref KHostSystem
    /// @return A pointer to the singleton instance of the @ref KHostSystem
    [[nodiscard]] static KHostSystem *Instance() {
        return static_cast<KHostSystem *>(s_instance);
    }

    /// @endSingletonFuncs

private:
    KHostSystem();
    ~KHostSystem() override;

    /// @brief Deleted copy constructor
    KHostSystem(const KHostSystem &) = delete;

    /// @brief Deleted move constructor
    KHostSystem(KHostSystem &&) = delete;

    [[nodiscard]] System::KPadHostController *hostController() const;

    [[nodiscard]] static bool IsValidConfig(const Config &config);
    static void OnInit(System::RaceConfig *config, void *arg);

    Host::SceneCreatorDynamic *m_sceneCreator; ///< Creates the scenes for @ref m_sceneMgr
    EGG::SceneManager *m_sceneMgr; ///< The scene manager that runs the root and race scenes
    Config m_config;               ///< The configuration to use for the race
};

} // namespace Kinoko

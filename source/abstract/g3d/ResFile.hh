#pragma once

#include "abstract/g3d/ResAnmChr.hh"
#include "abstract/g3d/ResDic.hh"

// Credit: kiwi515/ogws

namespace Kinoko::Abstract::g3d {

/// @brief A handle to a binary resource file (`.brres`), which contains models, textures and
/// animations
/// @details All resource files start with a header of length 0x10. The header is followed by a root
/// section (represented as @ref TopLevelDictData) which uses a @ref ResDic to point to the file's
/// folders.
class ResFile {
public:
    /// @brief The "root" section of the file
    struct TopLevelDictData {
        ResBlockHeaderData header; ///< The root section's header
        ResDic::Data topLevel;     ///< The dictionary of the file's folders, such as `AnmChr(NW4R)`
    };

    /// @brief The start of the file: its header followed by the root section
    struct Data {
        ResFileHeaderData header; ///< The file's header
        TopLevelDictData dict;    ///< The root section
    };

    /// @brief Constructor
    /// @param data The start of the resource file in memory
    ResFile(const void *data) : m_data(reinterpret_cast<const Data *>(data)) {}

    /// @brief Destructor
    ~ResFile() = default;

    /// @addr{0x8004C780}
    /// @brief Retrieves a `CHR0` animation from the file
    /// @param pName The name of the animation
    /// @return A handle to the animation
    /// @details Looks up the `AnmChr(NW4R)` folder in the root section, then looks up `pName` in
    /// that folder.
    /// @warning Panics if the file has no `AnmChr(NW4R)` folder or the folder has no animation
    /// named `pName`.
    [[nodiscard]] ResAnmChr resAnmChr(const char *pName) const {
        ResDic dic = ResDic(&m_data->dict.topLevel);
        void *dicData = dic["AnmChr(NW4R)"];

        if (!dicData) {
            PANIC("Could not find the AnmChr(NW4R) folder in the .brres file!");
        }

        void *anmChrData = ResDic(dicData)[pName];

        if (!anmChrData) {
            PANIC("Could not find the %s animation in the AnmChr(NW4R) folder in the .brres file!",
                    pName);
        }

        return ResAnmChr(anmChrData);
    }

private:
    const Data *const m_data; ///< The start of the resource file in memory
};

} // namespace Kinoko::Abstract::g3d

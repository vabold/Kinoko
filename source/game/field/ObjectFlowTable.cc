#include "ObjectFlowTable.hh"

#include "game/system/ResourceManager.hh"

#include <cstring>

namespace Kinoko::Field {

/// @addr{0x8082C10C}
/// @brief Constructor that obtains a pointer to the provided filename (`ObjFlow.bin`), parses
/// the count, and obtains pointers to the two data sections
/// @param filename The name of the file to parse (`ObjFlow.bin`)
/// @details Loads the file and reads the @ref m_count from the header. Sets @ref m_sets and
/// @ref m_slots to point to the respective data sections.
ObjectFlowTable::ObjectFlowTable(const char *filename) {
    SFile *file = reinterpret_cast<SFile *>(System::ResourceManager::Instance()->getFile(filename,
            nullptr, System::ArchiveId::Core));

    m_count = parse<s16>(file->count);
    m_sets = file->sets;
    m_slots = reinterpret_cast<const s16 *>(m_sets + m_count);
}

/// @addr{0x8082C1F4}
/// @brief Default destructor
ObjectFlowTable::~ObjectFlowTable() = default;

/// @addr{0x8082C178}
/// @brief Iterates the @ref SObjectCollisionSet entries and returns the @ref ObjectId of the
/// entry with a matching name
/// @param name The name of the object to look up
/// @return The @ref ObjectId corresponding to the provided name, or @ref ObjectId::None if not
/// found
ObjectId ObjectFlowTable::getIdFromName(const char *name) const {
    for (s16 i = 0; i < m_count; ++i) {
        const auto *curSet = set(i);
        ASSERT(curSet);

        if (strncmp(name, curSet->name, sizeof(curSet->name)) == 0) {
            return static_cast<ObjectId>(parse<u16>(curSet->id));
        }
    }

    return ObjectId::None;
}

} // namespace Kinoko::Field

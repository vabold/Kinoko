#include "ResDic.hh"

namespace Kinoko::Abstract::g3d {

/// @brief Constructor
/// @param data The dictionary in memory
ResDic::ResDic(const void *data) : m_data(reinterpret_cast<const Data *>(data)) {}

/// @brief Destructor
ResDic::~ResDic() = default;

/// @addr{0x8004C050}
/// @brief Looks up an entry by name
/// @param name The name of the entry
/// @return The entry's data, or `nullptr` if there is no entry named `name`
void *ResDic::operator[](const char *name) const {
    if (!m_data || !name) {
        return nullptr;
    }

    const NodeData *node = get(name, std::strlen(name));

    if (node) {
        return reinterpret_cast<void *>(
                reinterpret_cast<uintptr_t>(m_data) + parse<s32>(node->ofsData));
    }

    return nullptr;
}

/// @brief Looks up an entry by index
/// @param idx The index of the entry, not counting the sentinel node
/// @return The entry's data, or `nullptr` if the dictionary is null
/// @warning Panics if `idx` is out of range.
void *ResDic::operator[](size_t idx) const {
    if (!m_data) {
        return nullptr;
    }

    ASSERT(idx < parse<u32>(m_data->numData));
    const NodeData *node = &m_data->data[idx + 1];

    return reinterpret_cast<void *>(
            reinterpret_cast<uintptr_t>(m_data) + parse<s32>(node->ofsData));
}

/// @addr{0x8004BF70}
/// @brief Finds the node for a name
/// @param pName The name to look up
/// @param len The length of `pName`
/// @return The node whose name is `pName`, or `nullptr` if there is none
/// @details Starts at the sentinel node and walks down the tree, following the name bit that each
/// node tests, until it reaches a link back up the tree. The node at the end of that link is the
/// only one that can match, so its name is compared to `pName`.
const ResDic::NodeData *ResDic::get(const char *pName, u32 len) const {
    const NodeData *c = &m_data->data[0];
    const NodeData *x = &m_data->data[parse<u16>(c->idxLeft)];

    while (parse<u16>(c->ref) > parse<u16>(x->ref)) {
        c = x;

        u32 wd = parse<u16>(x->ref) >> 3;
        u32 pos = parse<u16>(x->ref) & 7;

        if (wd < len && (pName[wd] >> pos) & 1) {
            x = &m_data->data[parse<u16>(x->idxRight)];
        } else {
            x = &m_data->data[parse<u16>(x->idxLeft)];
        }
    }

    s32 stringOffset = parse<s32>(x->ofsString);

    if (stringOffset != 0) {
        const char *xName =
                reinterpret_cast<const char *>(reinterpret_cast<uintptr_t>(m_data) + stringOffset);

        if (std::strcmp(pName, xName) == 0) {
            return x;
        }
    }

    return nullptr;
}

} // namespace Kinoko::Abstract::g3d

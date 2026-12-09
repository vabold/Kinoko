#pragma once

#include <Common.hh>

#include <cstring>

// Credit: kiwi515/ogws

namespace Kinoko::Abstract::g3d {

/// @brief A handle to a dictionary in a `.brres` file, which looks up the file's sections by name
/// or by index
/// @details The dictionary is a radix tree. Its first node is a sentinel whose @ref
/// NodeData::idxLeft points to the root of the tree, and each node after it is one entry, with a
/// name and data.
class ResDic {
public:
    /** @brief A node in the dictionary's radix tree
     * @details The node's @ref ref selects one bit of the name being looked up. @ref get() splits
     * it as follows:
     * @code{.unparsed}
     *  15                           3 2     0
     * ┌──────────────────────────────┬───────┐
     * │    byte index (ref >> 3)     │  bit  │
     * └──────────────────────────────┴───────┘
     *                                (ref & 7)
     * @endcode
     * The lookup goes to @ref idxRight if that bit is 1 and to @ref idxLeft otherwise. A name
     * shorter than the byte index counts as a 0 bit.
     *
     * The tree's links can point back up the tree. A link to a node whose @ref ref is greater than
     * or equal to the current node's is a link back to an ancestor or to the node itself, and it
     * ends the lookup.
     **/
    struct NodeData {
        u16 ref;       ///< The index of the name bit this node tests
        u16 flag;      ///< Unused
        u16 idxLeft;   ///< The index of the node to go to if the bit is 0
        u16 idxRight;  ///< The index of the node to go to if the bit is 1
        s32 ofsString; ///< The offset from the dictionary to the entry's name, or 0 if it has none
        s32 ofsData;   ///< The offset from the dictionary to the entry's data
    };

    STATIC_ASSERT(sizeof(NodeData) == 0x10);

    /// @brief The dictionary in memory
    struct Data {
        u32 size;         ///< The size of the dictionary, in bytes
        u32 numData;      ///< The number of entries, not counting the sentinel node
        NodeData data[1]; ///< The sentinel node, followed by one node per entry
    };

    ResDic(const void *data);
    ~ResDic();

    [[nodiscard]] void *operator[](const char *name) const;
    [[nodiscard]] void *operator[](size_t idx) const;

private:
    [[nodiscard]] const NodeData *get(const char *pName, u32 len) const;

    const Data *const m_data; ///< The dictionary in memory
};

} // namespace Kinoko::Abstract::g3d

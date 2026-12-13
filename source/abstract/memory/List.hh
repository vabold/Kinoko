#pragma once

#include "abstract/memory/Memory.hh"

namespace Kinoko::Abstract::Memory {

/// @brief The links that an object in a @ref MEMList holds to its neighbors
struct MEMLink {
    void *m_prevObject; ///< The previous object in the list, or `nullptr` if this is the head
    void *m_nextObject; ///< The next object in the list, or `nullptr` if this is the tail
};

/// @brief An intrusive doubly-linked list, where each object holds its own @ref MEMLink
/// @details Each object in the list has a @ref MEMLink at the same offset, @ref m_offset. Unlike
/// `std::list`, this never allocates, because the links are part of the objects. An object can
/// also be removed in O(1) given only a pointer to it. Because the list is plain data,
/// @ref Host::Context can copy it with `memcpy`.
struct MEMList {
    MEMList();
    MEMList(u16 offset);

    /// @brief Checks whether two lists have the same head, tail, count and link offset
    /// @param rhs The list to compare with
    /// @return `true` if the lists are equal, `false` otherwise
    /// @note This is defined so that lists can be copied in @ref Host::Context switches.
    [[nodiscard]] bool operator==(const MEMList &rhs) const = default;

    void append(void *object);
    void remove(void *object);
    [[nodiscard]] void *getFirst();
    [[nodiscard]] void *getNext(void *object);

    void *m_headObject; ///< The first object in the list, or `nullptr` if the list is empty
    void *m_tailObject; ///< The last object in the list, or `nullptr` if the list is empty
    u16 m_numObjects;   ///< The number of objects in the list
    u16 m_offset;       ///< The offset of the @ref MEMLink within each object, in bytes

private:
    void setFirstObject(void *object);
    [[nodiscard]] MEMLink *getLink(void *object);
};

} // namespace Kinoko::Abstract::Memory

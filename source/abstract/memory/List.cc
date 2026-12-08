#include "List.hh"

#include <Logger.hh>

namespace Kinoko::Abstract::Memory {

/// @brief Constructor for an empty list whose links are at the start of each object
MEMList::MEMList() : MEMList(0) {}

/// @addr{0x80199BF0}
/// @brief Constructor for an empty list
/// @param offset The offset of the @ref MEMLink within each object, in bytes
MEMList::MEMList(u16 offset) {
    m_headObject = nullptr;
    m_tailObject = nullptr;
    m_numObjects = 0;
    m_offset = offset;
}

/// @addr{0x80199C08}
/// @brief Adds an object to the end of the list
/// @param object The object to add, which must not already be in a list
/// @details Panics if `object` is `nullptr`.
/// @warning Corrupts the list the object is in if `object` is already in a list.
void MEMList::append(void *object) {
    ASSERT(object);

    if (!m_headObject) {
        setFirstObject(object);
    } else {
        MEMLink *link = getLink(object);

        link->m_prevObject = m_tailObject;
        link->m_nextObject = nullptr;

        getLink(m_tailObject)->m_nextObject = object;
        m_tailObject = object;
        ++m_numObjects;
    }
}

/// @addr{0x80199C78}
/// @brief Removes an object from the list
/// @param object The object to remove, which must be in this list
/// @details Clears the object's links. Panics if `object` is `nullptr`.
/// @warning The list will get corrupted if `object` does not exist in this list.
void MEMList::remove(void *object) {
    ASSERT(object);

    MEMLink *link = getLink(object);

    if (!link->m_prevObject) {
        m_headObject = link->m_nextObject;
    } else {
        getLink(link->m_prevObject)->m_nextObject = link->m_nextObject;
    }

    if (!link->m_nextObject) {
        m_tailObject = link->m_prevObject;
    } else {
        getLink(link->m_nextObject)->m_prevObject = link->m_prevObject;
    }

    link->m_prevObject = nullptr;
    link->m_nextObject = nullptr;
    --m_numObjects;
}

/// @brief Gets the first object in the list
/// @return The first object, or `nullptr` if the list is empty
void *MEMList::getFirst() {
    return getNext(nullptr);
}

/// @addr{0x80199CE4}
/// @brief Gets the object after another object in the list
/// @param object The object, or `nullptr` to get the first object
/// @return The next object, or `nullptr` if `object` is the last one
void *MEMList::getNext(void *object) {
    return object ? getLink(object)->m_nextObject : m_headObject;
}

/// @brief Adds the first object to an empty list
/// @param object The object to add
/// @details Panics if `object` is `nullptr`.
void MEMList::setFirstObject(void *object) {
    ASSERT(object);

    MEMLink *link = getLink(object);

    link->m_nextObject = nullptr;
    link->m_prevObject = nullptr;

    m_headObject = object;
    m_tailObject = object;
    ++m_numObjects;
}

/// @brief Gets an object's links
/// @param object The object
/// @return The @ref MEMLink at @ref m_offset bytes into the object
MEMLink *MEMList::getLink(void *object) {
    return reinterpret_cast<MEMLink *>(GetAddrNum(object) + m_offset);
}

} // namespace Kinoko::Abstract::Memory

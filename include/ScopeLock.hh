#pragma once

#include <Common.hh>

#include <egg/core/ExpHeap.hh>

namespace Kinoko {

/// @brief Temporarily changes some state for the duration of a scope
/// @tparam T The type of state to change
/// @see ScopeLock<GroupID>
template <typename T>
class ScopeLock;

/// @brief Tags heap allocations made in the current scope with a @ref GroupID
/// @details Used as `ScopeLock<GroupID> lock(GroupID::Race);`. Only has an effect in debug builds,
/// where it sets the group ID of the current heap, which must be an @ref EGG::ExpHeap. The group
/// ID is reset to @ref GroupID::None when the lock goes out of scope.
template <>
class ScopeLock<GroupID> {
public:
    /// @brief Constructor
    /// @param newID The group to tag allocations with until the lock goes out of scope
    ScopeLock([[maybe_unused]] GroupID newID) {
#ifdef BUILD_DEBUG
        EGG::ExpHeap *heap = EGG::Heap::dynamicCastToExp(EGG::Heap::getCurrentHeap());
        ASSERT(heap);
        GroupID prevID = static_cast<GroupID>(heap->getGroupID());

        if (prevID != GroupID::None) {
            WARN("Overwriting non-default group ID! Replacing %d with %d", prevID, newID);
        }

        heap->setGroupID(static_cast<u16>(newID));
#endif
    }

    /// @brief Destructor
    /// @details Resets the current heap's group ID to @ref GroupID::None.
    ~ScopeLock() {
#ifdef BUILD_DEBUG
        EGG::ExpHeap *heap = EGG::Heap::dynamicCastToExp(EGG::Heap::getCurrentHeap());
        ASSERT(heap);
        heap->setGroupID(static_cast<u16>(GroupID::None));
#endif
    }
};

} // namespace Kinoko

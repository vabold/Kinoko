#include "Disposer.hh"

#include "egg/core/Heap.hh"

namespace Kinoko::EGG {

/// @brief Gets the offset of @ref m_link within the class
/// @return The offset in bytes
/// @details `offsetof` isn't guaranteed to work on classes that aren't standard-layout, and
/// Disposer has a virtual destructor. Instead of hardcoding an offset, we derive it ourselves.
u16 Disposer::getLinkOffset() {
    auto offset = reinterpret_cast<uintptr_t>(&static_cast<Disposer *>(nullptr)->m_link);
    return static_cast<u16>(offset);
}

/// @addr{0x8021A0F0}
/// @brief Constructor
/// @details Registers this object with the heap that contains it, if there is one.
Disposer::Disposer() {
    m_heap = Heap::FindContainHeap(this);
    if (m_heap) {
        m_heap->appendDisposer(this);
    }
}

/// @addr{0x8021A144}
/// @brief Destructor
/// @details Unregisters this object from its heap, if it has one.
Disposer::~Disposer() {
    if (m_heap) {
        m_heap->removeDisposer(this);
    }
}

} // namespace Kinoko::EGG

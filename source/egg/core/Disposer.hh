#pragma once

#include <abstract/memory/List.hh>

namespace Kinoko::EGG {

class Heap;

/// @brief An interface for ensuring certain structures and classes are destroyed with the heap
/// @details A disposer registers itself with the heap that contains it on construction. When that
/// heap is destroyed, it calls the destructor of every disposer it still holds. Singletons are
/// expected to inherit Disposer.
class Disposer {
    /// @brief Calls the protected destructor when destroying its disposers
    friend class Heap;

public:
    [[nodiscard]] static u16 getLinkOffset();

protected:
    Disposer();
    virtual ~Disposer();

private:
    Heap *m_heap; ///< The heap containing this object, or `nullptr` if none does
    Abstract::Memory::MEMLink m_link; ///< This object's link in @ref m_heap's list of disposers
};

} // namespace Kinoko::EGG

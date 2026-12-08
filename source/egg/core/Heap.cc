#include "egg/core/ExpHeap.hh"

using namespace Kinoko;
using namespace Abstract::Memory;

namespace Kinoko::EGG {

/// @addr{0x802296E8}
/// @brief Constructor
/// @param handle The low-level heap to wrap
/// @details Adds the heap to @ref s_heapList.
Heap::Heap(MEMiHeapHead *handle) : m_handle(handle), m_children(Disposer::getLinkOffset()) {
    m_parentHeap = nullptr;
    m_name = "NoName";
    m_flags.makeAllZero();

    s_heapList.append(this);
}

/// @addr{0x80229780}
/// @brief Destructor
/// @details Removes the heap from @ref s_heapList.
Heap::~Heap() {
    s_heapList.remove(this);
}

/// @addr{0x80229C5C}
/// @brief Destroys every @ref Disposer in the heap
/// @details Each disposer's destructor removes it from @ref m_children, so this loops until the
/// list is empty.
void Heap::dispose() {
    Disposer *node = nullptr;
    while ((node = reinterpret_cast<Disposer *>(m_children.getFirst()))) {
        node->~Disposer();
    }

    ASSERT(!m_children.m_headObject && !m_children.m_tailObject);
}

/// @addr{0x80229D74}
/// @brief Makes this heap the current heap
/// @return The previous current heap
Heap *Heap::becomeCurrentHeap() {
    Heap *oldHeap = s_currentHeap;
    s_currentHeap = this;
    return oldHeap;
}

/// @addr{0x80229814}
/// @brief Allocates a block of memory
/// @param size The size of the block in bytes
/// @param align The alignment of the block. A negative alignment allocates from the end of the heap
/// @param pHeap The heap to allocate from, or `nullptr` to use @ref s_currentHeap
/// @return A pointer to the block, or `nullptr` if the allocation failed
/// @details Logs a warning and returns `nullptr` if:
/// - `pHeap` is `nullptr` and the allocation from @ref s_currentHeap fails.
/// - `pHeap` and @ref s_currentHeap are both `nullptr`.
void *Heap::Alloc(size_t size, int align, Heap *pHeap) {
    Heap *currentHeap = s_currentHeap;

    if (pHeap) {
        return pHeap->alloc(size, align);
    }

    if (currentHeap) {
        void *block = currentHeap->alloc(size, align);

        if (!block) {
            u32 heapFreeSize = currentHeap->getAllocatableSize(0x4);
            s32 heapSize = GetAddrNum(currentHeap->getEndAddress()) -
                    GetAddrNum(currentHeap->getStartAddress());

            constexpr f32 BYTES_TO_MBYTES = 1024.0f * 1024.0f;
            f32 heapSizeMB = static_cast<f32>(heapSize) / BYTES_TO_MBYTES;
            f32 heapFreeSizeMB = static_cast<f32>(heapFreeSize) / BYTES_TO_MBYTES;
            f32 sizeMB = static_cast<f32>(size) / BYTES_TO_MBYTES;

            WARN("HEAP ALLOC FAIL (%p, %s):\nTotal bytes: %d (%.1fMBytes)\nFree bytes: %d "
                 "(%.1fMBytes)\nAlloc bytes: %zu "
                 "(%.1fMBytes)\nAlign: %d",
                    currentHeap, currentHeap->getName(), heapSize, static_cast<f64>(heapSizeMB),
                    heapFreeSize, static_cast<f64>(heapFreeSizeMB), size, static_cast<f64>(sizeMB),
                    align);
        }

        return block;
    }

    WARN("HEAP ALLOC FAIL: Cannot allocate %zu from heap %p", size, pHeap);
    return nullptr;
}

/// @addr{0x80229B84}
/// @brief Frees a block of memory
/// @param block A pointer to the block. Does nothing if `nullptr`
/// @param pHeap The heap the block was allocated from, or `nullptr` to find it from the block
/// @details If `pHeap` is `nullptr` and no heap contains the block, the block isn't freed.
void Heap::Free(void *block, Heap *pHeap) {
    // Deleting nullptr should be no-op
    if (!block) {
        return;
    }

    if (!pHeap) {
        MEMiHeapHead *handle = MEMiHeapHead::FindContainHeap(block);
        if (!handle) {
            return;
        }

        pHeap = FindHeap(handle);
        if (!pHeap) {
            return;
        }
    }

    pHeap->free(block);
}

/// @brief Finds the heap that wraps a low-level heap
/// @param handle The low-level heap
/// @return The heap, or `nullptr` if none wraps `handle`
Heap *Heap::FindHeap(MEMiHeapHead *handle) {
    Heap *node = nullptr;
    while ((node = reinterpret_cast<Heap *>(s_heapList.getNext(node)))) {
        if (node->m_handle == handle) {
            return node;
        }
    }

    return nullptr;
}

/// @addr{0x80229ADC}
/// @brief Finds the heap that contains a block of memory
/// @param block A pointer to the block
/// @return The heap, or `nullptr` if no heap contains the block
/// @details If heaps are nested, this returns the innermost heap that contains the block.
Heap *Heap::FindContainHeap(const void *block) {
    MEMiHeapHead *handle = MEMiHeapHead::FindContainHeap(block);
    return handle ? FindHeap(handle) : nullptr;
}

/// @brief Gets the offset of @ref m_link within the class
/// @return The offset in bytes
/// @details `offsetof` isn't guaranteed to work on classes that aren't standard-layout, and Heap
/// has virtual functions. Instead of hardcoding an offset, we derive it ourselves.
u16 Heap::GetLinkOffset() {
    auto offset = reinterpret_cast<uintptr_t>(&static_cast<Heap *>(nullptr)->m_link);
    return static_cast<u16>(offset);
}

/// @brief Allocates a block of memory
/// @param size The size of the block in bytes
/// @param align The alignment of the block. A negative alignment allocates from the end of the heap
/// @param pHeap The heap to allocate from, or `nullptr` to use the current heap
/// @return A pointer to the block, or `nullptr` if the allocation failed
/// @see Heap::Alloc()
void *egg_alloc(size_t size, s32 align, Heap *pHeap) {
    return Heap::Alloc(size, align, pHeap);
}

/// @brief Frees a block of memory
/// @param block A pointer to the block. Does nothing if `nullptr`
/// @param pHeap The heap the block was allocated from, or `nullptr` to find it from the block
/// @see Heap::Free()
void egg_free(void *block, Heap *pHeap) {
    Heap::Free(block, pHeap);
}

MEMList Heap::s_heapList = MEMList(Heap::GetLinkOffset());
Heap *Heap::s_currentHeap = nullptr;

} // namespace Kinoko::EGG

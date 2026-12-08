#pragma once

#include "egg/core/Disposer.hh"

#include <abstract/memory/HeapCommon.hh>

#include <list>
#include <new>

namespace Kinoko {

namespace Host {

class Context;

} // namespace Host

namespace EGG {

class ExpHeap;
class FrmHeap;

/// @brief The base class for EGG's memory heaps
/// @details A heap wraps a low-level @ref Abstract::Memory::MEMiHeapHead. Every heap is kept in
/// @ref s_heapList so that it can be found from a block it contains. Each heap also owns the
/// @ref Disposer objects allocated inside it, and destroys them when the heap is destroyed.
class Heap : Disposer {
    /// @brief Saves and restores @ref s_heapList and @ref s_currentHeap when switching contexts
    friend class Host::Context;

public:
    /// @brief The type of heap
    /// @details Used by @ref DynamicCastToExp() and @ref DynamicCastToFrm() to check a cast.
    enum class Kind {
        None,     ///< Uninitialized or invalid
        Expanded, ///< @ref ExpHeap
        Frame,    ///< @ref FrmHeap
        Unit,     ///< Unit heap. Unused in Kinoko
        Assert,   ///< Assert heap. Unused in Kinoko
    };

    Heap(Abstract::Memory::MEMiHeapHead *handle);
    ~Heap() override;

    /// @brief Destroys the heap and frees its memory from the parent heap, if it has one
    virtual void destroy() = 0;

    /// @brief Gets the type of heap
    /// @return The heap's @ref Kind
    [[nodiscard]] virtual Kind getHeapKind() const = 0;

    /// @brief Allocates a block of memory from the heap
    /// @param size The size of the block in bytes
    /// @param align The alignment of the block. A negative alignment allocates from the end of the
    /// heap
    /// @return A pointer to the block, or `nullptr` if the allocation failed
    [[nodiscard]] virtual void *alloc(size_t size, s32 align) = 0;

    /// @brief Frees a block of memory that was allocated from the heap
    /// @param block A pointer to the block
    virtual void free(void *block) = 0;

    /// @brief Gets the size of the largest block that can be allocated
    /// @param align The alignment of the block
    /// @return The size in bytes
    [[nodiscard]] virtual u32 getAllocatableSize(s32 align = 4) const = 0;

    void dispose();

    /// @brief Prevents any further allocations from the heap
    void disableAllocation() {
        m_flags.setBit(eFlags::Lock);
    }

    /// @brief Allows allocations from the heap again
    void enableAllocation() {
        m_flags.resetBit(eFlags::Lock);
    }

    /// @brief Checks whether allocations from the heap are disabled
    /// @return `true` if allocations are disabled, `false` otherwise
    [[nodiscard]] bool tstDisableAllocation() const {
        return m_flags.onBit(eFlags::Lock);
    }

    /// @brief Adds a @ref Disposer to the list of objects destroyed with the heap
    /// @param disposer The disposer to add
    void appendDisposer(Disposer *disposer) {
        m_children.append(disposer);
    }

    /// @brief Removes a @ref Disposer from the list of objects destroyed with the heap
    /// @param disposer The disposer to remove
    void removeDisposer(Disposer *disposer) {
        m_children.remove(disposer);
    }

    Heap *becomeCurrentHeap();

    /// @beginSetters

    /// @brief Sets the heap's name
    /// @param name The name, used in log messages
    void setName(const char *name) {
        m_name = name;
    }

    /// @brief Sets the heap this heap was allocated from
    /// @param heap The parent heap
    void setParentHeap(Heap *heap) {
        m_parentHeap = heap;
    }

    /// @endSetters

    /// @beginGetters

    /// @brief Gets the start of the heap's memory
    /// @return A pointer to the heap object, which is stored at the start of the memory
    [[nodiscard]] void *getStartAddress() {
        return this;
    }

    /// @brief Gets the end of the heap's memory
    /// @return A pointer one past the last byte the heap manages
    [[nodiscard]] void *getEndAddress() {
        return m_handle->getHeapEnd();
    }

    /// @brief Gets the heap's name
    /// @return The name, or `NoName` if none was set
    [[nodiscard]] const char *getName() const {
        return m_name;
    }

    /// @addr{0x80229AD4}
    /// @brief Gets the heap this heap was allocated from
    /// @return The parent heap, or `nullptr` if it has none
    [[nodiscard]] Heap *getParentHeap() const {
        return m_parentHeap;
    }

    /// @endGetters

    [[nodiscard]] static void *Alloc(size_t size, int align, Heap *pHeap);
    static void Free(void *block, Heap *pHeap);

    [[nodiscard]] static Heap *FindHeap(Abstract::Memory::MEMiHeapHead *handle);
    [[nodiscard]] static Heap *FindContainHeap(const void *block);

    /// @brief Casts a heap to an @ref ExpHeap, if it is one
    /// @param heap The heap to cast
    /// @return The heap as an @ref ExpHeap, or `nullptr` if it isn't one
    [[nodiscard]] static ExpHeap *DynamicCastToExp(Heap *heap) {
        return heap->getHeapKind() == Kind::Expanded ? reinterpret_cast<ExpHeap *>(heap) : nullptr;
    }

    /// @brief Casts a heap to a @ref FrmHeap, if it is one
    /// @param heap The heap to cast
    /// @return The heap as a @ref FrmHeap, or `nullptr` if it isn't one
    [[nodiscard]] static FrmHeap *DynamicCastToFrm(Heap *heap) {
        return heap->getHeapKind() == Kind::Frame ? reinterpret_cast<FrmHeap *>(heap) : nullptr;
    }

    /// @brief Gets the heap that allocations use when no heap is given
    /// @return @ref s_currentHeap
    [[nodiscard]] static Heap *GetCurrentHeap() {
        return s_currentHeap;
    }

    [[nodiscard]] static u16 GetLinkOffset();

protected:
    /// @brief Flags that control the heap's behavior
    enum class eFlags {
        Lock = 0, ///< Allocations from the heap are disabled
    };

    /// @brief A bitfield of @ref eFlags
    typedef TBitFlag<u16, eFlags> Flags;

    Abstract::Memory::MEMiHeapHead *const m_handle; ///< The low-level heap this heap wraps
    Heap *m_parentHeap;                             ///< The heap this heap was allocated from
    Flags m_flags;                                  ///< Flags that control the heap's behavior
    Abstract::Memory::MEMLink m_link;               ///< This heap's link in @ref s_heapList
    Abstract::Memory::MEMList m_children; ///< The @ref Disposer objects destroyed with this heap
    const char *m_name;                   ///< The heap's name, used in log messages

    /// @addr{0x80384320}
    /// @brief The list of all heaps
    static Abstract::Memory::MEMList s_heapList;

    /// @addr{0x80386EA0}
    /// @brief The heap that allocations use when no heap is given
    static Heap *s_currentHeap;
};

[[nodiscard]] void *egg_alloc(size_t size, s32 align = 4, Heap *pHeap = nullptr);
void egg_free(void *block, Heap *pHeap = nullptr);

/// @brief Allocates and constructs an object from an EGG heap
/// @tparam T The type of the object
/// @tparam Args The types of the constructor's arguments
/// @param args The constructor's arguments
/// @return A pointer to the new object
/// @details The object is allocated from the current heap. Use @ref egg_delete() to destroy it.
template <typename T, typename... Args>
[[nodiscard]] T *egg_new(Args &&...args) {
    return ::new (egg_alloc(sizeof(T), static_cast<s32>(alignof(T))))
            T(std::forward<Args>(args)...);
}

/// @brief Destroys an object created by @ref egg_new() and frees its memory
/// @tparam T The type of the object
/// @param ptr A pointer to the object. Does nothing if `nullptr`
template <typename T>
void egg_delete(const T *ptr) {
    if (ptr) {
        ptr->~T();
        egg_free(const_cast<T *>(ptr));
    }
}

/// @brief Allocates and default-constructs an array of objects from an EGG heap
/// @tparam T The type of the objects
/// @param count The number of objects
/// @return A pointer to the first object
/// @details The array is allocated from the current heap. Use @ref egg_delete_array() to destroy
/// it.
template <typename T>
[[nodiscard]] T *egg_new_array(size_t count) {
    T *p = static_cast<T *>(egg_alloc(sizeof(T) * count, static_cast<s32>(alignof(T))));
    for (size_t i = 0; i < count; ++i) {
        ::new (p + i) T();
    }
    return p;
}

/// @brief Destroys an array created by @ref egg_new_array() and frees its memory
/// @tparam T The type of the objects
/// @param ptr A pointer to the first object. Does nothing if `nullptr`
/// @param count The number of objects
/// @details The objects are destroyed in reverse order.
template <typename T>
void egg_delete_array(T *ptr, size_t count) {
    if (ptr) {
        for (size_t i = count; i-- > 0;) {
            ptr[i].~T();
        }
        egg_free(ptr);
    }
}

} // namespace EGG

} // namespace Kinoko

/// @brief Grants Kinoko::EGG::egg_new and Kinoko::EGG::egg_delete access to a class' private
/// constructors/destructor, without making them public
#define EGG_NEW_DELETE_FRIEND \
    template <typename T, typename... Args> \
    friend T *Kinoko::EGG::egg_new(Args &&...args); \
    template <typename T> \
    friend void Kinoko::EGG::egg_delete(const T *ptr);

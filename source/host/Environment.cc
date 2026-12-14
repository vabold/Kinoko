#include "Environment.hh"

#include "Pages.hh"

#include <egg/core/ExpHeap.hh>
#include <egg/core/SceneManager.hh>

#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
#include <immintrin.h>
#endif

namespace Kinoko::Host {

static void *s_memorySpace = nullptr;   ///< The memory block that every heap is allocated from
static EGG::Heap *s_rootHeap = nullptr; ///< The root heap, which spans `s_memorySpace`

#if defined(__arm64__) || defined(__aarch64__)
/// @brief Makes the CPU treat denormal floats as zero
static void FlushDenormalsToZero() {
    uint64_t fpcr;
    asm("mrs %0,   fpcr" : "=r"(fpcr));
    asm("msr fpcr, %0" ::"r"(fpcr | (1 << 24)));
}
#elif defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
/// @brief Makes the CPU treat denormal floats as zero
static void FlushDenormalsToZero() {
    _MM_SET_DENORMALS_ZERO_MODE(_MM_DENORMALS_ZERO_ON);
}
#endif

/// @brief Prepares the process to run Kinoko
/// @details Makes the CPU treat denormal floats as zero, then allocates `s_memorySpace` and
/// creates the root heap in it. `s_memorySpace` can be read and written, but not executed (see
/// @ref Pages). The root heap becomes the current heap and the scene manager's root heap. Calling
/// this again only applies the denormal setting to the calling thread, since the memory is only
/// allocated once.
/// @note This must be called before any system is created.
/// @warning The denormal setting only applies to the calling thread, so frames must be calculated
/// on a thread that has called this function.
void Init() {
    FlushDenormalsToZero();

    if (s_memorySpace) {
        return;
    }

    Pages::DenyReadImpliesExec();

    s_memorySpace = Pages::Alloc(MEMORY_SPACE_SIZE);
    s_rootHeap = EGG::ExpHeap::Create(s_memorySpace, MEMORY_SPACE_SIZE, DEFAULT_OPT);
    s_rootHeap->setName("EGGRoot");
    s_rootHeap->becomeCurrentHeap();

    EGG::SceneManager::SetRootHeap(s_rootHeap);
}

} // namespace Kinoko::Host

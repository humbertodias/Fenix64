#define HAVE_POSIX_MEMALIGN 1
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "libco/libco.h"

/* Windows fibers switch stack bounds along with the registers. Only undo
 * a thread conversion made by this core, never one made by the frontend. */
static BOOL converted;
static void WINAPI enter_fiber(void *entry) { ((void (*)(void))entry)(); }
cothread_t co_active(void) { return GetCurrentFiber(); }
cothread_t co_create(unsigned int size, void (*entry)(void))
{
    void *fiber = CreateFiberEx(0, size, FIBER_FLAG_FLOAT_SWITCH, enter_fiber, (void *)entry);
    if (fiber && !IsThreadAFiber()) {
        if (!ConvertThreadToFiberEx(NULL, FIBER_FLAG_FLOAT_SWITCH)) {
            DeleteFiber(fiber);
            return NULL;
        }
        converted = TRUE;
    }
    return fiber;
}
void co_switch(cothread_t fiber) { SwitchToFiber(fiber); }
void co_delete(cothread_t fiber)
{
    DeleteFiber(fiber);
    if (converted) ConvertFiberToThread();
    converted = FALSE;
}
#elif defined(__aarch64__)
#include "libco/aarch64.c"
#elif defined(__x86_64__)
#include "libco/amd64.c"
#else
#error Unsupported libco architecture
#endif

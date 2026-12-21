/* A monotonic clock for the host's timings, kept apart from the decomp's headers (windows.h clashes with them). */
#include <stdint.h>
#ifdef _WIN32
#include <windows.h>
#elif defined(__3DS__)
#include <3ds.h>
#else
#include <time.h>
#endif

uint64_t host_clock_ns(void)
{
#ifdef _WIN32
    static LARGE_INTEGER freq;
    LARGE_INTEGER now;

    if (freq.QuadPart == 0) {
        QueryPerformanceFrequency(&freq);
    }
    QueryPerformanceCounter(&now);
    return (uint64_t)((double)now.QuadPart * 1e9 / (double)freq.QuadPart);
#elif defined(__3DS__)
    /* the system's ticks (268111856 a second), without newlib's clock_gettime and its 64-bit divisions */
    return (uint64_t)((double)svcGetSystemTick() * (1e9 / SYSCLOCK_ARM11));
#else
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000u + (uint64_t)ts.tv_nsec;
#endif
}

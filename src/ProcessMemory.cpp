/// @file ProcessMemory.cpp
/// Kept in its own file so <windows.h> does not leak its macros into Qt-heavy sources.
#include "ProcessMemory.h"

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#ifdef _MSC_VER
#pragma comment(lib, "psapi.lib")
#endif

double ProcessPrivateMemoryMiB()
{
    PROCESS_MEMORY_COUNTERS_EX counters;
    if (!GetProcessMemoryInfo(GetCurrentProcess(),
                              reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
                              sizeof(counters)))
        return -1;
    return counters.PrivateUsage / (1024.0 * 1024.0);
}
#else
#include <cstdio>

double ProcessPrivateMemoryMiB()
{
    // Linux fallback (used only by builds of the test tools): resident set size from /proc.
    long pages = 0, resident = 0;
    FILE* f = fopen("/proc/self/statm", "r");
    if (!f)
        return -1;
    const int n = fscanf(f, "%ld %ld", &pages, &resident);
    fclose(f);
    return n == 2 ? resident * 4096.0 / (1024.0 * 1024.0) : -1;
}
#endif

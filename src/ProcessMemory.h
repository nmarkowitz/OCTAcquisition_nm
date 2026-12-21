/// @file ProcessMemory.h
/// Reports this process's own memory use, for per-tile diagnostics.
#ifndef PROCESSMEMORY_H
#define PROCESSMEMORY_H

/// Private memory committed by this process in MiB (Windows "Commit size" / Private Bytes):
/// memory that belongs to OCT.exe alone and grows if it leaks. Returns -1 where unavailable.
double ProcessPrivateMemoryMiB();

#endif // PROCESSMEMORY_H

/**
 * @file    MingwExitShim.cpp
 * @brief   _Exit for the Windows simulator built by TouchGFX Designer's MinGW.
 *
 * The SDK's simulator automation (SDK/Simulator/Automation/Options.hpp) calls
 * std::_Exit. Designer 4.26.1 ships a MinGW-w64 GCC 13 that links the old
 * msvcrt runtime, and there libmingw32's ucrt_exit_wrappers.o supplies _Exit by
 * importing it from the newer ucrt runtime, which this link has no import
 * library for: "undefined reference to _imp___Exit / _imp__quick_exit".
 *
 * Defining _Exit here means that archive member is never pulled in. msvcrt's
 * own _exit does the same job: end the process at once, with no atexit
 * handlers and no stream flushing.
 *
 * Only the MinGW msvcrt build needs it; the Linux simulator, MSVC and a
 * ucrt-based MinGW all have a working _Exit and compile this to nothing.
 */

#if defined(__MINGW32__) && !defined(_UCRT)

#include <process.h>

extern "C" void _Exit(int status)
{
    _exit(status);
}

#endif

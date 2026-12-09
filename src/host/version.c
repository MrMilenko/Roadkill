/*
 * host/version.c: Roadkill's version text (port code, not from the original game).
 *
 * ROADKILL_VERSION comes from the build (cmake/version.cmake and port/xbox/Makefile: git describe, e.g.
 * "v0.2.2" or "v0.2.1-4-gabc1234-dirty"); a build without it says "dev".
 */
#include "host/version.h"

#ifdef ROADKILL_VERSION_H
#include "roadkill_version.h"   /* the desktop's build writes it (cmake/version.cmake) */
#endif

#ifndef ROADKILL_VERSION
#define ROADKILL_VERSION "dev"
#endif

const char* roadkill_version(void) { return ROADKILL_VERSION; }

const char* roadkill_platform(void)
{
#if defined(ROADKILL_XBOX)
    return "Xbox";
#elif defined(_WIN32)
    return "Windows";
#elif defined(__APPLE__)
#if defined(__aarch64__) || defined(__arm64__)
    return "macOS arm64";
#else
    return "macOS x86_64";
#endif
#elif defined(__linux__)
    return "Linux";
#else
    return "unknown";
#endif
}

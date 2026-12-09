/*
 * host/version.h: Roadkill's version text and the platform it was built for (port code).
 */
#ifndef ROADKILL_HOST_VERSION_H
#define ROADKILL_HOST_VERSION_H

/* "v0.2.2", "v0.2.1-4-gabc1234-dirty", or "dev" */
const char* roadkill_version(void);
/* "Windows", "macOS arm64", "macOS x86_64", "Linux", "Xbox" */
const char* roadkill_platform(void);

#endif

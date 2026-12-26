#pragma once

// [Network] KEYCHIP: the keychip the online server ([Cards] ARCSERVER) gave this cabinet, for a server that refuses
// the ones it does not know. The same setting and the same request as windowsloader's.

#ifdef __cplusplus
extern "C"
{
#endif

    // Before the first card is read from the server: tells it the keychip, then again every 5 minutes. Blocking, a few
    // seconds at most when the server does not answer
    void keychipInit(void);

#ifdef __cplusplus
}
#endif

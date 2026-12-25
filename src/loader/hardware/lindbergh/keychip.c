#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "keychip.h"
#include "idCardServer.h"
#include "../../config/config.h"
#include "../../log/log.h"

// Initial D 4 and 5 send ALL.Net the serial of their own dump, the same on every PC, and Maximum Tune 3 sends none:
// the loader is what can tell the server which cabinet this is, so that the server lets this address in.
//   POST /sys/servlet/Keychip, "keychip=A69E01K0427&game=id5"
//   200: taken, or with the text UNKNOWN, not one the server gave but let in; 403: refused; 404: a server without it
// Told again every 5 minutes: a home line's address may change. Never sent without ARCSERVER, nor for a game that does
// not use it: a keychip is what the server knows the cabinet by.

#define KEYCHIP_AGAIN_MS (5 * 60 * 1000)
#define KEYCHIP_RETRY_MS (30 * 1000) // the server not reached
#define KEYCHIP_UNKNOWN 1            // keychipSend: 200, UNKNOWN

extern uint32_t gId;
extern int gGrp;

static char keychip[12];
static int lastStatus = -2;

static bool usesArcServer(void)
{
    return gGrp == GROUP_ID4_EXP || gGrp == GROUP_ID4_JAP || gGrp == GROUP_ID5 || gId == WANGAN_MIDNIGHT_MT3 ||
           gId == WANGAN_MIDNIGHT_MT3DX;
}

// Its first 11 letters and digits, in capitals: servers show it with or without its dash, and it is copied by hand
static bool readKeychip(const char *text)
{
    char id[16];
    int n = 0;
    for (const char *c = text; *c; c++)
    {
        if (*c == '-' || *c == ' ' || *c == '"')
            continue;
        bool lower = *c >= 'a' && *c <= 'z';
        if ((!lower && !(*c >= 'A' && *c <= 'Z') && !(*c >= '0' && *c <= '9')) || n == 15)
            return false;
        id[n++] = lower ? *c - 'a' + 'A' : *c;
    }
    if (n != 11 && n != 15)
        return false;
    id[11] = '\0';
    strcpy(keychip, id);
    return true;
}

// The answer's status, -1 when the server is not reached
static int keychipSend(void)
{
    EmulatorConfig *config = getConfig();
    char body[96];
    uint8_t answer[64];
    int n = 0;
    snprintf(body, sizeof(body), "keychip=%s&game=%s", keychip, config->gameShortTitle ? config->gameShortTitle : "");
    int status = arcServerRequest("POST", "/sys/servlet/Keychip", (const uint8_t *)body, (int)strlen(body), answer,
                                  sizeof(answer) - 1, &n);
    answer[n] = '\0';
    if (status == 200 && strstr((const char *)answer, "UNKNOWN"))
        status = KEYCHIP_UNKNOWN;

    if (status != lastStatus)
    {
        lastStatus = status;
        const char *server = config->arcServer;
        if (status == 200)
            log_warn("Keychip: %s taken by %s", keychip, server);
        else if (status == KEYCHIP_UNKNOWN)
            log_warn("Keychip: %s is not one %s gave; it lets this PC in for now", keychip, server);
        else if (status == 403)
            log_error("Keychip: %s REFUSED by %s: not one it gave, or taken back", keychip, server);
        else if (status == 404)
            log_warn("Keychip: %s does not take keychips from the loader (HTTP 404), not asked again", server);
        else if (status > 0)
            log_warn("Keychip: HTTP %d from %s", status, server);
        else
            log_warn("Keychip: %s not reached, tried again every %d s", server, KEYCHIP_RETRY_MS / 1000);
    }
    return status;
}

static int SDLCALL keychipThread(void *unused)
{
    (void)unused;
    while (lastStatus != 404)
    {
        SDL_Delay(lastStatus > 0 ? KEYCHIP_AGAIN_MS : KEYCHIP_RETRY_MS);
        keychipSend();
    }
    return 0;
}

void keychipInit(void)
{
    EmulatorConfig *config = getConfig();
    if (!config->keychip[0] || !usesArcServer())
        return;
    if (!readKeychip(config->keychip))
    {
        log_error("KEYCHIP = %s is not a keychip (11 letters and digits, A69E01K0427, or 16 with the dash, "
                  "A69E-01K04270000): ignored",
                  config->keychip);
        return;
    }
    if (config->arcServer[0] == '\0')
    {
        log_warn("KEYCHIP not used: [Cards] ARCSERVER is not set");
        return;
    }
    if (keychipSend() != 404)
        SDL_DetachThread(SDL_CreateThread(keychipThread, "keychip", NULL));
}

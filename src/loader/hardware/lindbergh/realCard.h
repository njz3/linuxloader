#pragma once

// A real NFC card held to the PC's reader (nfcReader.h, [Cards] CARD_READER) in the games that read cards: it picks
// that player's card by its access code and inserts it, as the card key does; taken off the reader (3 s later, the
// reader's hold), it is taken out. Initial D 4 and 5: the card folder of that access code (ArcServer's, or
// nfc-cards/<family>-<code>), the card key held; Virtua Tennis 3, VF5, R-Tuned (HW210): nfc-cards/<game>-<code>.crd in
// the reader, its card switch on; Maximum Tune 3: the card of that access code offered at the reader-printer's slot.
// Another card held to the reader takes the first one's place.

#ifdef __cplusplus
extern "C"
{
#endif

    // Each frame, on the game's thread, before the inputs reach the game (sdlCalls.c)
    void realCardPoll(void);

#ifdef __cplusplus
}
#endif

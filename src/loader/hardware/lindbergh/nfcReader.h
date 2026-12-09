#pragma once

// A real NFC card reader of the PC, in place of the emulated card ([Cards] CARD_READER, CARD_READER_DEVICE, or the
// game's [Game.<short name>] CARD_READER), ported from windowsloader's nfcreader.cpp (same author, GPL v3):
//   CARD_READER         EMULATED (the default): no real reader, the card key and the card files as before
//                       PCSC: a PC/SC reader (ACS ACR122U, Sony RC-S300/RC-S380, any CCID one): winscard.dll on
//                       Windows, libpcsclite.so.1 on Linux, both loaded only when chosen (no dependency otherwise)
//                       PN532: an NXP PN532 board on a serial port (HSU, 115200 bauds)
//                       SEGA: a Sega Aime reader on a serial port (837-15396, 837-15286, or an Arduino one), 115200
//                       PICO: an AIC Pico (whowechina/aic_pico, a Raspberry Pi Pico with a PN532 or a PN5180) on its
//                       "AIC Pico AIME Port", spoken to in the Sega reader's protocol
//   CARD_READER_DEVICE  PCSC: a part of the reader's name, empty for the first one; PN532 and SEGA: the port, COM5 or
//                       /dev/ttyUSB0 (COM5:38400 for another speed); PICO: empty to find the Pico's AIME port by itself
//                       (USB vendor CAFF, interface 5: SetupAPI on Windows, /sys/class/tty on Linux), or its port
// The cards: a MIFARE Classic Aime or Banapass (its access code read from block 2, bytes 6 to 15, with the Aime's or
// the Banapass's key), or a FeliCa (Amusement IC Aime, Banapass, any FeliCa: its IDm; its access code the IDm in
// decimal, as ArcServer and ARTEMiS make it). The reader is read by a thread of its own, started on the first question.
// What the card does in each game: realCard.c.

#include <stdbool.h>

#ifdef __cplusplus
extern "C"
{
#endif

    typedef enum
    {
        NFC_READER_EMULATED,
        NFC_READER_PCSC,
        NFC_READER_PN532,
        NFC_READER_SEGA,
        NFC_READER_PICO
    } NfcReaderMode;

    typedef enum
    {
        NFC_CARD_NONE,
        NFC_CARD_MIFARE,
        NFC_CARD_FELICA
    } NfcCardType;

    typedef struct
    {
        int type;                     // NFC_CARD_MIFARE or NFC_CARD_FELICA
        unsigned char uid[10];        // MIFARE: its UID (4 or 7 bytes); FeliCa: its IDm
        int uidLength;
        unsigned char idm[8], pmm[8]; // FeliCa
        unsigned char blocks[3][16];  // MIFARE: sector 0's blocks 0 to 2, when its key was known
        int blocksRead;               // 1: blocks read (Aime or Banapass key)
        int banapass;                 // the Banapass key opened it
        unsigned char access[10];     // the access code, BCD (20 digits): block 2's, else made of the ID
        unsigned serial;              // changes each time a card is put on the reader
    } NfcCard;

    // NFC_READER_EMULATED, or the real reader chosen (config's cardReader)
    NfcReaderMode nfcReaderMode(void);

    // The card on the real reader now: true and *card, false for none (or the emulated card chosen). The first call
    // starts the reader's thread: a card already on it is seen a moment later
    bool nfcReaderCard(NfcCard *card);

    // The card's access code as its 20 digits
    void nfcAccessDigits(const NfcCard *card, char out[21]);

#ifdef __cplusplus
}
#endif

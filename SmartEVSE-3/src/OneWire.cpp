/*
;	 Project:       Smart EVSE
;
;
;
; Permission is hereby granted, free of charge, to any person obtaining a copy
; of this software and associated documentation files (the "Software"), to deal
; in the Software without restriction, including without limitation the rights
; to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
; copies of the Software, and to permit persons to whom the Software is
; furnished to do so, subject to the following conditions:
;
; The above copyright notice and this permission notice shall be included in
; all copies or substantial portions of the Software.
;
; THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
; IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
; FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
; AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
; LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
; OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
; THE SOFTWARE.
*/

#include <stdio.h>
#include <stdlib.h>

unsigned char RFID[8] = {0, 0, 0, 0, 0, 0, 0, 0};
#include <string.h>
#include <Preferences.h>

#include "esp32.h"
#include "utils.h"
#include "OneWire.h"
#include "OneWireESP32.h"

#define RFIDSIZE 700

unsigned char RFIDlist[RFIDSIZE];                                               // holds up to 100 RFIDs

extern uint8_t PIN_SW_IN;
OneWire32& ds() {                                             //gpio pin, tx, rx, parasite power
    static OneWire32* ans = new OneWire32(PIN_SW_IN, 0, 1, 0);
    return *ans;
}

// ################### 1-Wire devices on the EXT connector #####################
//
// The EXT connector (hw v3.1 only) carries a 1-Wire bus that may hold several
// devices. The bus is enumerated with Search ROM (0xF0) once at startup and then
// every EXT_SCAN_INTERVAL, so devices connected later are picked up. Every device
// is addressed with Match ROM (0x55 + ROM); Skip ROM is never used, so devices
// cannot talk over each other. A device is identified by its ROM family code.
// 
// Known family codes:
//   0xC1  RFID reader. After Match ROM:
//      0x44  Read Card UID  Returns 8 bytes: 7-byte NFC UID + CRC8, or 0x00×8 if none.
//      0xBC  Buzz Confirm   Play a 3-note rising confirmation tone.
//      0xBE  Buzz Error     Play a 3-note descending error tone.
//      0xDD  Read Ident     Returns 8 bytes: "RFID" + version (1.0) + reserved + CRC8.
//      0xDE  Set NFC Power  1 data byte: bits[1:0]=drive (0-3), bits[3:2]=gain (0-3).
//
// Scanning is spread over consecutive calls of ExtBusService() - one probe per
// call - so nothing blocks the 1Hz task. The EXT bus uses its own RMT channels
// (2/3) so the reader on the SW input (channels 0/1) stays available; only one
// of the two is polled for cards.
//
// Adding a device type: extend ExtDevice with its state, add its family code to
// extProbe() and read it with extSelect() from ExtBusService().

#define EXT_FAMILY_NFC      0xC1
#define EXT_SCAN_INTERVAL   60000                             // ms between bus scans
#define EXT_PROBE_ATTEMPTS  3                                 // probes per scan (one per service call)
#define EXT_MAX_DEVICES     8                                 // devices per search
#define EXT_DEVICE_MISSES   3                                 // scans without answer before a device is dropped
#define EXT_NO_DEVICE       0xFF
#define EXT_CMD_READ_UID    0x44
#define EXT_CMD_BUZZ_OK     0xBC                              // play the confirmation tone
#define EXT_CMD_BUZZ_ERR    0xBE                              // play the error tone

extern uint8_t PIN_EXT;                                       // 0xFF when the hardware has no EXT connector

unsigned char OneWireReadCardId(void);                        // reader on the SW input (defined below)

struct ExtDevice {
    uint8_t rom[8];                                           // 64-bit ROM code, little endian
    uint8_t family;                                           // ROM family code
    uint8_t miss;                                             // consecutive scans without an answer
};

static OneWire32* extBus = nullptr;
static ExtDevice extDevices[EXT_MAX_DEVICES];
static uint8_t extDeviceCount = 0;
static uint8_t extReaderIdx = EXT_NO_DEVICE;                  // reader in extDevices[], EXT_NO_DEVICE when absent
static uint8_t extProbeLeft = 0;                              // probes left in the current scan
static uint32_t extScanDue = 0;                               // millis() when the next scan starts

// Address one device on the bus with Match ROM, so all other devices stay quiet.
// Returns false when no device answered the reset pulse.
static bool extSelect(const uint8_t rom[8]) {
    if (!extBus->reset()) return false;
    extBus->write(0x55);                                      // Match ROM
    for (uint8_t i = 0; i < 8; i++) extBus->write(rom[i]);
    return true;
}

static uint8_t extFindDevice(const uint8_t rom[8]) {
    for (uint8_t i = 0; i < extDeviceCount; i++) {
        if (memcmp(extDevices[i].rom, rom, 8) == 0) return i;
    }
    return EXT_NO_DEVICE;
}

// Drop the devices that did not answer in this probe after EXT_DEVICE_MISSES
// consecutive scans. A single missed scan must not drop a working device (the
// bus may have been busy).
static void extAgeDevices(const bool seen[], bool last_attempt) {
    uint8_t i, kept = 0, map[EXT_MAX_DEVICES], reader = EXT_NO_DEVICE;

    for (i = 0; i < extDeviceCount; i++) {
        map[i] = EXT_NO_DEVICE;
        if (!seen[i] && last_attempt && ++extDevices[i].miss >= EXT_DEVICE_MISSES) {
            _LOG_I("EXT: device family 0x%02X did not answer %u scans, dropping\n", extDevices[i].family, extDevices[i].miss);
            continue;
        }
        map[i] = kept;
        extDevices[kept++] = extDevices[i];
    }
    if (extReaderIdx != EXT_NO_DEVICE) reader = map[extReaderIdx];
    extReaderIdx = reader;
    extDeviceCount = kept;
}

// One probe: enumerate the bus and refresh the device table.
static void extProbe(void) {
    uint64_t addr[EXT_MAX_DEVICES];
    bool seen[EXT_MAX_DEVICES] = {false};
    uint8_t n, i, b, idx;

    if (!extBus) extBus = new OneWire32(PIN_EXT, 2, 3, 0);    // RMT ch 2/3, the SW bus owns 0/1

    n = extBus->search(addr, EXT_MAX_DEVICES);
    for (i = 0; i < n; i++) {
        uint8_t rom[8];
        for (b = 0; b < 8; b++) rom[b] = (uint8_t)(addr[i] >> (8 * b));

        idx = extFindDevice(rom);
        if (idx == EXT_NO_DEVICE) {
            if (extDeviceCount >= EXT_MAX_DEVICES) {
                _LOG_I("EXT: device table full, ignoring family 0x%02X\n", rom[0]);
                continue;
            }
            idx = extDeviceCount++;
            memcpy(extDevices[idx].rom, rom, 8);
            extDevices[idx].family = rom[0];
            _LOG_I("EXT 1-Wire device family 0x%02X\n", rom[0]);
        }
        extDevices[idx].miss = 0;
        seen[idx] = true;

        // The reader is identified by its ROM family code.
        if (extDevices[idx].family == EXT_FAMILY_NFC) {
            if (extReaderIdx != idx) { _LOG_I("EXT NFC reader at device %u\n", idx); }
            extReaderIdx = idx;
        }
    }

    extAgeDevices(seen, extProbeLeft == 0);                   // last attempt of this scan
}

// Called once a second. Starts a scan when one is due and performs at most one
// probe per call, so the task is never blocked.
void ExtBusService(void) {
    if (PIN_EXT == 0xFF) return;

    if ((int32_t)(millis() - extScanDue) >= 0) {              // scan due (extScanDue == 0 at boot)
        extProbeLeft = EXT_PROBE_ATTEMPTS;
        extScanDue = millis() + EXT_SCAN_INTERVAL;
    }
    if (!extProbeLeft) return;

    extProbeLeft--;
    extProbe();
}

// Card UID from the reader on the EXT connector: Match ROM plus Read Card UID.
// Without a card the reader answers 8x 0x00.
static unsigned char ExtReadCardId(void) {
    uint8_t card[8], i, any = 0;

    if (extReaderIdx == EXT_NO_DEVICE) return 0;
    if (!extSelect(extDevices[extReaderIdx].rom)) return 0;
    extBus->write(EXT_CMD_READ_UID);
    for (i = 0; i < 8; i++) {
        if (!extBus->read(card[i])) card[i] = 0;
    }

    for (i = 0; i < 7; i++) any |= card[i];
    if (!any || crc8(card, 8)) {                              // no card in the field, or CRC error
        RFID[0] = 0;
        return 0;
    }
    memcpy(RFID, card, 8);                                    // 7-byte UID + CRC8, same layout as the 7-byte SW reader
    for (i = 0; i < 7; i++) _LOG_A_NO_FUNC("%02x", RFID[i]);
    _LOG_A_NO_FUNC("\r\n");
    return 1;
}

// Send a buzzer command to the reader on the EXT connector. Readers with their
// own buzzer play it there, so the EVSE stays silent. Returns true when a reader
// on the EXT bus took the command.
bool ExtBuzzer(bool confirm) {
    if (extReaderIdx == EXT_NO_DEVICE) return false;
    if (!extSelect(extDevices[extReaderIdx].rom)) return false;
    extBus->write(confirm ? EXT_CMD_BUZZ_OK : EXT_CMD_BUZZ_ERR);
    return true;
}

// Read a card from whichever reader is connected: EXT when a reader was found
// there, otherwise the reader on the SW input.
unsigned char ReadCardId(void) {
    if (extReaderIdx != EXT_NO_DEVICE) return ExtReadCardId();
    return OneWireReadCardId();
}

// ############################# OneWire functions #############################

#if FAKE_RFID
unsigned char OneWireReadCardId(void) {
    if (!RFIDstatus && Show_RFID) { //if ready to accept new card and it is shown
        RFID[0] = 0x01; //Family Code
        RFID[1] = 0x01; //RFID id = "01 02 03 04 05 06"
        RFID[2] = 0x02;
        RFID[3] = 0x03;
        RFID[4] = 0x04;
        RFID[5] = 0x05;
        RFID[6] = 0x06;
        RFID[7] = 0xf0; //crc8 code  TODO is this ok?
        Show_RFID = 0; //this makes "showing" the RFID a one shot event
        return 1;
    }
    else
        return 0; //card is already read, no new card
}

#else //FAKE_RFID
unsigned char OneWireReadCardId(void) {
    uint8_t x;

    // Use ReadRom command (33)
    if (!ds().readRom(RFID)) {                                                    // read Family code (0x01) RFID ID (6 bytes) and crc8
        if (crc8(RFID,8)) {
            RFID[0] = 0;                                                        // CRC incorrect, clear first byte of RFID buffer
            return 0;
        } else {
            for (x=0 ; x<7 ; x++) _LOG_A_NO_FUNC("%02x",RFID[x]);
            _LOG_A_NO_FUNC("\r\n");
            return 1;
        }
    }
    return 0;
}
#endif //FAKE_RFID


// ############################## RFID functions ##############################



// Write a list of 20 RFID's to the eeprom
//
void WriteRFIDlist(void) {

    if (preferences.begin("RFIDlist", false) ) {                                // read/write
        preferences.putBytes("RFID", RFIDlist, RFIDSIZE);                       // write 700 bytes to storage
        preferences.putUChar("RFIDinit", 3);                                    // data initialized to 700byte mode
        preferences.end();
    } else {
        _LOG_A("Error opening preferences!\n");
    }
    

    _LOG_I("\nRFID list saved\n");
}


// Expand the old 6 byte UID array to a 7 byte UID array
//
void expandUIDArray(unsigned char* oldArray, unsigned char* newArray, uint16_t oldSize) {
    int oldIdx = 0;
    int newIdx = 0;

    while (oldIdx <= oldSize - 6 && newIdx <= RFIDSIZE - 7) {
        memcpy(&newArray[newIdx], &oldArray[oldIdx], 6);

        newArray[newIdx + 6] = 0xff;

        oldIdx += 6;
        newIdx += 7;
    }

    // If there's any remaining space in the new array, fill it with 0xFF
    while (newIdx < RFIDSIZE) {
        newArray[newIdx] = 0xff;
        newIdx++;
    }
}


// Read a list of 100 RFID's from preferences
//
void ReadRFIDlist(void) {
    uint8_t initialized = 0;
    unsigned char RFIDold[600];                                                 // old RFID buffer

    if (preferences.begin("RFIDlist", false) ) {                                // read/write
        initialized = preferences.getUChar("RFIDinit", 0);
        switch (initialized) {
            case 1:                                                             // we were initialized to old 120 bytes mode
                preferences.getBytes("RFID", RFIDold, 120);                     // read 120 bytes from storage
                //we are now going to convert from RFIDold 120bytes to RFIDlist 700bytes
                expandUIDArray(RFIDold, RFIDlist, 120);
                preferences.remove("RFID");
                preferences.end();
                WriteRFIDlist();
                break;
            case 0:
                preferences.end();
                DeleteAllRFID();                                                // when unitialized, delete all cardIDs
                setItemValue(MENU_RFIDREADER, 0);                               // RFID Reader Disabled
                break;
            case 2:
                preferences.getBytes("RFID", RFIDold, 600);                     // expand v2 RFIDlist to 100 card id's with 7 bytes
                //we are now going to convert from RFIDold 600bytes to RFIDlist 700bytes
                expandUIDArray(RFIDold, RFIDlist, 600);
                preferences.remove("RFID");
                preferences.end();
                WriteRFIDlist();
                break;
            case 3:                                                             // extended RFIDlist with room for 100tags of 7 bytes = 700 bytes
                preferences.getBytes("RFID", RFIDlist, RFIDSIZE);               // read 700 bytes from storage
                preferences.end();
                break;
        }

    } else {
        _LOG_A("Error opening preferences!\n") ;
    }
}

// scan for matching RFID in RFIDlist
// returns offset+7 when found, 0 when not found
uint16_t MatchRFID(void) {
    uint16_t offset = 0, r;

    do {
        if (RFID[0] == 0x01) {  // old reader 6 byte UID starts at RFID[1]
            r = memcmp(RFID + 1, RFIDlist + offset, 6);                        // compare only 6 bytes
        } else {                // new reader 7 byte UID starts ar RFID[0]
            r = memcmp(RFID, RFIDlist + offset, 7);                            // compare 7 bytes
        }
        offset += 7;
    } while (r !=0 && offset < RFIDSIZE-7);

    if (r == 0) return offset;                                                  // return offset + 7 in RFIDlist
    else return 0;
}


// Store RFID card in memory and eeprom
// returns 1 when successful
// returns 2 when already stored
// returns 0 when all slots are full.
unsigned char StoreRFID(void) {
    uint16_t offset = 0, r;
    unsigned char empty[7] = {0xff,0xff,0xff,0xff,0xff,0xff,0xff};

    // first check if the Card ID was already stored.
    if ( MatchRFID() ) return 2;                                                // already stored, that's ok.

    do {
        r = memcmp(empty, RFIDlist + offset, 7);
        offset += 7;
    } while (r !=0 && offset < RFIDSIZE);
    if (r != 0) return 0;                                                       // no more room to store RFID
    offset -= 7;
    _LOG_A("offset %u ",offset);
    if (RFID[0] == 0x01) {
        memcpy(RFIDlist + offset, RFID+1, 6);                                   // Store 6 byte UID
    } else {
        memcpy(RFIDlist + offset, RFID, 7);                                     // Store 7 byte UID
    }


    _LOG_I("\nRFIDlist:");
    for (r=0; r<RFIDSIZE; r++) _LOG_I_NO_FUNC("%02x",RFIDlist[r]);

    WriteRFIDlist();
    return 1;
}

//load and store parameter RFIDparm into global variable RFID
void LoadandStoreRFID(unsigned int *RFIDparam) {
    for (int i = 0; i < 8; i++)
        RFID[i]=RFIDparam[i];
    StoreRFID();
}

// Delete RFID card in memory and eeprom
// returns 1 when successful, 0 when RFID was not found
unsigned char DeleteRFID(void) {
    uint16_t offset = 0, r;

    offset = MatchRFID();                                                       // find RFID in list
    if (offset) {
        offset -= 7;
        for (r = 0; r < 7; r++) RFIDlist[offset + r] = 0xff;
    } else return 0;

    _LOG_A("deleted %u ",offset);
    for (r=0; r<RFIDSIZE; r++) _LOG_A_NO_FUNC("%02x",RFIDlist[r]);
    
    WriteRFIDlist();
    return 1;
}

void DeleteAllRFID(void) {
    uint16_t i;

    for (i = 0; i < RFIDSIZE; i++) RFIDlist[i] = 0xff;
    WriteRFIDlist();
    _LOG_I("All RFID cards erased!\n");
}

void CheckRFID(void) {
    uint16_t x;
    // When RFID is enabled, a OneWire RFID reader is expected on the SW input
    uint8_t RFIDReader = getItemValue(MENU_RFIDREADER);
            if (OcppMode && RFIDReader == 6) {                                      // Remote authorization via OCPP?
                // Use OCPP
                if (!RFIDstatus) {
                    if (RFID[0] == 0x01) {                                      // old 6 byte reader
                        if (RFID[5] == 0 && RFID[6] == 0) {                     // so we have 4 byte UID
                            ocppUpdateRfidReading(RFID + 1, 4); // UID starts at RFID+1; Pad / truncate UID to 4 bytes
                        } else {                                                // 7 byte UID
                            ocppUpdateRfidReading(RFID + 1, 6); // UID starts at RFID+1; Pad / truncate UID to 6 bytes for now since 7th byte is missing
                        }
                    } else {                                                    // new 7 byte reader
                        if (RFID[4] == 0 && RFID[5] == 0 && RFID[6] == 0) {     // so we have 4 byte UID
                            ocppUpdateRfidReading(RFID, 4); // UID starts at RFID; 4 byte UID
                        } else {                                                // 7 byte UID
                            ocppUpdateRfidReading(RFID, 7); // UID starts at RFID; 7 byte UID
                        }
                    }
                }
                RFIDstatus = 1;
            } else {
                // Use local whitelist

                switch (RFIDReader) {
                    case 1:                                                         // EnableAll. All learned cards accepted for locking /unlocking
                        x = MatchRFID();
                        if (x && !RFIDstatus) {
                            _LOG_A("RFID card found!\n");
                            if (AccessStatus == ON) {
                                setAccess(OFF);                                     // Access Off, Switch back to state B1/C1
                            } else setAccess(ON);

                            RFIDstatus = 1;
                        }  else if (!x) RFIDstatus = 7;                             // invalid card
                        BacklightTimer = BACKLIGHT;
                        break;
                    case 2:                                                         // EnableOne. Only the card that unlocks, can re-lock the EVSE
                        x = MatchRFID();
                        if (x && !RFIDstatus) {
                            _LOG_A("RFID card found!\n");
                            if (AccessStatus == OFF) {
                                CardOffset = x;                                     // store cardoffset from current card
                                setAccess(ON);                                      // Access On
                            } else if (CardOffset == x) {
                                setAccess(OFF);                                     // Access Off, Switch back to state B1/C1
                            }
                            RFIDstatus = 1;
                        }  else if (!x) RFIDstatus = 7;                             // invalid card
                        BacklightTimer = BACKLIGHT;
                        break;
                    case 3:                                                         // Learn Card
                        x = StoreRFID();
                        if (x == 1) {
                            _LOG_A("RFID card stored!\n");
                            RFIDstatus = 2;
                        } else if (x == 2 && !RFIDstatus) {
                            _LOG_A("RFID card was already stored!\n");
                            RFIDstatus = 4;
                        } else if (!RFIDstatus) {
                            _LOG_A("RFID storage full! Delete card first\n");
                            RFIDstatus = 6;
                        }
                        break;
                    case 4:                                                         // Delete Card
                        x = DeleteRFID();
                        if (x) {
                            _LOG_A("RFID card deleted!\n");
                            RFIDstatus = 3;
                        } else if (!RFIDstatus) {
                            _LOG_A("RFID card not in list!\n");
                            RFIDstatus = 5;
                        }
                        break;
                    default:
                        break;
                }
            }
            if (RFIDstatus <= 3)
                BuzzConfirmation();
            else
                BuzzError();
}

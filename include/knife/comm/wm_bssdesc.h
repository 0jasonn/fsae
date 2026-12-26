#ifndef KNIFE_COMM_WM_BSSDESC_H
#define KNIFE_COMM_WM_BSSDESC_H

#include "types.h"

// SDK WMGameInfo (0x80 bytes, field names from memory of the TwlSDK): what a parent broadcasts in its beacon.
typedef struct WMGameInfo {
    u16 magicNumber;       // 0x00: 1
    u8 ver;                // 0x02
    u8 platform;           // 0x03
    u32 ggid;              // 0x04: game group id
    u16 tgid;              // 0x08: changes with every session
    u8 userGameInfoLength; // 0x0a
    u8 attribute;          // 0x0b: bit 0 accepts children, bit 1 multiboot
    u16 parentMaxSize;     // 0x0c
    u16 childMaxSize;      // 0x0e
    u32 userGameInfo[28];  // 0x10: the game's own data
} WMGameInfo;

// SDK WMBssDesc (0xc0 bytes): the description of a beacon found by a scan, followed by the game info block.
typedef struct WMBssDesc {
    u16 length;            // 0x00
    u16 rssi;              // 0x02
    u8 bssid[6];           // 0x04
    u16 ssidLength;        // 0x0a
    u8 ssid[32];           // 0x0c
    u16 capaInfo;          // 0x2c
    u16 rateSetBasic;      // 0x2e
    u16 rateSetSupport;    // 0x30
    u16 beaconPeriod;      // 0x32
    u16 dtimPeriod;        // 0x34
    u16 channel;           // 0x36
    u16 cfpPeriod;         // 0x38
    u16 cfpMaxDuration;    // 0x3a
    u16 gameInfoLength;    // 0x3c
    u16 otherElementCount; // 0x3e
    WMGameInfo gameInfo;   // 0x40
} WMBssDesc;

extern "C" {
void Knife_Comm_ParentInfo_setBssDesc(void *self, const WMBssDesc *bssDesc, s32 value);
}

#endif

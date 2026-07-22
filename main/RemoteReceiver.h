#pragma once
#include <stdint.h>

// ESP-NOW receiver for Gledopto GL-RC-002WL (WizMote 13-byte protocol).
//
// Boot pairing sequence:
//   Hold the ON button on the remote while powering the ESP32.
//   The receiver scans WiFi channels 1–13 for a WizMote ON packet.
//   On success: stores sender MAC + channel to NVS,
//               blinks the first 10 LEDs fast blue for 3 seconds.
//   On timeout: uses saved NVS MAC if available, otherwise promiscuous mode.

// WizMote 13-byte packet
struct __attribute__((packed)) WizMotePacket {
    uint8_t program;   // 0x91 = ON button; 0x81 = all others
    uint8_t seq[4];    // 32-bit sequence number, LSB first
    uint8_t byte5;     // 0x20
    uint8_t button;    // button code
    uint8_t byte8;     // 0x01
    uint8_t batLevel;  // battery 0–100
    uint8_t byte10;
    uint8_t byte11;
    uint8_t byte12;
};

namespace WizButton {
    static constexpr uint8_t ON              = 1;
    static constexpr uint8_t OFF             = 2;
    static constexpr uint8_t NIGHT           = 3;    // dbl-tap: toggle solid RGBW mode
    static constexpr uint8_t BRIGHT_DOWN     = 8;    // tap: brightness- / dbl: speed /2
    static constexpr uint8_t BRIGHT_UP       = 9;    // tap: brightness+ / dbl: speed x2
    static constexpr uint8_t S1              = 16;   // tap: next scene / dbl: palette shock
    static constexpr uint8_t S2              = 17;   // mark current scene as favorite (👍)
    static constexpr uint8_t S3              = 18;   // block current scene + skip (👎)
    static constexpr uint8_t S4              = 19;   // play a saved favorite
    // "Smart button" variants sent by some Gledopto firmware versions
    static constexpr uint8_t ON_ALT          = 100;
    static constexpr uint8_t OFF_ALT         = 101;
    static constexpr uint8_t BRIGHT_UP_ALT   = 102;
    static constexpr uint8_t BRIGHT_DOWN_ALT = 103;
}

// Initialize WiFi (station mode) + ESP-NOW; run pairing scan.
// Call from app_main before generateTaskStart().
void remoteReceiverInit();

// Pop and return the next pending button code, or 0 if none.
uint8_t remoteGetButton();

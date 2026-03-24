// ============================================================
// AlcoLock v1.0 — ESP-NOW Wireless Engine Communication
// ============================================================
//
// Main ESP32-S3 communicates WIRELESSLY with the Engine ESP32
// WROOM via ESP-NOW (2.4 GHz, no router needed).
//
// This simulates the AlcoLock device talking to a real car's
// ECU over a wireless link.
//
// Protocol:
//   Packet: 3 bytes [command, checksum, sequence]
//   Commands: LOCK (0x00), UNLOCK (0x01), HEARTBEAT (0x02)
//   Checksum: command XOR 0xA5
//
// IMPORTANT: Set RECEIVER_MAC to the MAC address of your
// ESP32 WROOM. The receiver prints its MAC on boot.
//
// ============================================================
#pragma once

#include <Arduino.h>
#include "config.h"

class EngineComm {
public:
    void begin();
    void sendLock();
    void sendUnlock();
    void sendHeartbeat();
    bool isDelivered() const { return _delivered; }
    bool checkAck() { return _delivered; }

    static volatile bool _delivered;  // Public — accessed by static ESP-NOW callback

private:
    void _sendCommand(uint8_t cmd);
    uint8_t _seq = 0;
};

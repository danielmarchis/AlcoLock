// ============================================================
// AlcoLock v1.0 — ESP-NOW Engine Communication Implementation
// ============================================================
#include "engine_comm.h"
#include <esp_now.h>
#include <esp_wifi.h>
#include <WiFi.h>

volatile bool EngineComm::_delivered = false;

// ESP-NOW send callback
static void _onSendDone(const uint8_t* mac, esp_now_send_status_t status) {
    EngineComm::_delivered = (status == ESP_NOW_SEND_SUCCESS);
    if (status != ESP_NOW_SEND_SUCCESS) {
        Serial.println("[ESPNOW] Delivery FAILED");
    }
}

void EngineComm::begin()
{
    // ESP-NOW works alongside WiFi in STA mode
    // WiFi.mode(WIFI_STA) should already be set by WiFiManager

    if (esp_now_init() != ESP_OK) {
        Serial.println("[ESPNOW] Init FAILED!");
        return;
    }

    esp_now_register_send_cb(_onSendDone);

    // Add the receiver as a peer
    esp_now_peer_info_t peer = {};
    uint8_t mac[] = RECEIVER_MAC;
    memcpy(peer.peer_addr, mac, 6);
    peer.channel = 0;      // 0 = use current WiFi channel (auto)
    peer.encrypt = false;

    if (esp_now_add_peer(&peer) != ESP_OK) {
        Serial.println("[ESPNOW] Failed to add peer!");
    } else {
        Serial.println("[ESPNOW] Peer added.");
        Serial.printf("[ESPNOW] Receiver MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
                      mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
        // Print current WiFi channel — receiver MUST match this
        uint8_t primaryChan = 0;
        wifi_second_chan_t secondChan;
        esp_wifi_get_channel(&primaryChan, &secondChan);
        Serial.printf("[ESPNOW] *** WiFi channel: %d — receiver must be on same channel! ***\n", primaryChan);
    }
}

void EngineComm::sendLock()
{
    _sendCommand(CMD_ENGINE_LOCK);
    Serial.println("[ESPNOW] → ENGINE_LOCK");
}

void EngineComm::sendUnlock()
{
    _sendCommand(CMD_ENGINE_UNLOCK);
    Serial.println("[ESPNOW] → ENGINE_UNLOCK");
}

void EngineComm::sendHeartbeat()
{
    _sendCommand(CMD_HEARTBEAT);
}

void EngineComm::_sendCommand(uint8_t cmd)
{
    _delivered = false;
    uint8_t packet[3] = {
        cmd,                        // Command
        (uint8_t)(cmd ^ 0xA5),    // Checksum
        _seq++                      // Sequence number
    };
    uint8_t mac[] = RECEIVER_MAC;
    esp_now_send(mac, packet, sizeof(packet));
}

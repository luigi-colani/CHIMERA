#include "RemoteReceiver.h"
#include "DisplayTask.h"
#include "config.h"
#include "NvsStore.h"
#include "hal_time.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_now.h"
#include "esp_mac.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

static const char* TAG = "remote";

// ─── State ───────────────────────────────────────────────────────────────────
static uint8_t  paired_mac[6]    = {0};
static bool     has_paired_mac   = false;
static uint8_t  paired_channel   = 1;

// Button ring buffer (4 slots, power-of-2 for cheap masking)
static volatile uint8_t btn_buf[4] = {0};
static volatile uint8_t btn_head   = 0;
static volatile uint8_t btn_tail   = 0;

// Sequence-number deduplication
static uint32_t last_seq      = 0xFFFFFFFF;
static uint32_t last_seq_time = 0;

// Pairing-mode flag: set during channel scan, cleared after
static volatile bool   pairing_mode    = false;
static volatile bool   pairing_success = false;
static          uint8_t pairing_mac_tmp[6] = {0};

// ─── Helpers ─────────────────────────────────────────────────────────────────
static uint32_t parseSeq(const uint8_t* b) {
    return (uint32_t)b[0] | ((uint32_t)b[1] << 8)
         | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
}

static void pushButton(uint8_t btn) {
    uint8_t next = (btn_tail + 1) & 3;
    if (next != btn_head) {           // drop if full
        btn_buf[btn_tail] = btn;
        btn_tail = next;
    }
}

// ─── ESP-NOW receive callback ─────────────────────────────────────────────────
static void onReceive(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
    if (len < (int)sizeof(WizMotePacket)) return;
    const uint8_t*       mac = info->src_addr;
    const WizMotePacket* pkt = (const WizMotePacket*)data;

    if (pairing_mode) {
        // During pairing: capture the first ON button sender
        if (pkt->button == WizButton::ON || pkt->button == WizButton::ON_ALT) {
            memcpy(pairing_mac_tmp, mac, 6);
            pairing_success = true;
        }
        return;
    }

    // Normal operation: filter by paired MAC if we have one
    if (has_paired_mac) {
        if (memcmp(mac, paired_mac, 6) != 0) return;
    }

    // Sequence deduplication
    uint32_t seq = parseSeq(pkt->seq);
    uint32_t now = millis();
    if (seq == last_seq && (now - last_seq_time) < REMOTE_DEDUP_WINDOW_MS) return;
    last_seq      = seq;
    last_seq_time = now;

    pushButton(pkt->button);
}

// ─── Confirmation blink ───────────────────────────────────────────────────────
// The display task is already running and renders framebuf[disp_idx] each tick,
// so we only write pixels here — we must NOT drive the LED strip ourselves
// (that would race the display task on the RMT peripheral).
static void blinkConfirmation() {
    // Fast blue blink on first 10 LEDs for 3 seconds
    for (int tick = 0; tick < 15; tick++) {
        Rgb color = (tick & 1) ? Rgb{0, 0, 0} : Rgb{0, 0, 255};
        for (int i = 0; i < LED_COUNT; i++) {
            framebuf[disp_idx][i] = (i < 10) ? color : Rgb{0, 0, 0};
        }
        vTaskDelay(pdMS_TO_TICKS(200));
    }
    for (int i = 0; i < LED_COUNT; i++) framebuf[disp_idx][i] = Rgb{0, 0, 0};
}

// ─── Channel scan ─────────────────────────────────────────────────────────────
static bool scanChannel(uint8_t ch) {
    esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE);
    pairing_success = false;
    uint32_t t0 = millis();
    while (millis() - t0 < 600) {   // 600ms per channel
        if (pairing_success) return true;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    return false;
}

// ─── Public API ──────────────────────────────────────────────────────────────
void remoteReceiverInit() {
    esp_netif_init();
    esp_event_loop_create_default();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);
    esp_wifi_set_storage(WIFI_STORAGE_RAM);
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_start();

    if (esp_now_init() != ESP_OK) {
        ESP_LOGE(TAG, "esp_now_init failed");
        return;
    }
    esp_now_register_recv_cb(onReceive);

    // Load saved MAC + channel from NVS
    if (nvsGetBlob("rmac", paired_mac, 6)) {
        paired_channel = nvsGetU8("rchan", 1);
        has_paired_mac = true;
        ESP_LOGI(TAG, "NVS load: %02X:%02X:%02X:%02X:%02X:%02X  ch %d",
                 paired_mac[0], paired_mac[1], paired_mac[2],
                 paired_mac[3], paired_mac[4], paired_mac[5], paired_channel);
    }

    // Pairing scan: check all channels for ON button press
    pairing_mode = true;
    bool paired  = false;
    uint32_t scan_start = millis();

    ESP_LOGI(TAG, "Pairing scan (%.1fs)...", REMOTE_PAIRING_TIMEOUT_MS / 1000.0f);

    while (millis() - scan_start < REMOTE_PAIRING_TIMEOUT_MS && !paired) {
        for (uint8_t ch = 1; ch <= 13 && !paired; ch++) {
            if (scanChannel(ch)) {
                memcpy(paired_mac, (const void*)pairing_mac_tmp, 6);
                paired_channel = ch;
                has_paired_mac = true;
                paired = true;
                ESP_LOGI(TAG, "Paired on ch %d: %02X:%02X:%02X:%02X:%02X:%02X",
                         ch,
                         paired_mac[0], paired_mac[1], paired_mac[2],
                         paired_mac[3], paired_mac[4], paired_mac[5]);
                // Save MAC + channel to NVS
                nvsSetBlob("rmac", paired_mac, 6);
                nvsSetU8("rchan", paired_channel);
                ESP_LOGI(TAG, "NVS save: %02X:%02X:%02X:%02X:%02X:%02X  ch %d",
                         paired_mac[0], paired_mac[1], paired_mac[2],
                         paired_mac[3], paired_mac[4], paired_mac[5], paired_channel);
            }
        }
    }

    pairing_mode = false;

    if (paired) {
        blinkConfirmation();
    } else if (has_paired_mac) {
        // No live pairing this boot: lock the radio to the saved channel so the
        // saved remote is actually heard, and report what we're using.
        esp_wifi_set_channel(paired_channel, WIFI_SECOND_CHAN_NONE);
        ESP_LOGI(TAG, "No live pairing — using saved NVS remote: "
                 "%02X:%02X:%02X:%02X:%02X:%02X  ch %d",
                 paired_mac[0], paired_mac[1], paired_mac[2],
                 paired_mac[3], paired_mac[4], paired_mac[5], paired_channel);
    } else {
        ESP_LOGI(TAG, "No remote found — promiscuous mode.");
    }
}

uint8_t remoteGetButton() {
    if (btn_head == btn_tail) return 0;
    uint8_t btn = btn_buf[btn_head];
    btn_head = (btn_head + 1) & 3;
    return btn;
}

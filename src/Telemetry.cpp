// Telemetry-only worker on core 0: bounded connection attempts cannot authorize physical access.
// MQTT is a minimal outbound 3.1.1/QoS-0 implementation; there are no control subscriptions.
#include "Config.h"
#include "Services.h"
#include <WiFi.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

namespace {
// A one-item queue retains the newest state during outages; atomics expose status to the UI.
QueueHandle_t queue = nullptr;
std::atomic<bool> online{false};
std::atomic<bool> wifiConnected{false};
std::atomic<const char*> networkStatus{"NOT STARTED"};
WiFiClient client;
char topic[96];
// MQTT Remaining Length uses variable-length base-128 bytes before the packet body.
bool sendPacket(uint8_t header, const uint8_t* data, size_t length) {
    uint8_t prefix[5];
    size_t i = 0, n = length;
    prefix[i++] = header;
    do {
        uint8_t b = n % 128;
        n /= 128;
        prefix[i++] = b | (n ? 0x80 : 0);
    } while (n);
    return client.write(prefix, i) == i && client.write(data, length) == length;
}
// CONNECT uses a unique client ID and requires a valid successful CONNACK.
bool connectBroker() {
    networkStatus = "BROKER TCP/DNS CONNECTING";
    client.stop();
    if (!client.connect(cfg::broker, 1883, 1500)) {
        networkStatus = "BROKER TCP/DNS FAILED";
        return false;
    }
    char id[48];
    snprintf(id, sizeof(id), "sentinel-%s-%08lx", cfg::team, (unsigned long)ESP.getEfuseMac());
    uint8_t body[80] = {0, 4, 'M', 'Q', 'T', 'T', 4, 2, 0, 15};
    size_t len = strlen(id);
    body[10] = len >> 8;
    body[11] = len & 255;
    memcpy(body + 12, id, len);
    if (!sendPacket(0x10, body, 12 + len)) {
        networkStatus = "MQTT CONNECT WRITE FAILED";
        return false;
    }
    networkStatus = "WAITING FOR MQTT CONNACK";
    uint32_t start = millis();
    while (client.available() < 4 && client.connected() && millis() - start < 1500)
        vTaskDelay(pdMS_TO_TICKS(10));
    if (client.available() < 4) {
        networkStatus = "MQTT CONNACK TIMEOUT/DISCONNECT";
        return false;
    }
    uint8_t reply[4];
    if (client.read(reply, 4) != 4) {
        networkStatus = "MQTT CONNACK READ FAILED";
        return false;
    }
    bool accepted = reply[0] == 0x20 && reply[1] == 2 && reply[2] == 0 && reply[3] == 0;
    networkStatus = accepted ? "BROKER CONNECTED" : "MQTT CONNECT REJECTED/INVALID";
    return accepted;
}
// Publish only public status fields. A successful TCP write is not portal acknowledgement.
bool publish(const Snapshot& s) {
    char json[320];
    const char* status = safeStateName(s.state);
    int size = snprintf(json, sizeof(json),
                        "{\"safe_state\":\"%s\",\"tamper_alert\":%s,\"failed_attempts\":%u,"
                        "\"ambient_sensor_value\":%u,\"servo_angle\":%u,\"topic\":\"%s\"}",
                        status, s.state == State::Alarm ? "true" : "false", s.attempts, s.adc,
                        s.angle, topic);
    if (size < 0 || size >= int(sizeof(json)))
        return false;
    uint8_t body[420];
    size_t t = strlen(topic);
    body[0] = t >> 8;
    body[1] = t & 255;
    memcpy(body + 2, topic, t);
    memcpy(body + 2 + t, json, size);
    return sendPacket(0x30, body, 2 + t + size);
}
// All DNS/TCP/reconnect waits live here, away from GPIO/I2C/authentication deadlines.
void worker(void*) {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(cfg::ssid, cfg::password);
    Snapshot s{};
    bool have = false;
    uint32_t lastConnect = millis() - 5000, lastPublish = 0, lastWifi = millis();
    for (;;) {
        Snapshot incoming;
        if (xQueueReceive(queue, &incoming, pdMS_TO_TICKS(100)) == pdTRUE) {
            s = incoming;
            have = true;
            lastPublish = millis() - 2000;
        }
        uint32_t now = millis();
        wifiConnected = WiFi.status() == WL_CONNECTED;
        if (WiFi.status() != WL_CONNECTED) {
            online = false;
            networkStatus = WiFi.status() == WL_NO_SSID_AVAIL    ? "WIFI SSID NOT FOUND"
                            : WiFi.status() == WL_CONNECT_FAILED ? "WIFI CONNECTION FAILED"
                                                                 : "WIFI CONNECTING/DISCONNECTED";
            client.stop();
            if (now - lastWifi >= 10000) {
                lastWifi = now;
                WiFi.reconnect();
            }
            continue;
        }
        if (!cfg::team[0]) {
            online = false;
            networkStatus = "WIFI CONNECTED; MQTT DISABLED: MISSING TEAM";
            continue;
        }
        if (!client.connected()) {
            online = false;
            if (now - lastConnect >= 5000) {
                lastConnect = now;
                if (!connectBroker())
                    client.stop();
                else
                    lastPublish = now - 2000;
            }
        }
        // A fault may have arrived during DNS/TCP/CONNACK waits. Send the latest state.
        if (xQueueReceive(queue, &incoming, 0) == pdTRUE) {
            s = incoming;
            have = true;
            lastPublish = millis() - 2000;
        }
        now = millis();
        if (client.connected() && have && now - lastPublish >= 2000) {
            lastPublish = now;
            bool ok = publish(s);
            online = ok;
            networkStatus =
                ok ? "PUBLISH WRITTEN (QOS0; PORTAL UNVERIFIED)" : "PUBLISH WRITE FAILED";
            if (!ok)
                client.stop();
        }
        while (client.available())
            client.read();
    }
}
} // namespace
// Missing credentials/team leave local security fully usable offline.
void telemetryBegin() {
    if (!cfg::ssid[0]) {
        networkStatus = "DISABLED: MISSING WIFI/TEAM CONFIG";
        Serial.println("MQTT disabled: configure Wi-Fi and assigned team in Config.h.");
        return;
    }
    if (cfg::team[0] && (strlen(cfg::team) != 2 || cfg::team[0] < '0' || cfg::team[0] > '9' ||
                         cfg::team[1] < '0' || cfg::team[1] > '9')) {
        networkStatus = "DISABLED: TEAM MUST BE TWO DIGITS";
        Serial.println("MQTT disabled: team must be the assigned two-digit suffix.");
        return;
    }
    snprintf(topic, sizeof(topic), "techquest2026/smartsafe/team-%s/status", cfg::team);
    queue = xQueueCreate(1, sizeof(Snapshot));
    if (!queue) {
        networkStatus = "FAILED: TELEMETRY QUEUE ALLOCATION";
        Serial.println("Telemetry queue unavailable; local security remains active.");
        return;
    }
    networkStatus = "WIFI CONNECTING";
    if (queue &&
        xTaskCreatePinnedToCore(worker, "telemetry", 8192, nullptr, 1, nullptr, 0) != pdPASS) {
        vQueueDelete(queue);
        queue = nullptr;
        networkStatus = "FAILED: TELEMETRY TASK ALLOCATION";
        Serial.println("Telemetry task unavailable; local security remains active.");
    }
}
// FreeRTOS copies this POD snapshot, so no pointers to mutable control data are shared.
void telemetryUpdate(const Snapshot& s) {
    if (queue)
        xQueueOverwrite(queue, &s);
}
bool telemetryOnline() { return online.load(); }
bool telemetryWifiConnected() { return wifiConnected.load(); }
const char* telemetryStatus() { return networkStatus.load(); }

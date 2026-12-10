// Send safe status over Wi-Fi in a separate task on ESP32 core 0.
// MQTT sends status only. It does not receive unlock commands or confirm delivery.
#include "Config.h"
#include "Services.h"
#include <WiFi.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

namespace {
// Keep the latest status copy. Atomic variables let both tasks safely read network status.
QueueHandle_t queue = nullptr;
QueueHandle_t recoveryQueue = nullptr;
std::atomic<uint32_t> recoveryAck{0};
std::atomic<bool> online{false};
std::atomic<bool> wifiConnected{false};
std::atomic<const char*> networkStatus{"NOT STARTED"};
WiFiClient client;
char topic[96];
char recoveryTopic[112];
// Add the MQTT packet header and encoded message length, then send the data.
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
// Connect to the MQTT server with a unique device name and check its reply.
bool connectBroker() {
    networkStatus = "BROKER TCP/DNS CONNECTING";
    client.stop();
    if (!client.connect(cfg::broker, 1883, 1500)) {
        networkStatus = "BROKER TCP/DNS FAILED";
        return false;
    }
    // Include the team and board identity so devices use different MQTT names.
    char id[48];
    snprintf(id, sizeof(id), "sentinel-%s-%08lx", cfg::team, (unsigned long)ESP.getEfuseMac());
    // These bytes describe an MQTT connection request with a 15-second keep-alive.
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
    // Accept the connection only if the server returns the expected success reply.
    uint8_t reply[4];
    if (client.read(reply, 4) != 4) {
        networkStatus = "MQTT CONNACK READ FAILED";
        return false;
    }
    bool accepted = reply[0] == 0x20 && reply[1] == 2 && reply[2] == 0 && reply[3] == 0;
    networkStatus = accepted ? "BROKER CONNECTED" : "MQTT CONNECT REJECTED/INVALID";
    return accepted;
}
// Convert safe status to JSON and send it. A successful write does not prove portal receipt.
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
// QoS1 recovery events are independent of periodic status. Retry until PUBACK;
// the control loop retains the event in NVS until it observes this acknowledgment.
bool publishRecovery(const Snapshot& s) {
    char json[440];
    const char* recovered = safeStateName(s.state);
    int size = snprintf(json, sizeof(json),
                        "{\"safe_state\":\"%s\",\"tamper_alert\":%s,\"failed_attempts\":%u,"
                        "\"ambient_sensor_value\":%u,\"servo_angle\":%u,\"topic\":\"%s\","
                        "\"event\":\"POWER_RECOVERY\",\"event_id\":%lu,\"recovered_state\":\"%s\"}",
                        recovered, s.state == State::Alarm ? "true" : "false", s.attempts, s.adc,
                        s.angle, recoveryTopic, (unsigned long)s.recoveryId, recovered);
    if (size < 0 || size >= int(sizeof(json)))
        return false;
    uint8_t body[600];
    size_t t = strlen(recoveryTopic);
    uint16_t packetId = s.recoveryId % 65535 + 1;
    body[0] = t >> 8;
    body[1] = t;
    memcpy(body + 2, recoveryTopic, t);
    body[t + 2] = packetId >> 8;
    body[t + 3] = packetId;
    memcpy(body + t + 4, json, size);
    if (!sendPacket(0x32, body, t + 4 + size))
        return false;
    uint32_t started = millis();
    while (client.available() < 4 && client.connected() && millis() - started < 1500)
        vTaskDelay(pdMS_TO_TICKS(10));
    uint8_t ack[4];
    bool ok = client.available() >= 4 && client.read(ack, 4) == 4 && ack[0] == 0x40 &&
              ack[1] == 2 && ack[2] == uint8_t(packetId >> 8) && ack[3] == uint8_t(packetId);
    if (ok) {
        recoveryAck = s.recoveryId;
        Serial.printf("[MQTT RECOVERY] event=%lu state=%s broker PUBACK received; topic=%s\n",
                      (unsigned long)s.recoveryId, recovered, recoveryTopic);
    }
    return ok;
}
// Keep Wi-Fi connected and send updates here, away from the main safe control loop.
void worker(void*) {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(cfg::ssid, cfg::password);
    Snapshot s{};
    bool have = false;
    Snapshot recovery{};
    bool recoveryPending = false;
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
        // Wi-Fi can connect without a team, but team status cannot be published yet.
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
        Snapshot event;
        if (xQueueReceive(recoveryQueue, &event, 0) == pdTRUE &&
            event.recoveryId != recoveryAck.load()) {
            recovery = event;
            recoveryPending = true;
        }
        if (client.connected() && recoveryPending) {
            if (publishRecovery(recovery))
                recoveryPending = false;
            else {
                networkStatus = "RECOVERY PUBACK TIMEOUT/FAILED";
                online = false;
                client.stop();
            }
        }
        if (client.connected() && have && now - lastPublish >= 2000) {
            lastPublish = now;
            bool ok = publish(s);
            online = ok;
            networkStatus =
                ok ? "PUBLISH WRITTEN (QOS0; PORTAL UNVERIFIED)" : "PUBLISH WRITE FAILED";
            if (!ok)
                client.stop();
        }
        // Discard incoming bytes; this device does not process remote commands.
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
    snprintf(recoveryTopic, sizeof(recoveryTopic), "techquest2026/smartsafe/team-%s/recovery",
             cfg::team);
    queue = xQueueCreate(1, sizeof(Snapshot));
    recoveryQueue = xQueueCreate(1, sizeof(Snapshot));
    if (!queue || !recoveryQueue) {
        if (queue)
            vQueueDelete(queue);
        if (recoveryQueue)
            vQueueDelete(recoveryQueue);
        queue = recoveryQueue = nullptr;
        networkStatus = "FAILED: TELEMETRY QUEUE ALLOCATION";
        Serial.println("Telemetry queue unavailable; local security remains active.");
        return;
    }
    networkStatus = "WIFI CONNECTING";
    if (queue &&
        xTaskCreatePinnedToCore(worker, "telemetry", 8192, nullptr, 1, nullptr, 0) != pdPASS) {
        vQueueDelete(queue);
        vQueueDelete(recoveryQueue);
        queue = nullptr;
        recoveryQueue = nullptr;
        networkStatus = "FAILED: TELEMETRY TASK ALLOCATION";
        Serial.println("Telemetry task unavailable; local security remains active.");
    }
}
// Copy the newest safe status into the queue for the Wi-Fi task.
void telemetryUpdate(const Snapshot& s) {
    if (queue)
        xQueueOverwrite(queue, &s);
}
// Report whether the last status publish was written successfully.
bool telemetryOnline() { return online.load(); }
// Report Wi-Fi association separately from MQTT publishing.
bool telemetryWifiConnected() { return wifiConnected.load(); }
// Return a readable network message for diagnostics.
const char* telemetryStatus() { return networkStatus.load(); }
void telemetryRecovery(const Snapshot& s) {
    if (recoveryQueue)
        xQueueOverwrite(recoveryQueue, &s);
}
uint32_t telemetryRecoveryAcknowledged() { return recoveryAck.load(); }

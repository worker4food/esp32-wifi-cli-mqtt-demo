#include <inttypes.h>
#include <Arduino.h>
#include <WiFi.h>
#include <ESP32WifiCLI.hpp>
#include <PubSubClient.h>

constexpr u_long BAUD_RATE = 115200;
constexpr auto APP = "MQTT-Showcase";
constexpr size_t MAX_PAYLOAD_SZ = 1024;
constexpr size_t PUBLISH_INTERVAL_MS = 1000;

#define PREFIX "2bad61fe2b536f04cf24de0a057670054240383751cd023f82873a411a32675b"
#define TOPIC_LED (PREFIX "/led")
#define TOPIC_LUX (PREFIX "/lux")

constexpr size_t TOPIC_LED_LEN = strlen(TOPIC_LED);
constexpr size_t TOPIC_LUX_LEN = strlen(TOPIC_LUX);

typedef enum {
    WAIT_WIFI,
    WAIT_MQTT,
    PARTY_HARD
} app_state_t;

struct Sensor {
    uint8_t pin;
    uint16_t value;
    u_long published_at_ms;

    void loop();
};

WiFiClient net_client;
PubSubClient mqtt("broker.hivemq.com", 1883, net_client);

Sensor photo_res = {.pin = 2, .value = 0, .published_at_ms = 0};

app_state_t app_state = WAIT_WIFI;

void handle_led(const uint8_t* payload, const size_t len);

bool connect_mqtt() {
    return mqtt.connect(APP)
        && mqtt.subscribe(TOPIC_LED);
}

void setup() {
    Serial.begin(BAUD_RATE);
    neopixelWrite(LED_BUILTIN, 0, 0, 0);
    wcli.begin("wcli", APP);
    mqtt.setCallback([](char* topic, uint8_t* payload, size_t len) {
        if (strncmp(topic, TOPIC_LED, TOPIC_LED_LEN) == 0) {
            handle_led(payload, len);
        }
    });
}

void loop() {
    wcli.loop();
    mqtt.loop();
    photo_res.loop();

    if (WAIT_WIFI == app_state && WiFi.isConnected()) {
        wcli.status();
        connect_mqtt();
        app_state = WAIT_MQTT;
    }

    if (WAIT_MQTT == app_state && mqtt.connected()) {
        app_state = PARTY_HARD;
        Serial.println("MQTT status\t: OK");
    }

}

void handle_led(const uint8_t* payload, const size_t len) {
    uint8_t r, g, b;

    auto res = sscanf((const char *) payload, "%" SCNu8 "%" SCNu8 "%" SCNu8, &r, &g, &b);
    if (3 == res) {
        neopixelWrite(LED_BUILTIN, r, g, b);
    } else {
        Serial.printf("malformed LED payload:\n%.*s\n", len, payload);
    }
}

void Sensor::loop() {
    if(!mqtt.connected())
        return;

    constexpr auto templ = "{\"lx\":%4d}";
    constexpr auto max_len = strlen(templ) + 4;

    char payload[max_len] = {0};
    auto now = millis();

    if(now - published_at_ms > PUBLISH_INTERVAL_MS) {
        value = analogRead(pin);
        snprintf(payload, max_len, templ, value);
        auto ok = mqtt.publish(TOPIC_LUX, payload, strnlen(payload, max_len));
        if(ok) {
            published_at_ms = now;
        } else {
            Serial.println("publish failed");
        }
    }

}
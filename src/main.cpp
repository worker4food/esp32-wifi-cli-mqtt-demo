#include <inttypes.h>
#include <Arduino.h>
#include <WiFi.h>
#include <ESP32WifiCLI.hpp>
#include <PubSubClient.h>
#include <esp_random.h>

constexpr u_long BAUD_RATE = 115200;
constexpr auto APP = "MQTT-Showcase";
constexpr size_t PUBLISH_INTERVAL_MS = 1000;

constexpr size_t PREFIX_LEN = 16;

char g_prefix[PREFIX_LEN + 1] = {0};
char g_topic_led[PREFIX_LEN + 5] = {0};
char g_topic_lux[PREFIX_LEN + 5] = {0};
size_t g_topic_led_len = 0;

void generate_topics() {
    snprintf(g_prefix, sizeof(g_prefix), "%08" PRIx32 "%08" PRIx32, esp_random(), esp_random());
    snprintf(g_topic_led, sizeof(g_topic_led), "%s/led", g_prefix);
    snprintf(g_topic_lux, sizeof(g_topic_lux), "%s/lux", g_prefix);
    g_topic_led_len = strlen(g_topic_led);
}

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

void connect_mqtt() {
    // TODO: No caller ever retries this, and a failing subscribe goes unnoticed.
    //       For now reboot the board.
    if (mqtt.connect(APP)) {
        mqtt.subscribe(g_topic_led);
    }
}

void setup() {
    Serial.begin(BAUD_RATE);
    neopixelWrite(LED_BUILTIN, 0, 0, 0);
    generate_topics();
    wcli.begin("wcli", APP);
    mqtt.setCallback([](char* topic, uint8_t* payload, size_t len) {
        if (strncmp(topic, g_topic_led, g_topic_led_len) == 0) {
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
        Serial.printf("LED topic\t: %s\n", g_topic_led);
        Serial.printf("LUX topic\t: %s\n", g_topic_lux);
    }

    // TODO: Nothing leaves PARTY_HARD, and nothing returns to WAIT_WIFI.
    //       For now reboot the board.
}

void handle_led(const uint8_t* payload, const size_t len) {
    uint8_t r, g, b;

    // TODO: Payload is not NUL-terminated, it points into PubSubClient's buffer
    //       with exactly `len` valid bytes, so sscanf reads past it.
    auto res = sscanf((const char *) payload, "%" SCNu8 "%" SCNu8 "%" SCNu8, &r, &g, &b);
    if (3 == res) {
        neopixelWrite(LED_BUILTIN, r, g, b);
    } else {
        Serial.printf("malformed LED payload:\n%.*s\n", (int) len, payload);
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
        auto ok = mqtt.publish(g_topic_lux, payload, strnlen(payload, max_len));
        if(ok) {
            published_at_ms = now;
        } else {
            Serial.println("publish failed");
        }
    }
}

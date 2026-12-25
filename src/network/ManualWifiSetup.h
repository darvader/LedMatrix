#ifndef MANUAL_WIFI_SETUP_H
#define MANUAL_WIFI_SETUP_H

#include <Arduino.h>
#ifdef ESP8266
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#define PxMATRIX_double_buffer true
#define double_buffer
#include <PxMatrix.h>
#else
#include <WiFi.h>
#include <WebServer.h>
#include <ESP32-VirtualMatrixPanel-I2S-DMA.h>
#endif
#include <EEPROM.h>
#include <HAMQTTConfig.h>

// Optional compiled-in default network (e.g. a phone hotspot).
// Define DEFAULT_WIFI_SSID / DEFAULT_WIFI_PASSWORD in the gitignored
// WifiSecrets.h (see WifiSecrets.example.h) or via build flags.
#if __has_include("WifiSecrets.h")
#include "WifiSecrets.h"
#endif
#ifndef DEFAULT_WIFI_SSID
#define DEFAULT_WIFI_SSID ""
#endif
#ifndef DEFAULT_WIFI_PASSWORD
#define DEFAULT_WIFI_PASSWORD ""
#endif

#define MAX_WIFI_NETWORKS 5
#define NETWORK_DATA_SIZE (32 + 64 + 1) // SSID (32) + Password (64) + Active flag (1)

class ManualWifiSetup {
public:
    ManualWifiSetup(
#ifdef ESP8266
        PxMATRIX* display
#else
        VirtualMatrixPanel* display
#endif
    , uint16_t port = 80);
    bool isConfigured();
    void startSetup();
    void startConfigServer();
    void handleClient();
    bool connectToWifi();
    void saveCredentials(String ssid, String password);
    void loadCredentials(String& ssid, String& password);

    // New methods for multiple WiFi networks
    void saveNetworkCredentials(int index, String ssid, String password, bool active);
    bool loadNetworkCredentials(int index, String& ssid, String& password, bool& active);
    int getNetworkCount();
    bool deleteNetwork(int index);

    // MQTT reconnect flag (delegated to HAMQTTConfig)
    bool isMqttReconnectNeeded() const { return mqttConfig.isMqttReconnectNeeded(); }
    void clearMqttReconnectFlag() { mqttConfig.clearMqttReconnectFlag(); }

private:
#ifdef ESP8266
    PxMATRIX* display;
    ESP8266WebServer server;
#else
    VirtualMatrixPanel* display;
    WebServer server;
#endif
    HAMQTTConfig mqttConfig;
    const char* apSSID = "LedMatrix-Setup";
    const char* apPassword = ""; // Open AP
    const int eepromSSIDAddr = 3;
    const int eepromPassAddr = 35; // Assuming SSID max 32 chars
    const int eepromNetworksBaseAddr = 100; // Base address for multiple networks
    const int eepromNetworkCountAddr = 99; // Address to store network count
    const int maxSSIDLen = 32;
    const int maxPassLen = 64;
    String scannedSSIDs[20];
    int numScannedSSIDs;
    bool configMode = false; // false = setup mode (AP), true = config mode (station)

    void handleRoot();
    void handleSave();
    void handleAddNetwork();
    void handleDeleteNetwork();
    void handleApiStatus();
    void handleApiNetworks();
    void handleApiWifi();
    void handleApiDeleteWifi();
    String generateHTML();
    String jsonEscape(const String& value);
    bool hasDefaultNetwork() const;
    bool tryConnect(const String& ssid, const String& password);
};

#endif

#include <Arduino.h>
#include "RTClib.h"
#include "FS.h"
#include "SD.h"
#include "SPI.h"
#include "DatabaseManager.h"
#include "WebServerManager.h"

RTC_DS1307 rtc;
DatabaseManager dbManager;
WebServerManager* webServer;
void setup() {
    Serial.begin(115200);

    // Initialize RTC
    if (!rtc.begin()) {
        Serial.println("Couldn't find RTC");
        Serial.flush();
        while (1) delay(10);
    }

    if (!rtc.isrunning()) {
        Serial.println("RTC is NOT running, let's set the time!");
        rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }

    // Initialize Database
    if (!dbManager.initialize()) {
        Serial.println("Failed to initialize database");
        while(1) delay(10);
    }

    // Initialize WebServer
    webServer = new WebServerManager(dbManager);
    if (!webServer->initialize()) {
        Serial.println("Failed to initialize web server");
        while(1) delay(10);
    }

    Serial.println("System initialized successfully");
}

void loop() {
    // Main loop is primarily for handling ESP-NOW callbacks and web server
    // Both are handled asynchronously by their respective handlers
    delay(10);
}
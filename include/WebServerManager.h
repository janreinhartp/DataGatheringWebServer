#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <DNSServer.h>
#include <SD.h>
#include <SPI.h>
#include <ArduinoJson.h>
#include "DatabaseManager.h"

#define DNS_PORT 53
#define DOMAIN_NAME "enginetesting.com"

class WebServerManager {
public:
    WebServerManager(DatabaseManager& db);
    bool initialize();
    void handleClient();

private:
    AsyncWebServer server;
    DNSServer dnsServer;
    DatabaseManager& database;
    
    bool setupAccessPoint();
    bool setupWebServer();
    void setupWebRoutes();
    
    static DatabaseManager* staticDb;
};
#include "WebServerManager.h"

DatabaseManager* WebServerManager::staticDb = nullptr;

WebServerManager::WebServerManager(DatabaseManager& db) 
    : server(80), database(db) {
    staticDb = &db;
}

bool WebServerManager::initialize() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("\n[INIT] Starting WebServerManager initialization...");
    
    // Initialize SD Card
    Serial.println("[INIT] Initializing SD Card...");
    SPI.begin();
    if (!SD.begin(SS, SPI, 4000000)) {  // 4MHz speed
        Serial.println("[ERROR] SD Card initialization failed!");
        return false;
    }
    Serial.println("[SUCCESS] SD Card initialized");

    if (!setupAccessPoint()) {
        return false;
    }

    if (!setupWebServer()) {
        return false;
    }

    Serial.println("[SUCCESS] Initialization complete");
    return true;
}

bool WebServerManager::setupAccessPoint() {
    Serial.println("[INIT] Setting up Access Point...");
    
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    delay(1000);
    
    WiFi.mode(WIFI_AP);
    delay(100);

    if (!WiFi.softAP("ESP32-DataLogger", "password123")) {
        Serial.println("[ERROR] Failed to start AP");
        return false;
    }

    IPAddress myIP = WiFi.softAPIP();
    Serial.print("[SUCCESS] AP IP address: ");
    Serial.println(myIP);
    return true;
}

bool WebServerManager::setupWebServer() {
    Serial.println("[INIT] Setting up Web Server...");
    
    setupWebRoutes();
    server.begin();
    
    Serial.println("[SUCCESS] Web Server started");
    Serial.println("[INFO] Available endpoints:");
    Serial.println("  GET  http://192.168.4.1/ping");
    Serial.println("  POST http://192.168.4.1/api/data");
    Serial.println("  GET  http://192.168.4.1/api/data");
    Serial.println("  GET  http://192.168.4.1/api/data/latest");
    return true;
}

void WebServerManager::setupWebRoutes() {
    // CORS headers for all routes
    DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*");
    DefaultHeaders::Instance().addHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    DefaultHeaders::Instance().addHeader("Access-Control-Allow-Headers", "Content-Type");

    // Simple ping endpoint for testing
    server.on("/ping", HTTP_GET, [](AsyncWebServerRequest *request) {
        request->send(200, "text/plain", "pong");
        Serial.println("[DEBUG] Ping request handled");
    });

    // POST endpoint for receiving data
    server.on("/api/data", HTTP_POST, [](AsyncWebServerRequest *request) {
        // Request without body will be handled here
        request->send(400, "application/json", "{\"error\":\"No data provided\"}");
    },
    nullptr,
    [this](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
        Serial.printf("[DEBUG] Received POST data: %d bytes\n", len);
        
        if (len > 0) {
            // Create a buffer for the data
            char *json = (char*)malloc(len + 1);
            if (json) {
                memcpy(json, data, len);
                json[len] = '\0';
                
                // Try to parse as JSON to validate
                StaticJsonDocument<1024> doc;
                DeserializationError error = deserializeJson(doc, json);
                
                if (!error) {
                    // Save to database
                    if (database.saveData(json)) {
                        Serial.println("[DEBUG] Data saved successfully");
                        request->send(200, "application/json", "{\"status\":\"success\"}");
                    } else {
                        Serial.println("[ERROR] Failed to save data");
                        request->send(500, "application/json", "{\"error\":\"Database error\"}");
                    }
                } else {
                    Serial.println("[ERROR] Invalid JSON received");
                    request->send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
                }
                
                free(json);
            } else {
                request->send(500, "application/json", "{\"error\":\"Server memory error\"}");
            }
        }
    });

    // Get latest data
    server.on("/api/data/latest", HTTP_GET, [this](AsyncWebServerRequest *request) {
        int count = 50;  // default value
        if (request->hasParam("count")) {
            count = request->getParam("count")->value().toInt();
        }
        String jsonData = database.fetchLatest(count);
        AsyncWebServerResponse *response = request->beginResponse(200, "application/json", jsonData);
        request->send(response);
        Serial.printf("[DEBUG] Sent latest %d records\n", count);
    });

    // Get all data
    server.on("/api/data", HTTP_GET, [this](AsyncWebServerRequest *request) {
        String jsonData = database.fetchLatest(1000);  // Limit to last 1000 entries
        AsyncWebServerResponse *response = request->beginResponse(200, "application/json", jsonData);
        request->send(response);
        Serial.println("[DEBUG] Sent all data");
    });

    // Serve static files from SD card
    server.serveStatic("/", SD, "/www/").setDefaultFile("index.html");
    
    // Set content type based on file extension
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
        request->send(SD, "/www/index.html", "text/html");
        Serial.println("[DEBUG] Serving index.html");
    });

    server.on("/css/style.css", HTTP_GET, [](AsyncWebServerRequest *request) {
        request->send(SD, "/www/css/style.css", "text/css");
        Serial.println("[DEBUG] Serving style.css");
    });

    server.on("/js/chart.js", HTTP_GET, [](AsyncWebServerRequest *request) {
        request->send(SD, "/www/js/chart.js", "application/javascript");
        Serial.println("[DEBUG] Serving chart.js");
    });

    server.on("/js/main.js", HTTP_GET, [](AsyncWebServerRequest *request) {
        request->send(SD, "/www/js/main.js", "application/javascript");
        Serial.println("[DEBUG] Serving main.js");
    });

    // Not found handler
    server.onNotFound([](AsyncWebServerRequest *request) {
        Serial.printf("[DEBUG] Not found: %s\n", request->url().c_str());
        if (SD.exists("/www" + request->url())) {
            request->send(SD, "/www" + request->url());
        } else {
            request->send(404, "text/plain", "Not Found");
        }
    });

    Serial.println("[INFO] Web routes configured");

void WebServerManager::handleClient() {
    static unsigned long lastCheck = 0;
    unsigned long now = millis();
    
    // Print status every 5 seconds
    if (now - lastCheck >= 5000) {
        lastCheck = now;
        Serial.printf("[STATUS] AP: %s, Connected clients: %d\n",
                     WiFi.softAPIP().toString().c_str(),
                     WiFi.softAPgetStationNum());
    }
    
    delay(1);
}
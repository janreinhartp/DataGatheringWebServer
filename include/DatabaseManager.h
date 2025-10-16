#pragma once

#include <Arduino.h>
#include <sqlite3.h>
#include <SPI.h>
#include <FS.h>
#include <SD.h>
#include <ArduinoJson.h>
#define ARDUINOJSON_USE_DOUBLE 1  // Use double for better precision

class DatabaseManager {
public:
    DatabaseManager();
    bool initialize();
    bool saveData(const char* jsonData);
    String fetchLatest(int count);
    String fetchDateTimeFromTo(const char* datetimeFrom, const char* datetimeTo);

private:
    sqlite3* db;
    bool createTable();
    static int callback(void* data, int argc, char** argv, char** azColName);
    const char* dbPath = "/sd/sensor_data.db";
    
    // SQL statements
    const char* createTableSQL = 
        "CREATE TABLE IF NOT EXISTS sensor_data ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "dateTime TEXT NOT NULL,"
        "waterTempIn REAL,"
        "waterTempOut REAL,"
        "waterFlowRate REAL,"
        "airIntakeTemp REAL,"
        "airIntakeFlow REAL,"
        "airExhaustTemp REAL,"
        "airExhaustFlow REAL,"
        "rpm INTEGER,"
        "gasFlowRate REAL,"
        "voltage REAL,"
        "ampere REAL,"
        "loadCell REAL"
        ");";
};
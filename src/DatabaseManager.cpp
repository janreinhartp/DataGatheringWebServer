#include "DatabaseManager.h"

DatabaseManager::DatabaseManager() : db(nullptr) {}

bool DatabaseManager::initialize() {
    if (!SD.begin()) {
        Serial.println("Failed to mount SD card");
        return false;
    }

    sqlite3_initialize();

    if (sqlite3_open(dbPath, &db) != SQLITE_OK) {
        Serial.printf("Failed to open database: %s\n", sqlite3_errmsg(db));
        return false;
    }

    if (!createTable()) {
        Serial.println("Failed to create table");
        return false;
    }

    return true;
}

bool DatabaseManager::createTable() {
    char *errMsg = nullptr;
    if (sqlite3_exec(db, createTableSQL, nullptr, nullptr, &errMsg) != SQLITE_OK) {
        Serial.printf("SQL error: %s\n", errMsg);
        sqlite3_free(errMsg);
        return false;
    }
    return true;
}

bool DatabaseManager::saveData(const char* jsonData) {
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, jsonData);
    
    if (error) {
        Serial.print("deserializeJson() failed: ");
        Serial.println(error.c_str());
        return false;
    }

    const char* insertSQL = "INSERT INTO sensor_data ("
        "dateTime, waterTempIn, waterTempOut, waterFlowRate, "
        "airIntakeTemp, airIntakeFlow, airExhaustTemp, airExhaustFlow, "
        "rpm, gasFlowRate, voltage, ampere, loadCell"
        ") VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);";

    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(db, insertSQL, -1, &stmt, nullptr) != SQLITE_OK) {
        Serial.printf("Failed to prepare statement: %s\n", sqlite3_errmsg(db));
        return false;
    }

    sqlite3_bind_text(stmt, 1, doc["dateTime"] | "", -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt, 2, doc["waterTempIn"] | 0.0);
    sqlite3_bind_double(stmt, 3, doc["waterTempOut"] | 0.0);
    sqlite3_bind_double(stmt, 4, doc["waterFlowRate"] | 0.0);
    sqlite3_bind_double(stmt, 5, doc["airIntakeTemp"] | 0.0);
    sqlite3_bind_double(stmt, 6, doc["airIntakeFlow"] | 0.0);
    sqlite3_bind_double(stmt, 7, doc["airExhaustTemp"] | 0.0);
    sqlite3_bind_double(stmt, 8, doc["airExhaustFlow"] | 0.0);
    sqlite3_bind_int(stmt, 9, doc["rpm"] | 0);
    sqlite3_bind_double(stmt, 10, doc["gasFlowRate"] | 0.0);
    sqlite3_bind_double(stmt, 11, doc["voltage"] | 0.0);
    sqlite3_bind_double(stmt, 12, doc["ampere"] | 0.0);
    sqlite3_bind_double(stmt, 13, doc["loadCell"] | 0.0);

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        Serial.printf("Failed to insert data: %s\n", sqlite3_errmsg(db));
        sqlite3_finalize(stmt);
        return false;
    }

    sqlite3_finalize(stmt);
    return true;
}

int DatabaseManager::callback(void* data, int argc, char** argv, char** azColName) {
    String* result = (String*)data;
    
    if (result->length() == 0) {
        *result = "[";
    } else if (result->length() > 1) {
        *result += ",";
    }

    *result += "{";
    for (int i = 0; i < argc; i++) {
        if (i > 0) *result += ",";
        *result += "\"";
        *result += azColName[i];
        *result += "\":";
        if (argv[i]) {
            *result += "\"";
            *result += argv[i];
            *result += "\"";
        } else {
            *result += "null";
        }
    }
    *result += "}";
    
    return 0;
}

String DatabaseManager::fetchLatest(int count) {
    String result = "";
    char *errMsg = nullptr;
    char sql[128];
    snprintf(sql, sizeof(sql), 
        "SELECT * FROM sensor_data ORDER BY dateTime DESC LIMIT %d;", count);
    
    if (sqlite3_exec(db, sql, callback, &result, &errMsg) != SQLITE_OK) {
        Serial.printf("SQL error: %s\n", errMsg);
        sqlite3_free(errMsg);
        return "[]";
    }
    
    result += "]";
    return result;
}

String DatabaseManager::fetchDateTimeFromTo(const char* datetimeFrom, const char* datetimeTo) {
    String result = "";
    char *errMsg = nullptr;
    char sql[256];
    snprintf(sql, sizeof(sql), 
        "SELECT * FROM sensor_data WHERE dateTime BETWEEN '%s' AND '%s' ORDER BY dateTime;",
        datetimeFrom, datetimeTo);
    
    if (sqlite3_exec(db, sql, callback, &result, &errMsg) != SQLITE_OK) {
        Serial.printf("SQL error: %s\n", errMsg);
        sqlite3_free(errMsg);
        return "[]";
    }
    
    result += "]";
    return result;
}
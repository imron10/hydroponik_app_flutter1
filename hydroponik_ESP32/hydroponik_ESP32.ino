#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <DHT.h>

// ==================== KONFIGURASI ====================
// WiFi Credentials
const char* ssid = "NAMA_WIFI_ANDA";          // ← GANTI dengan nama WiFi Anda
const char* password = "PASSWORD_WIFI_ANDA";   // ← GANTI dengan password WiFi

// Supabase Configuration
const char* supabaseUrl = "https://nflzqgirohjaefuqynyu.supabase.co";  // ← GANTI dengan URL Supabase Anda
const char* supabaseKey = "sb_publishable_bL-hbDKkOZdVzatxNa-8Xw_mM2oCBMF";                // ← GANTI dengan Anon Key Anda
const char* supabaseTable = "sensor_data";

// Pin Configuration
#define DHT_PIN 4              // DHT22 Data Pin
#define DHT_TYPE DHT22         // DHT22 atau DHT11
#define PH_PIN 34              // pH Sensor Analog Pin
#define TDS_PIN 35             // TDS Sensor Analog Pin
#define RELAY_NUTRITION 26     // Relay Nutrition Pump
#define RELAY_PH 27            // Relay pH Pump

// Sensor Configuration
DHT dht(DHT_PIN, DHT_TYPE);

// Timing
unsigned long lastSensorRead = 0;
unsigned long lastSupabaseSync = 0;
const unsigned long SENSOR_INTERVAL = 5000;      // Baca sensor setiap 5 detik
const unsigned long SUPABASE_INTERVAL = 30000;   // Kirim ke Supabase setiap 30 detik

// Sensor Data
float temperature = 0.0;
float humidity = 0.0;
float phLevel = 0.0;
int tdsLevel = 0;

// ==================== SETUP ====================
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n=================================");
  Serial.println("  Plantify Pro ESP32 v2.1");
  Serial.println("  IoT Hydroponics System");
  Serial.println("=================================\n");
  
  // Initialize DHT Sensor
  dht.begin();
  Serial.println("[SENSOR] DHT22 initialized");
  
  // Initialize Relay Pins
  pinMode(RELAY_NUTRITION, OUTPUT);
  pinMode(RELAY_PH, OUTPUT);
  digitalWrite(RELAY_NUTRITION, HIGH);  // Relay OFF (active LOW)
  digitalWrite(RELAY_PH, HIGH);         // Relay OFF
  Serial.println("[RELAY] Pumps initialized (OFF)");
  
  // Connect to WiFi
  connectWiFi();
  
  Serial.println("\n[SYSTEM] Ready!\n");
}

// ==================== MAIN LOOP ====================
void loop() {
  unsigned long currentMillis = millis();
  
  // Baca Sensor setiap SENSOR_INTERVAL
  if (currentMillis - lastSensorRead >= SENSOR_INTERVAL) {
    lastSensorRead = currentMillis;
    readSensors();
    displaySensorData();
  }
  
  // Kirim ke Supabase setiap SUPABASE_INTERVAL
  if (currentMillis - lastSupabaseSync >= SUPABASE_INTERVAL) {
    lastSupabaseSync = currentMillis;
    sendToSupabase();
  }
  
  // Check WiFi connection
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[WIFI] Connection lost! Reconnecting...");
    connectWiFi();
  }
  
  // Check for pump control commands from Supabase
  checkPumpCommands();
  
  delay(100);
}

// ==================== WIFI CONNECTION ====================
void connectWiFi() {
  Serial.print("[WIFI] Connecting to: ");
  Serial.println(ssid);
  
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[WIFI] Connected!");
    Serial.print("[WIFI] IP Address: ");
    Serial.println(WiFi.localIP());
    Serial.print("[WIFI] Signal: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
  } else {
    Serial.println("\n[WIFI] Connection failed!");
    Serial.println("[WIFI] Retrying in 10 seconds...");
    delay(10000);
    connectWiFi();
  }
}

// ==================== READ SENSORS ====================
void readSensors() {
  // Read DHT22 (Temperature & Humidity)
  humidity = dht.readHumidity();
  temperature = dht.readTemperature();
  
  // Check if readings are valid
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("[ERROR] Failed to read DHT sensor!");
    humidity = 0.0;
    temperature = 0.0;
  }
  
  // Read pH Sensor (Analog 0-4095, konversi ke pH 0-14)
  int phRaw = analogRead(PH_PIN);
  phLevel = map(phRaw, 0, 4095, 0, 1400) / 100.0;  // Konversi ke pH (perlu kalibrasi)
  
  // Read TDS Sensor (Analog 0-4095, konversi ke PPM)
  int tdsRaw = analogRead(TDS_PIN);
  tdsLevel = map(tdsRaw, 0, 4095, 0, 2000);  // Konversi ke PPM (perlu kalibrasi)
}

// ==================== DISPLAY SENSOR DATA ====================
void displaySensorData() {
  Serial.println("\n--- Sensor Readings ---");
  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.println(" °C");
  
  Serial.print("Humidity: ");
  Serial.print(humidity);
  Serial.println(" %");
  
  Serial.print("pH Level: ");
  Serial.println(phLevel);
  
  Serial.print("TDS Level: ");
  Serial.print(tdsLevel);
  Serial.println(" ppm");
  Serial.println("----------------------\n");
}

// ==================== SEND TO SUPABASE ====================
void sendToSupabase() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[SUPABASE] WiFi not connected!");
    return;
  }
  
  HTTPClient http;
  
  // Build Supabase REST API URL
  String url = String(supabaseUrl) + "/rest/v1/" + supabaseTable;
  
  Serial.println("[SUPABASE] Sending data...");
  Serial.println("[URL] " + url);
  
  // Prepare JSON data
  StaticJsonDocument<256> doc;
  doc["temperature"] = temperature;
  doc["humidity"] = humidity;
  doc["ph_level"] = phLevel;
  doc["tds_level"] = tdsLevel;
  
  String jsonData;
  serializeJson(doc, jsonData);
  
  Serial.println("[JSON] " + jsonData);
  
  // Send HTTP POST request
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("apikey", supabaseKey);
  http.addHeader("Authorization", "Bearer " + String(supabaseKey));
  http.addHeader("Prefer", "return=representation");
  
  int httpResponseCode = http.POST(jsonData);
  
  if (httpResponseCode > 0) {
    Serial.print("[SUPABASE] Response code: ");
    Serial.println(httpResponseCode);
    
    if (httpResponseCode == 201) {
      Serial.println("[SUPABASE] ✓ Data sent successfully!");
      
      String response = http.getString();
      Serial.println("[RESPONSE] " + response);
    } else {
      Serial.println("[SUPABASE] ✗ Failed to send data");
      Serial.println("[RESPONSE] " + http.getString());
    }
  } else {
    Serial.print("[ERROR] HTTP request failed: ");
    Serial.println(http.errorToString(httpResponseCode));
  }
  
  http.end();
}

// ==================== CHECK PUMP COMMANDS ====================
void checkPumpCommands() {
  if (WiFi.status() != WL_CONNECTED) return;
  
  HTTPClient http;
  
  // Get pump states from system_config table
  String url = String(supabaseUrl) + "/rest/v1/system_config?select=config_name,config_value&config_name=in.(pump_nutrition_state,pump_ph_state)";
  
  http.begin(url);
  http.addHeader("apikey", supabaseKey);
  http.addHeader("Authorization", "Bearer " + String(supabaseKey));
  
  int httpResponseCode = http.GET();
  
  if (httpResponseCode == 200) {
    String response = http.getString();
    
    // Parse JSON response
    StaticJsonDocument<512> doc;
    DeserializationError error = deserializeJson(doc, response);
    
    if (!error) {
      for (JsonObject item : doc.as<JsonArray>()) {
        String configName = item["config_name"];
        String configValue = item["config_value"];
        
        if (configName == "pump_nutrition_state") {
          if (configValue == "on") {
            digitalWrite(RELAY_NUTRITION, LOW);  // Turn ON
            Serial.println("[PUMP] Nutrition pump ON");
          } else {
            digitalWrite(RELAY_NUTRITION, HIGH);  // Turn OFF
          }
        }
        
        if (configName == "pump_ph_state") {
          if (configValue == "on") {
            digitalWrite(RELAY_PH, LOW);  // Turn ON
            Serial.println("[PUMP] pH pump ON");
          } else {
            digitalWrite(RELAY_PH, HIGH);  // Turn OFF
          }
        }
      }
    }
  }
  
  http.end();
}
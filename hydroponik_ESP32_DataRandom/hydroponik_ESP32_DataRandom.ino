#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// ==================== KONFIGURASI ====================
// WiFi Credentials
const char* ssid = "imron";          // ← GANTI dengan nama WiFi Anda
const char* password = "imron123";   // ← GANTI dengan password WiFi

// Supabase Configuration
const char* supabaseUrl = "https://nflzqgirohjaefuqynyu.supabase.co";  // ← GANTI dengan URL Supabase Anda
const char* supabaseKey = "sb_publishable_bL-hbDKkOZdVzatxNa-8Xw_mM2oCBMF";                // ← GANTI dengan Anon Key Anda
const char* supabaseTable = "sensor_data";

// Pin Configuration (untuk relay testing)
#define RELAY_NUTRITION 26     // Relay Nutrition Pump
#define RELAY_PH 27            // Relay pH Pump

// Timing
unsigned long lastSupabaseSync = 0;
const unsigned long SUPABASE_INTERVAL = 10000;   // Kirim ke Supabase setiap 10 detik

// Sensor Data (akan di-generate random)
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
  Serial.println("  RANDOM DATA MODE (Testing)");
  Serial.println("=================================\n");
  
  // Initialize random seed
  randomSeed(analogRead(0));
  
  // Initialize Relay Pins (opsional, untuk testing pump control)
  pinMode(RELAY_NUTRITION, OUTPUT);
  pinMode(RELAY_PH, OUTPUT);
  digitalWrite(RELAY_NUTRITION, HIGH);  // Relay OFF (active LOW)
  digitalWrite(RELAY_PH, HIGH);         // Relay OFF
  Serial.println("[RELAY] Pumps initialized (OFF)");
  
  // Connect to WiFi
  connectWiFi();
  
  Serial.println("\n[SYSTEM] Ready! Generating random sensor data...\n");
}

// ==================== MAIN LOOP ====================
void loop() {
  unsigned long currentMillis = millis();
  
  // Generate random data dan kirim ke Supabase
  if (currentMillis - lastSupabaseSync >= SUPABASE_INTERVAL) {
    lastSupabaseSync = currentMillis;
    
    generateRandomSensorData();
    displaySensorData();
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
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[WIFI] ✓ Connected!");
    Serial.print("[WIFI] IP Address: ");
    Serial.println(WiFi.localIP());
    Serial.print("[WIFI] Signal: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
  } else {
    Serial.println("\n[WIFI] ✗ Connection failed!");
    Serial.println("[WIFI] Retrying in 5 seconds...");
    delay(5000);
    connectWiFi();
  }
}

// ==================== GENERATE RANDOM SENSOR DATA ====================
void generateRandomSensorData() {
  // Temperature: 20°C - 35°C (optimal untuk hidroponik: 18-30°C)
  temperature = random(200, 350) / 10.0;  // 20.0 - 35.0
  
  // Humidity: 50% - 90% (optimal: 60-80%)
  humidity = random(500, 900) / 10.0;     // 50.0 - 90.0
  
  // pH Level: 5.0 - 7.5 (optimal untuk hidroponik: 5.5-6.5)
  phLevel = random(50, 75) / 10.0;        // 5.0 - 7.5
  
  // TDS Level: 400 - 1500 PPM (optimal tergantung tanaman)
  tdsLevel = random(400, 1500);           // 400 - 1500
  
  Serial.println("[RANDOM] New sensor data generated");
}

// ==================== DISPLAY SENSOR DATA ====================
void displaySensorData() {
  Serial.println("\n╔════════════════════════════════╗");
  Serial.println("║     SENSOR READINGS (RANDOM)   ║");
  Serial.println("╠════════════════════════════════╣");
  
  Serial.print("║ Temperature: ");
  Serial.print(temperature);
  Serial.println(" °C");
  
  Serial.print("║ Humidity:    ");
  Serial.print(humidity);
  Serial.println(" %");
  
  Serial.print("║ pH Level:    ");
  Serial.println(phLevel);
  
  Serial.print("║ TDS Level:   ");
  Serial.print(tdsLevel);
  Serial.println(" ppm");
  
  Serial.println("╚════════════════════════════════╝\n");
}

// ==================== SEND TO SUPABASE ====================
void sendToSupabase() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[SUPABASE] ✗ WiFi not connected!");
    return;
  }
  
  HTTPClient http;
  
  // Build Supabase REST API URL
  String url = String(supabaseUrl) + "/rest/v1/" + supabaseTable;
  
  Serial.println("[SUPABASE] → Sending data to database...");
  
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
    Serial.print("[SUPABASE] Response: ");
    Serial.println(httpResponseCode);
    
    if (httpResponseCode == 201) {
      Serial.println("[SUPABASE] ✓ Data inserted successfully!");
      Serial.println("[INFO] Check your Flutter app for real-time updates!");
    } else if (httpResponseCode == 200) {
      Serial.println("[SUPABASE] ✓ Request successful!");
    } else {
      Serial.println("[SUPABASE] ✗ Unexpected response");
      Serial.println("[RESPONSE] " + http.getString());
    }
  } else {
    Serial.print("[ERROR] ✗ HTTP request failed: ");
    Serial.println(http.errorToString(httpResponseCode));
    Serial.println("[TIP] Check your Supabase URL and API Key!");
  }
  
  http.end();
  Serial.println("─────────────────────────────────\n");
}

// ==================== CHECK PUMP COMMANDS ====================
void checkPumpCommands() {
  static unsigned long lastCheck = 0;
  unsigned long currentMillis = millis();
  
  // Check pump commands setiap 5 detik
  if (currentMillis - lastCheck < 5000) return;
  lastCheck = currentMillis;
  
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
            Serial.println("[PUMP] ⚡ Nutrition pump ON");
          } else {
            digitalWrite(RELAY_NUTRITION, HIGH);  // Turn OFF
            Serial.println("[PUMP] ⭘ Nutrition pump OFF");
          }
        }
        
        if (configName == "pump_ph_state") {
          if (configValue == "on") {
            digitalWrite(RELAY_PH, LOW);  // Turn ON
            Serial.println("[PUMP] ⚡ pH pump ON");
          } else {
            digitalWrite(RELAY_PH, HIGH);  // Turn OFF
            Serial.println("[PUMP] ⭘ pH pump OFF");
          }
        }
      }
    }
  }
  
  http.end();
}
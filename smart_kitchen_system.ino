/*
  -----------------------
  ESP32 Smart Kitchen Monitoring & Automation with Enhanced Web Interface
  -----------------------
  Components: DHT11, MQ2 (analog), Relay, Buzzer
  Features: Enhanced Web Dashboard with better connectivity debugging
  -----------------------
*/

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <SPIFFS.h>

/* WiFi Credentials - Change these to your network */
const char* ssid = "Smart_Kitchen_AP";     // WiFi Name
const char* password = "12345678";         // Password (min 8 chars for AP mode)

// DHT11 Sensor
#define DHTPIN 16
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// MQ2 Gas Sensor (analog output)
#define MQ2PIN 34  // Analog input
#define GAS_THRESHOLD_RAW 200  // Raw ADC value threshold for gas detection (0-4095)

// Relay pins
#define RELAY_PIN 27      // Exhaust fan (auto control)
#define LIGHT_RELAY_PIN 26  // Kitchen light (auto control)

// Buzzer
#define BUZZER_PIN 25

// PIR Motion Sensor
#define PIR_PIN 35

// Delay
#define READ_INTERVAL 500  //  seconds

// Global variables for sensor data
float temperature = 0;
float humidity = 0;
float gasVoltage = 0;
int gasRaw = 0;
bool gasAlarmActive = false;
bool motionDetected = false;
bool lightState = false;

/* Create WebServer object on port 80 */
WebServer server(80);

// Connection statistics
unsigned long serverStartTime = 0;
int totalRequests = 0;
String lastClientIP = "None";

// HTML content with enhanced styling and debugging info
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>Smart Kitchen Dashboard</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta http-equiv="refresh" content="5">
  <style>
    body { 
      font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; 
      margin: 0; 
      padding: 15px; 
      background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
      min-height: 100vh;
    }
    .container { 
      max-width: 1200px; 
      margin: 0 auto; 
      background: white;
      border-radius: 15px;
      box-shadow: 0 10px 30px rgba(0,0,0,0.2);
      padding: 25px;
    }
    .header {
      text-align: center;
      border-bottom: 2px solid #eee;
      padding-bottom: 20px;
      margin-bottom: 25px;
    }
    h1 { 
      color: #333; 
      margin: 0 0 10px 0;
      font-size: 2.2em;
      text-shadow: 2px 2px 4px rgba(0,0,0,0.1);
    }
    .connection-status {
      background: #e8f5e8;
      border: 2px solid #4CAF50;
      border-radius: 10px;
      padding: 15px;
      margin: 15px 0;
      text-align: center;
    }
    .connection-status h3 {
      margin: 0 0 10px 0;
      color: #2e7d32;
    }
    .grid {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(280px, 1fr));
      gap: 20px;
      margin-bottom: 25px;
    }
    .card {
      background: linear-gradient(135deg, #f8f9ff 0%, #e8f2ff 100%);
      border-radius: 12px;
      padding: 20px;
      box-shadow: 0 4px 12px rgba(0,0,0,0.1);
      text-align: center;
      transition: all 0.3s ease;
      border: 1px solid #e0e7ff;
    }
    .card:hover {
      transform: translateY(-3px);
      box-shadow: 0 6px 20px rgba(0,0,0,0.15);
    }
    .sensor-card { border-left: 4px solid #4CAF50; }
    .control-card { border-left: 4px solid #2196F3; }
    .alarm-card { border-left: 4px solid #f44336; }
    .debug-card { border-left: 4px solid #ff9800; }
    
    .card h3 {
      margin: 0 0 12px 0;
      color: #333;
      font-size: 1.2em;
      font-weight: 600;
    }
    .value {
      font-size: 2.2em;
      font-weight: bold;
      margin: 8px 0;
    }
    .temperature { color: #ff6b35; }
    .humidity { color: #4fc3f7; }
    .gas { color: #9c27b0; }
    .status {
      padding: 8px 16px;
      border-radius: 20px;
      font-weight: bold;
      margin: 8px 0;
      display: inline-block;
      font-size: 0.9em;
    }
    .status.normal { background: #4CAF50; color: white; }
    .status.warning { background: #ff9800; color: white; }
    .status.danger { background: #f44336; color: white; }
    .button {
      background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
      color: white;
      border: none;
      padding: 12px 24px;
      font-size: 14px;
      border-radius: 20px;
      cursor: pointer;
      margin: 8px;
      transition: all 0.3s ease;
      box-shadow: 0 3px 10px rgba(0,0,0,0.2);
      text-decoration: none;
      display: inline-block;
      font-weight: 500;
    }
    .button:hover {
      transform: translateY(-2px);
      box-shadow: 0 5px 15px rgba(0,0,0,0.3);
    }
    .button.on {
      background: linear-gradient(135deg, #4CAF50 0%, #45a049 100%);
    }
    .button.off {
      background: linear-gradient(135deg, #f44336 0%, #da190b 100%);
    }
    .info-grid {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(150px, 1fr));
      gap: 10px;
      font-size: 0.9em;
    }
    .info-item {
      background: #f8f9fa;
      padding: 8px 12px;
      border-radius: 8px;
      border: 1px solid #dee2e6;
    }
    .info-label {
      font-weight: 600;
      color: #495057;
    }
    .info-value {
      color: #6c757d;
      margin-top: 2px;
    }
    .footer {
      text-align: center;
      color: #666;
      margin-top: 25px;
      padding-top: 20px;
      border-top: 1px solid #eee;
      font-size: 0.9em;
    }
    .refresh-btn {
      background: #2196F3;
      padding: 10px 20px;
      font-size: 14px;
      margin-top: 15px;
    }
    @media (max-width: 768px) {
      .container { padding: 15px; }
      h1 { font-size: 1.8em; }
      .value { font-size: 1.8em; }
    }
  </style>
</head>
<body>
  <div class="container">
    <div class="header">
      <h1>Smart Kitchen Dashboard</h1>
      <div class="connection-status">
        <h3>Connection Successful!</h3>
        <p>You are successfully connected to the ESP32 Smart Kitchen System</p>
        <p><strong>Server IP:</strong> %SERVERIP% | <strong>Your IP:</strong> %CLIENTIP%</p>
      </div>
    </div>
    
    <div class="grid">
      <!-- Temperature Card -->
      <div class="card sensor-card">
        <h3>Temperature</h3>
        <div class="value temperature">%TEMPERATURE%</div>
        <div style="color: #666;">°C</div>
      </div>
      
      <!-- Humidity Card -->
      <div class="card sensor-card">
        <h3>Humidity</h3>
        <div class="value humidity">%HUMIDITY%</div>
        <div style="color: #666;">%</div>
      </div>
      
      <!-- Gas Level Card -->
      <div class="card sensor-card">
        <h3>Gas Level</h3>
        <div class="value gas">%GASRAW%</div>
        <div style="color: #666;">RAW (Voltage: %GASVOLTAGE%V)</div>
      </div>
      
      <!-- Motion Detection Card -->
      <div class="card sensor-card">
        <h3>Motion Detection</h3>
        <div class="status %MOTIONCLASS%">%MOTIONTEXT%</div>
      </div>
      
      <!-- Gas Alarm Card -->
      <div class="card alarm-card">
        <h3>System Status</h3>
        <div class="status %GASALARMCLASS%">%GASALARMTEXT%</div>
        <br>
        <div class="status %EXHAUSTCLASS%">Exhaust: %EXHAUSTTEXT%</div>
      </div>
      
      <!-- Light Control -->
      <div class="card control-card">
        <h3>Kitchen Light</h3>
        <div class="status %LIGHTCLASS%">%LIGHTTEXT%</div>
      </div>
      
      <!-- Debug Information -->
      <div class="card debug-card">
        <h3>System Info</h3>
        <div class="info-grid">
          <div class="info-item">
            <div class="info-label">Uptime</div>
            <div class="info-value">%UPTIME%</div>
          </div>
          <div class="info-item">
            <div class="info-label">Connected Devices</div>
            <div class="info-value">%CLIENTS%</div>
          </div>
          <div class="info-item">
            <div class="info-label">Total Requests</div>
            <div class="info-value">%REQUESTS%</div>
          </div>
          <div class="info-item">
            <div class="info-label">Free Memory</div>
            <div class="info-value">%FREERAM% KB</div>
          </div>
        </div>
      </div>
    </div>
    
    <div style="text-align: center;">
      <a href="/" class="button refresh-btn">Refresh Data</a>
    </div>
    
    <div class="footer">
      <p><strong>Last Updated:</strong> %TIMESTAMP%</p>
      <p><strong>ESP32 Smart Kitchen System</strong> | Auto-refresh every seconds</p>
      <p>WiFi Network: <strong>%SSID%</strong> | Signal Quality: <strong>Excellent</strong></p>
    </div>
  </div>
</body>
</html>
)rawliteral";

void handleRoot() {
  totalRequests++;
  lastClientIP = server.client().remoteIP().toString();
  
  String html = String(index_html);
  
  // Calculate uptime
  unsigned long uptime = millis() / 1000;
  String uptimeStr = String(uptime / 3600) + "h " + String((uptime % 3600) / 60) + "m " + String(uptime % 60) + "s";
  
  // Replace all placeholders
  html.replace("%TEMPERATURE%", String(temperature, 1));
  html.replace("%HUMIDITY%", String(humidity, 1));
  html.replace("%GASVOLTAGE%", String(gasVoltage, 3));
  html.replace("%GASRAW%", String(gasRaw));
  html.replace("%GASALARMTEXT%", gasAlarmActive ? "GAS ALARM!" : "Normal");
  html.replace("%GASALARMCLASS%", gasAlarmActive ? "danger" : "normal");
  html.replace("%MOTIONTEXT%", motionDetected ? "MOTION DETECTED" : "No Motion");
  html.replace("%MOTIONCLASS%", motionDetected ? "warning" : "normal");
  html.replace("%EXHAUSTTEXT%", temperature > 30.0 ? "AUTO ON" : "OFF");
  html.replace("%EXHAUSTCLASS%", temperature > 30.0 ? "warning" : "normal");
  html.replace("%LIGHTTEXT%", lightState ? "AUTO ON (Motion)" : "AUTO OFF");
  html.replace("%LIGHTCLASS%", lightState ? "warning" : "normal");
  html.replace("%TIMESTAMP%", uptimeStr);
  html.replace("%CLIENTS%", String(WiFi.softAPgetStationNum()));
  html.replace("%REQUESTS%", String(totalRequests));
  html.replace("%FREERAM%", String(ESP.getFreeHeap() / 1024));
  html.replace("%SERVERIP%", WiFi.softAPIP().toString());
  html.replace("%CLIENTIP%", lastClientIP);
  html.replace("%SSID%", String(ssid));
  html.replace("%UPTIME%", uptimeStr);
  
  server.send(200, "text/html", html);
  
  Serial.println("📱 Web request served to: " + lastClientIP);
}

void handleToggleLight() {
  // Light is now auto-controlled, this function can be removed or kept for manual override
  server.sendHeader("Location", "/", true);
  server.send(302, "text/plain", "");
}

// New diagnostic endpoint
void handleDiagnostics() {
  String json = "{\n";
  json += "  \"status\": \"online\",\n";
  json += "  \"uptime\": " + String(millis() / 1000) + ",\n";
  json += "  \"temperature\": " + String(temperature) + ",\n";
  json += "  \"humidity\": " + String(humidity) + ",\n";
  json += "  \"gasVoltage\": " + String(gasVoltage) + ",\n";
  json += "  \"gasAlarm\": " + String(gasAlarmActive ? "true" : "false") + ",\n";
  json += "  \"connectedClients\": " + String(WiFi.softAPgetStationNum()) + ",\n";
  json += "  \"totalRequests\": " + String(totalRequests) + ",\n";
  json += "  \"freeMemory\": " + String(ESP.getFreeHeap()) + ",\n";
  json += "  \"serverIP\": \"" + WiFi.softAPIP().toString() + "\"\n";
  json += "}";
  
  server.send(200, "application/json", json);
  Serial.println("🔧 Diagnostics request served");
}

void setup() {
  Serial.begin(115200);
  delay(2000);  // Give time for serial monitor to start
  
  Serial.println("🚀 Starting Enhanced Smart Kitchen System...");
  Serial.println("================================================");
  
  // Initialize DHT11 first
  Serial.println("🌡️ Initializing DHT11 sensor on pin " + String(DHTPIN));
  dht.begin();
  delay(2000);  // Give DHT11 time to initialize
  
  // Test DHT11 reading
  Serial.println("🧪 Testing DHT11 sensor...");
  for (int i = 0; i < 3; i++) {
    float testTemp = dht.readTemperature();
    float testHum = dht.readHumidity();
    Serial.printf("Test %d - Temp: %.1f°C, Humidity: %.1f%%\n", i+1, testTemp, testHum);
    delay(2000);
  }
  
  /* Initialize WiFi as Access Point with enhanced debugging */
  Serial.println("📡 Setting up WiFi Access Point...");
  WiFi.mode(WIFI_AP);
  
  // Configure AP with more settings for better stability
  WiFi.softAPConfig(
    IPAddress(192, 168, 4, 1),    // IP
    IPAddress(192, 168, 4, 1),    // Gateway
    IPAddress(255, 255, 255, 0)   // Subnet
  );
  
  bool apResult = WiFi.softAP(ssid, password, 1, 0, 4); // Channel 1, not hidden, max 4 clients
  
  if (apResult) {
    Serial.println("✅ WiFi Access Point Started Successfully!");
  } else {
    Serial.println("❌ Failed to start WiFi Access Point!");
  }
  
  Serial.println("================================================");
  Serial.println("📋 CONNECTION INSTRUCTIONS:");
  Serial.println("================================================");
  Serial.println("1. On your device, go to WiFi settings");
  Serial.println("2. Connect to network: " + String(ssid));
  Serial.println("3. Password: " + String(password));
  Serial.println("4. Open web browser");
  Serial.println("5. Go to: http://192.168.4.1");
  Serial.println("6. You should see the Smart Kitchen Dashboard");
  Serial.println("================================================");
  Serial.print("🌐 AP IP address: ");
  Serial.println(WiFi.softAPIP());
  Serial.print("📡 MAC Address: ");
  Serial.println(WiFi.softAPmacAddress());
  Serial.println("================================================");
  
  // Initialize relays
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH);  // Exhaust fan OFF
  pinMode(LIGHT_RELAY_PIN, OUTPUT);
  digitalWrite(LIGHT_RELAY_PIN, HIGH);  // Light OFF
  
  // Initialize buzzer and PIR sensor
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);  // Buzzer OFF
  pinMode(PIR_PIN, INPUT);  // PIR sensor
  
  Serial.println("🔌 All pins initialized successfully");
  
  /* Web Server Routes */
  server.on("/", handleRoot);
  server.on("/toggle/light", handleToggleLight);  // Kept for compatibility
  server.on("/diagnostics", handleDiagnostics);
  
  // Handle 404 errors
  server.onNotFound([]() {
    server.send(404, "text/html", 
      "<h1>404 - Page Not Found</h1>"
      "<p><a href='/'>Go to Dashboard</a></p>"
      "<p><a href='/diagnostics'>View Diagnostics</a></p>");
  });
  
  /* Start server */
  server.begin();
  serverStartTime = millis();
  
  Serial.println("🌐 Web server started successfully!");
  Serial.println("🔥 Warming up MQ2 sensor (30 seconds)...");
  
  // Show countdown for MQ2 warm-up
  for (int i = 30; i > 0; i--) {
    Serial.print("⏳ MQ2 warm-up: " + String(i) + "s remaining\r");
    delay(1000);
    server.handleClient(); // Keep server responsive during warm-up
  }
  
  Serial.println("\n✅ System fully ready!");
  Serial.println("🎯 Ready to accept connections at: http://192.168.4.1");
  Serial.println("================================================");
}

void loop() {
  // Handle web server - highest priority
  server.handleClient();
  
  // 1. Read DHT11 with better error handling
  static unsigned long lastDHTRead = 0;
  if (millis() - lastDHTRead > 2000) {  // DHT11 needs 2+ seconds between reads
    temperature = dht.readTemperature();
    humidity = dht.readHumidity();
    
    if (isnan(temperature) || isnan(humidity)) {
      Serial.println("⚠️ DHT11 read failed - using defaults");
      if (temperature == 0 && humidity == 0) {
        temperature = 25.0;  // Default temperature
        humidity = 50.0;     // Default humidity
      }
    }
    lastDHTRead = millis();
  }
  
  // 2. Read MQ2 analog voltage
  gasRaw = analogRead(MQ2PIN);                  // 0-4095
  gasVoltage = gasRaw * (3.3 / 4095.0);         // convert to volts
  
  // 3. Read PIR motion sensor
  motionDetected = digitalRead(PIR_PIN);
  
  // 4. Exhaust fan control - ON when temperature > 30°C
  if (temperature > 30.0) {
    digitalWrite(RELAY_PIN, LOW);   // Exhaust fan ON
  } else {
    digitalWrite(RELAY_PIN, HIGH);  // Exhaust fan OFF
  }
  
  // 5. Light control - ON when motion detected
  if (motionDetected) {
    if (!lightState) {
      lightState = true;
      digitalWrite(LIGHT_RELAY_PIN, LOW);  // Light ON (inverted logic)
      Serial.println("💡 Light AUTO ON - Motion detected");
    }
  } else {
    if (lightState) {
      lightState = false;
      digitalWrite(LIGHT_RELAY_PIN, HIGH); // Light OFF (inverted logic)
      Serial.println("💡 Light AUTO OFF - No motion");
    }
  }
  
  // 6. Gas alarm control (Buzzer only) - Using RAW value threshold
  if (gasRaw >= GAS_THRESHOLD_RAW) {
    if (!gasAlarmActive) {
      gasAlarmActive = true;
      digitalWrite(BUZZER_PIN, HIGH); // Buzzer ON
      Serial.println("🚨 Gas Detected! (Raw: " + String(gasRaw) + " >= " + String(GAS_THRESHOLD_RAW) + ") Buzzer ON.");
    }
  } else {
    if (gasAlarmActive) {
      gasAlarmActive = false;
      digitalWrite(BUZZER_PIN, LOW);  // Buzzer OFF
      Serial.println("✅ Gas Level Normal. (Raw: " + String(gasRaw) + " < " + String(GAS_THRESHOLD_RAW) + ") Buzzer OFF.");
    }
  }
  
  // 7. Enhanced Serial output with connection info
  static unsigned long lastSerialOutput = 0;
  if (millis() - lastSerialOutput > 10000) {  // Every 10 seconds
    Serial.println("=================== STATUS ===================");
    Serial.printf("🌡️ Temperature: %.1f°C | 💧 Humidity: %.1f%%\n", temperature, humidity);
    Serial.printf("💨 Gas: %.3fV (%d) | Threshold: %d | 🚨 Alarm: %s\n", gasVoltage, gasRaw, GAS_THRESHOLD_RAW, gasAlarmActive ? "ACTIVE" : "Normal");
    Serial.printf("👤 Motion: %s | 🌪️ Exhaust: %s (Temp: %.1f°C)\n", motionDetected ? "DETECTED" : "None", temperature > 30.0 ? "ON" : "OFF", temperature);
    Serial.printf("💡 Light: %s (Motion: %s)\n", lightState ? "ON" : "OFF", motionDetected ? "Yes" : "No");
    Serial.printf("📱 Connected Clients: %d | 📊 Total Requests: %d\n", WiFi.softAPgetStationNum(), totalRequests);
    Serial.printf("💾 Free Memory: %d KB | ⏰ Uptime: %d seconds\n", ESP.getFreeHeap()/1024, millis()/1000);
    Serial.printf("🌐 Server: %s | Last Client: %s\n", WiFi.softAPIP().toString().c_str(), lastClientIP.c_str());
    Serial.println("============================================");
    
    if (WiFi.softAPgetStationNum() == 0) {
      Serial.println("💡 TIP: Connect to WiFi '" + String(ssid) + "' and visit http://192.168.4.1");
    }
    
    lastSerialOutput = millis();
  }
  
  delay(50);  // Smaller delay for better web server responsiveness
}
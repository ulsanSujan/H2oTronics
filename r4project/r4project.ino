#include <WiFiS3.h>
#include <ArduinoMqttClient.h>
#include <LiquidCrystal_I2C.h> // Correct library for I2C hardware

// --- I. Configuration & Pin Definitions ---
// REPLACE with your actual Wi-Fi credentials
char ssid[] = "U+NetE5E8"; 
char pass[] = "79A1D@83K2"; 

// ===================================================================
// !!! CLOUD MIGRATION CHANGES START HERE !!!
// 1. REPLACE with your DigitalOcean Droplet's Public IP
const char broker[] = "167.71.194.122"; // e.g., "157.245.X.X" 
int port = 1883;

// 2. NEW: MQTT AUTHENTICATION CREDENTIALS
//    REPLACE with the username and password created on the server (e.g., 'pumpuser')
const char mqtt_user[] = "pumpuser";     // Your chosen MQTT Username
const char mqtt_pass[] = "Haha1234#@"; // Your chosen MQTT Password
// ===================================================================

// Pin Definitions 
const int PUMP_RELAY_PIN = 7;   // Digital pin for the pump relay (D7)
const int TRIG_PIN       = 10;  // Ultrasonic Trigger Pin (D10)
const int ECHO_PIN       = 9;   // Ultrasonic Ultrasonic Pin (D9)

// --- LCD Library Inclusion & Configuration (I2C) ---
LiquidCrystal_I2C lcd(0x27, 16, 2); 

// --- II. Water Level Calibration & Hysteresis ---
const int MAX_FILL_DIST_CM  = 1;  // Turn pump OFF when distance is <= 4 cm (Tank is Full)
const int MIN_LEVEL_DIST_CM = 8; // Turn pump ON when distance is >= 20 cm (Tank is Empty)
const float DEPTH_RANGE_CM = (float)(MIN_LEVEL_DIST_CM - MAX_FILL_DIST_CM);

const int ACTIVE_PUMP_STATE   = LOW;  
const int INACTIVE_PUMP_STATE = HIGH; 

// --- III. Timing & MQTT Setup ---
unsigned long lastPublishTime = 0;
const long publishInterval = 5000; 

// MQTT Client Setup
WiFiClient wifiClient;
MqttClient mqttClient(wifiClient);

// Global Variables
bool masterSwitchState = false; 

// --- IV. FUNCTION PROTOTYPES ---
long measureDistance();
void updateWaterLevelPercentage(long currentDistance);
void controlPump(long currentDistance);
void onMqttMessage(int messageSize);
void connectToWifi();
void connectToMqtt();
void updateLcdDisplay(long currentDistance, bool is_pump_running); 

// --- V. Setup ---
void setup() {
  Serial.begin(9600);

  // -------- Relay Setup --------
  pinMode(PUMP_RELAY_PIN, OUTPUT);
  digitalWrite(PUMP_RELAY_PIN, INACTIVE_PUMP_STATE); 

  // -------- Ultrasonic Sensor Setup (Simple & Basic) --------
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW); 
  // ----------------------------------------------------------

  // -------- LCD Setup --------
  lcd.init();      
  lcd.backlight(); 
  lcd.clear();
  lcd.print("Smart Pump System");
  lcd.setCursor(0, 1);
  lcd.print("Connecting...");
  // ---------------------------------------

  // -------- WiFi + MQTT Setup --------
  connectToWifi(); 

  mqttClient.onMessage(onMqttMessage);
  connectToMqtt(); 

  mqttClient.subscribe("pump/control/master");
}


// --- VI. Loop ---
void loop() {
  // A. Maintain MQTT Connection
  mqttClient.poll();
  if (!mqttClient.connected()) {
    connectToMqtt();
    return;
  }

  // B. Read Sensor & Control Pump
  long currentDistance = measureDistance();
  controlPump(currentDistance);

  // C. Publish Status (Non-Blocking Timing)
  if (millis() - lastPublishTime >= publishInterval) {
    bool is_pump_running = (digitalRead(PUMP_RELAY_PIN) == ACTIVE_PUMP_STATE);
    
    // Calculate water level percentage
    long constrainedDistance = constrain(currentDistance, MAX_FILL_DIST_CM, MIN_LEVEL_DIST_CM);
    float depth_ratio = (float)(MIN_LEVEL_DIST_CM - constrainedDistance);
    float percentage_float = (depth_ratio / DEPTH_RANGE_CM) * 100.0;
    int water_level_percent = (int)constrain(percentage_float, 0, 100);

    // 1. Publish Water Level (0-100)
    mqttClient.beginMessage("water/level/status");
    mqttClient.print(water_level_percent);
    mqttClient.endMessage();

    // 2. Publish Pump Status ("ON" or "OFF")
    mqttClient.beginMessage("pump/current/status");
    mqttClient.print(is_pump_running ? "ON" : "OFF");
    mqttClient.endMessage();

    // 3. Publish Master Switch Status
    mqttClient.beginMessage("pump/master/status");
    mqttClient.print(masterSwitchState ? "ON" : "OFF");
    mqttClient.endMessage();

    // D. Update Serial Monitor (RETAINED)
    Serial.print("Level: "); Serial.print(water_level_percent);
    Serial.print(", Pump: "); Serial.print(is_pump_running ? "ON" : "OFF");
    Serial.print(", Master: "); Serial.println(masterSwitchState ? "ON" : "OFF");
    
    // E. Update LCD Display (NEW)
    updateLcdDisplay(water_level_percent, is_pump_running);

    lastPublishTime = millis();
  }

  delay(100); 
}

// --- VII. ULTRASONIC SENSOR FUNCTION (and others - retained for brevity) ---

long measureDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH);
  long distance_cm = duration / 58;

  return distance_cm;
}

void updateLcdDisplay(int water_level_percent, bool is_pump_running) {
  lcd.setCursor(0, 0);
  lcd.print("Lvl:");
  lcd.print(water_level_percent);
  lcd.print("% ");
  
  if (water_level_percent < 100) lcd.print(" ");
  if (water_level_percent < 10) lcd.print(" ");
  
  lcd.print("Pump:");
  lcd.print(is_pump_running ? "ON " : "OFF"); 

  lcd.setCursor(0, 1);
  lcd.print("Master:");
  lcd.print(masterSwitchState ? "ON " : "OFF");
  lcd.print("       "); 
}

void updateWaterLevelPercentage(long currentDistance) {
  Serial.print("Raw Distance: ");
  Serial.print(currentDistance);
  Serial.print(" cm | ");
}

void controlPump(long currentDistance) {
  int currentPumpState = digitalRead(PUMP_RELAY_PIN);

  if (!masterSwitchState) {
    if (currentPumpState == ACTIVE_PUMP_STATE) {
      digitalWrite(PUMP_RELAY_PIN, INACTIVE_PUMP_STATE);
      Serial.println("Pump OFF (Master Override)");
    }
    return;
  }

  if (currentPumpState == INACTIVE_PUMP_STATE) {
    if (currentDistance >= MIN_LEVEL_DIST_CM) {
      digitalWrite(PUMP_RELAY_PIN, ACTIVE_PUMP_STATE);
      Serial.println("Pump ON (Water Level Low)");
    }
  } else { 
    if (currentDistance <= MAX_FILL_DIST_CM) {
      digitalWrite(PUMP_RELAY_PIN, INACTIVE_PUMP_STATE);
      Serial.println("Pump OFF (Tank is Full)");
    }
  }
}

void onMqttMessage(int messageSize) {
  String topic = mqttClient.messageTopic();
  String payload = "";

  while (mqttClient.available()) {
    payload += (char)mqttClient.read();
  }

  if (topic == "pump/control/master") {
    if (payload == "ON") {
      masterSwitchState = true;
      Serial.println("MQTT: Master Switch set to ON (Auto Control)");
    } else if (payload == "OFF") {
      masterSwitchState = false;
      Serial.println("MQTT: Master Switch set to OFF (Pump Forced Off)");
    }
  }
}

void connectToWifi() {
  if (WiFi.status() == WL_NO_MODULE) {
    Serial.println("Communication with WiFi module failed!");
    while (true); 
  }

  Serial.print("Connecting to WiFi network: ");
  Serial.println(ssid);

  lcd.setCursor(0, 1);
  lcd.print("Connecting Wi-Fi..."); 

  while (WiFi.begin(ssid, pass) != WL_CONNECTED) {
    Serial.print(".");
    delay(1000);
  }

  Serial.println("\nWiFi connected.");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
  
  lcd.setCursor(0, 1);
  lcd.print("WiFi Connected    ");
}

// --- NEW: UPDATED connectToMqtt() with Authentication ---
void connectToMqtt() {
  int status = 0; 

  while (!mqttClient.connected()) {
    Serial.print("Attempting to connect to CLOUD broker: ");
    Serial.print(broker);
    Serial.print("...");
    
    lcd.setCursor(0, 1);
    lcd.print("Connecting MQTT..."); 

    // !!! NEW: SET USERNAME AND PASSWORD FOR CLOUD BROKER !!!
    mqttClient.setUsernamePassword(mqtt_user, mqtt_pass);

    status = mqttClient.connect(broker, port);

    if (status) { 
      Serial.println("connected!");
      mqttClient.subscribe("pump/control/master");
      lcd.setCursor(0, 1);
      lcd.print("System Ready!     "); 
    } else {
      Serial.print("failed, rc=");
      Serial.print(mqttClient.connectError()); // Use mqttClient.connectError() for clearer debugging
      Serial.println(". Retrying in 5 seconds");
      delay(5000); // Increased delay for cloud connection retries
    }
  }
}
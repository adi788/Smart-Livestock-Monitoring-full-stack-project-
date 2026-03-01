#include <WiFi.h>
#include <PubSubClient.h>
#include "DHT.h"

// ---------- WIFI ----------
const char* ssid = "GNXS-2.4G-614FD0";
const char* password = "BC62D2614FD0";

// ---------- MQTT ----------
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;
const char* led_topic = "livestock/led";
const char* sensor_topic = "livestock/sensors";

// ---------- PINS ----------
#define DHTPIN 15
#define DHTTYPE DHT22
#define MQ135_PIN 34
#define BUZZER_PIN 27
#define LED_PIN LED_BUILTIN

// ---------- LIMITS ----------
#define AMMONIA_LIMIT 25

// ---------- POWER (Watts) ----------
#define LED_POWER_W 0.06
#define BUZZER_POWER_W 0.5

// ---------- OBJECTS ----------
WiFiClient espClient;
PubSubClient client(espClient);
DHT dht(DHTPIN, DHTTYPE);

// ---------- STATE ----------
bool ledState = false;
bool blinkLed = false;
bool manualLedState = false;

unsigned long lastBlink = 0;
unsigned long lastPublish = 0;
unsigned long lastEnergyUpdate = 0;

float energyWh = 0.0;
String prevMessage = "";

// ---------- MQTT CALLBACK ----------
void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (int i = 0; i < length; i++) msg += (char)payload[i];

  Serial.println("MQTT Command: " + msg);

  if (msg == "ON") {
    manualLedState = true;
  }
  else if (msg == "OFF") {
    manualLedState = false;
  }
  else if (msg == "BLINK") {
    blinkLed = true;
  }
}

// ---------- WIFI ----------
void setup_wifi() {
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(300);
}

// ---------- MQTT ----------
void reconnect() {
  while (!client.connected()) {
    String clientId = "ESP32_" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      client.subscribe(led_topic);
    } else {
      delay(1500);
    }
  }
}

// ---------- SETUP ----------
void setup() {
  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(LED_PIN, HIGH);
  digitalWrite(BUZZER_PIN, LOW);

  dht.begin();
  setup_wifi();

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);

  lastEnergyUpdate = millis();
}

// ---------- LOOP ----------
void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  unsigned long now = millis();

  // ----- READ SENSORS -----
  float temperature = dht.readTemperature();
  int rawMQ = analogRead(MQ135_PIN);
  float ammonia = map(rawMQ, 0, 4095, 0, 100);

  // ----- SAFETY LOGIC (ALWAYS ACTIVE) -----
  if (ammonia > AMMONIA_LIMIT) {
    blinkLed = true;
    digitalWrite(BUZZER_PIN, HIGH);
  } else {
    blinkLed = false;
    digitalWrite(BUZZER_PIN, LOW);
    ledState = manualLedState;
  }

  // ----- BLINK LOGIC -----
  if (blinkLed && now - lastBlink >= 300) {
    lastBlink = now;
    ledState = !ledState;
  }

  digitalWrite(LED_PIN, ledState ? LOW : HIGH);

  // ----- ENERGY CALCULATION (Wh) -----
  float elapsedHours = (now - lastEnergyUpdate) / 3600000.0;
  lastEnergyUpdate = now;

  if (ledState) energyWh += LED_POWER_W * elapsedHours;
  if (digitalRead(BUZZER_PIN)) energyWh += BUZZER_POWER_W * elapsedHours;

  // ----- MQTT PUBLISH -----
  if (now - lastPublish >= 2000 && !isnan(temperature)) {
    lastPublish = now;

    String message = "{";
    message += "\"temperature\":" + String(temperature, 1) + ",";
    message += "\"ammonia\":" + String(ammonia, 0) + ",";
    message += "\"load\":70,";
    message += "\"energy\":" + String(energyWh, 4);
    message += "}";

    if (message != prevMessage) {
      client.publish(sensor_topic, message.c_str());
      prevMessage = message;
      Serial.println("Published: " + message);
    }
  }
}
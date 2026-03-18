#include <WiFi.h>
#include <PubSubClient.h>
#include "DHT.h"
#include "HX711.h"

// WIFI
const char* ssid = "GNXS-2.4G-614FD0";
const char* password = "BC62D2614FD0";

// MQTT
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;
const char* sensor_topic = "livestock/sensors";

// PINS
#define DHTPIN 15
#define DHTTYPE DHT22
#define MQ135_PIN 34
#define HOT_LED 21
#define COLD_LED 19
#define BUZZER_PIN 27

#define LOADCELL_DOUT 4
#define LOADCELL_SCK 5

#define PUMP_IN1 26
#define PUMP_IN2 25

#define AMMONIA_LIMIT 25
#define TEMP_MARGIN 0.2

WiFiClient espClient;
PubSubClient client(espClient);
DHT dht(DHTPIN, DHTTYPE);
HX711 scale;

float calibration_factor = -7050;
float roomTemp = 0;

unsigned long lastPublish = 0;

// WIFI
void setup_wifi()
{
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
    delay(300);
}

// MQTT reconnect
void reconnect()
{
  while (!client.connected())
  {
    String clientId = "ESP32_" + String(random(0xffff), HEX);

    if (client.connect(clientId.c_str()))
      break;

    delay(1500);
  }
}

// learn room temperature
void learnRoomTemp()
{
  float sum = 0;

  for (int i = 0; i < 10; i++)
  {
    sum += dht.readTemperature();
    delay(1000);
  }

  roomTemp = sum / 10.0;
}

// SETUP
void setup()
{
  Serial.begin(115200);

  pinMode(HOT_LED, OUTPUT);
  pinMode(COLD_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  pinMode(PUMP_IN1, OUTPUT);
  pinMode(PUMP_IN2, OUTPUT);

  dht.begin();

  scale.begin(LOADCELL_DOUT, LOADCELL_SCK);
  scale.set_scale(calibration_factor);
  scale.tare();

  setup_wifi();

  client.setServer(mqtt_server, mqtt_port);

  learnRoomTemp();
}

// LOOP
void loop()
{
  if (!client.connected())
    reconnect();

  client.loop();

  float temperature = dht.readTemperature();

  int rawMQ = analogRead(MQ135_PIN);
  float ammonia = map(rawMQ, 0, 4095, 0, 100);

  float weight = scale.get_units(10);

  // RESET LEDs
  digitalWrite(HOT_LED, LOW);
  digitalWrite(COLD_LED, LOW);

  // TEMP CONTROL
  if (temperature > roomTemp + TEMP_MARGIN)
    digitalWrite(COLD_LED, HIGH);

  else if (temperature < roomTemp - TEMP_MARGIN)
    digitalWrite(HOT_LED, HIGH);

  // AMMONIA CONTROL
  bool pumpState = false;

  if (ammonia > AMMONIA_LIMIT)
  {
    digitalWrite(PUMP_IN1, LOW);
    digitalWrite(PUMP_IN2, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);
    pumpState = true;
  }
  else
  {
    digitalWrite(PUMP_IN1, LOW);
    digitalWrite(PUMP_IN2, LOW);
    digitalWrite(BUZZER_PIN, LOW);
  }

  // MQTT SEND
  if (millis() - lastPublish > 2000)
  {
    lastPublish = millis();

    String message = "{";
    message += "\"temperature\":" + String(temperature,1) + ",";
    message += "\"ammonia\":" + String(ammonia,0) + ",";
    message += "\"load\":" + String(weight,2) + ",";
    message += "\"hot_led\":" + String(digitalRead(HOT_LED)) + ",";
    message += "\"cold_led\":" + String(digitalRead(COLD_LED)) + ",";
    message += "\"pump\":" + String(pumpState ? 1 : 0);
    message += "}";

    client.publish(sensor_topic, message.c_str());

    Serial.println(message);
  }
}

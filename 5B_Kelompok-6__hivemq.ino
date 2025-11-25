#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include "DHT.h"

#define DHTPIN 5
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

const char* ssid = "Kelompok6";
const char* password = "12345678";

const char* mqttServer = "33a1038a80bf40b68ffcfd46dce90109.s1.eu.hivemq.cloud";
const int mqttPort = 8883;
const char* mqttUser = "hivemq.webclient.1763969815734";
const char* mqttPass = "OiHP@Z4?Du,1%gCvy3k6";

WiFiClientSecure espClient;
PubSubClient client(espClient);

void connectWiFi() {
  Serial.print("Connecting to WiFi..");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");
}

void connectMQTT() {
  espClient.setInsecure();
  client.setServer(mqttServer, mqttPort);

  while (!client.connected()) {
    Serial.println("Connecting to MQTT...");
    if (client.connect("ESP32Client", mqttUser, mqttPass)) {
      Serial.println("Connected to HiveMQ!");
    } else {
      Serial.print("Failed. State: ");
      Serial.println(client.state());
      delay(2000);
    }
  }
}

bool readDHT(float &temperature, float &humidity) {
  const int maxRetries = 5;
  int attempt = 0;
  while (attempt < maxRetries) {
    temperature = dht.readTemperature();
    humidity = dht.readHumidity();
    if (!isnan(temperature) && !isnan(humidity)) {
      return true;
    }
    attempt++;
    Serial.println("Failed to read sensor, retrying...");
    delay(2000);
  }
  return false;
}

void setup() {
  Serial.begin(9600);
  dht.begin();

  connectWiFi();
  connectMQTT();
}

void loop() {
  if (!client.connected()) {
    connectMQTT();
  }
  client.loop();

  float temperature, humidity;
  if (readDHT(temperature, humidity)) {
    String tempStr = String(temperature);
    String humStr = String(humidity);

    client.publish("esp32/dht/temperature", tempStr.c_str());
    client.publish("esp32/dht/humidity", humStr.c_str());

    Serial.print("Temp: ");
    Serial.print(tempStr);
    Serial.print(" | Hum: ");
    Serial.println(humStr);
  } else {
    Serial.println("Failed to read sensor after retries!");
  }

  delay(5000);
}

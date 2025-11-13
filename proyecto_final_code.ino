/**
 * Proyecto: Estación de Monitoreo Ambiental
 */

//  LIBRERIAS
#include <WiFi.h>
#include <PubSubClient.h>
#include "DHT.h"

// DECLARACIÓN DE FUNCIONES
#ifdef __cplusplus
extern "C" { uint8_t temprature_sens_read(); }
#endif

// CONFIGURACIÓN DE RED
const char* ssid = "iPhone de Santiago";
const char* password = "Cnrt2025.";

// CONFIGURACIÓN DE THINGSPEAK
const char* mqttServer = "mqtt3.thingspeak.com";
const int mqttPort = 1883;

// DATOS DE AUTENTICACIÓN
const char* channelID = "3159106";
const char* clientID = "MBolGSEiGjQjGT0WFRs5KAw";
const char* mqttUserName = "MBolGSEiGjQjGT0WFRs5KAw";
const char* mqttPassword = "eZMblF3aWdXmJYeZHWn3vFfB";

// CONFIGURACIÓN DE PINES
#define LED_PIN 2
#define DHT_PIN 4
#define MQ135_PIN 34
#define UV_PIN 35
#define DHTTYPE DHT22
DHT dht(DHT_PIN, DHTTYPE);

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

// CONTROL DE TIEMPOS
const long intervalSend = 60000;
unsigned long previousMillisSend = 0;

// SETUP
void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  Serial.println("\n\n--- INICIANDO ESTACIÓN (MODO MQTT) ---");
  
  setupWiFi();
  mqttClient.setServer(mqttServer, mqttPort);

  analogSetPinAttenuation(UV_PIN, ADC_11db);
  analogSetPinAttenuation(MQ135_PIN, ADC_11db);
  dht.begin();
}

// LOOP
void loop() {
  if (!mqttClient.connected()) {
    reconnectMQTT();
  }
  mqttClient.loop(); // Mantener la conexión MQTT viva

  unsigned long currentMillis = millis();
  if (currentMillis - previousMillisSend >= intervalSend) {
    previousMillisSend = currentMillis;
    collectAndSendDataMQTT();
  }
}

// FUNCIONES MQTT Y DE RED

void setupWiFi() {
  Serial.print("Conectando a WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConectado!");
}

void reconnectMQTT() {
  while (!mqttClient.connected()) {
    Serial.print("Intentando conexión MQTT...");
    if (mqttClient.connect(clientID, mqttUserName, mqttPassword)) {
      Serial.println("conectado!");
    } else {
      Serial.print("falló, rc=");
      Serial.print(mqttClient.state());
      Serial.println(" reintentando en 5 segundos");
      delay(5000);
    }
  }
}

void collectAndSendDataMQTT() {

  // Recolectar TODOS los datos
  Serial.println("\nRecolectando todos los datos...");
  float temp = dht.readTemperature();
  float humidity = dht.readHumidity();
  int airQuality = analogRead(MQ135_PIN);
  float uvVoltage = analogRead(UV_PIN) * (3.3 / 4095.0);
  float uvIndex = uvVoltage / 0.1;
  float ramUsedPct = (float)(ESP.getHeapSize() - ESP.getFreeHeap()) / ESP.getHeapSize() * 100.0;
  int cpuFreq = ESP.getCpuFreqMHz();
  float chipTemp = (temprature_sens_read() - 32) / 1.8;
  unsigned long uptimeS = millis() / 1000;

  if (isnan(temp) || isnan(humidity)) {
    Serial.println("[ERROR] DHT22 no responde. Envío cancelado.");
    return;
  }

  // Construir el string de datos para ThingSpeak
  String data = "field1=" + String(temp, 2) +
                "&field2=" + String(humidity, 2) +
                "&field3=" + String(uvIndex, 2) +
                "&field4=" + String(airQuality) +
                "&field5=" + String(ramUsedPct, 1) +
                "&field6=" + String(cpuFreq) +
                "&field7=" + String(chipTemp, 2) +
                "&field8=" + String(uptimeS);
  
  // Construir el topic (la "dirección" a la que publicamos)
  String topic = "channels/" + String(channelID) + "/publish";

  Serial.println("Publicando en el topic de MQTT: " + topic);
  Serial.println("Datos: " + data);

  // Publicar los datos
  if (mqttClient.publish(topic.c_str(), data.c_str())) {
    Serial.println("Publicación MQTT exitosa.");
    blinkStatusLED();
  } else {
    Serial.println("Fallo en la publicación MQTT.");
  }
}

// FUNCIÓN AUXILIAR
void blinkStatusLED() {
  digitalWrite(LED_PIN, HIGH); delay(50);
  digitalWrite(LED_PIN, LOW);  delay(50);
  digitalWrite(LED_PIN, HIGH); delay(50);
  digitalWrite(LED_PIN, LOW);
}
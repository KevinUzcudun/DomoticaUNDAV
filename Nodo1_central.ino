#include <esp_now.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <WebServer.h>
#include "index.h"

// --- CONFIGURACIÓN DE RED Y TELEGRAM ---
const char* ssid = "RedWiFi";
const char* password = "ClaveRedWiFi";

#define BOT_TOKEN "TokenBotTelegram"
#define CHAT_ID "idChatTelegram"

WiFiClientSecure secured_client;
UniversalTelegramBot bot(BOT_TOKEN, secured_client);

// Definición de Pines (Nodo 1)
#define RELAY1_PIN 23
#define RELAY2_PIN 19
#define RELAY3_PIN 18
#define RELAY4_PIN 5

#define DHTPIN 4
#define DHTTYPE DHT22

#define TRIG_PIN 13
#define ECHO_PIN 12

#define PIR_PIN 14
#define LDR_PIN 34
#define UMBRAL_LUZ_OSCURO 1600

DHT dht(DHTPIN, DHTTYPE);
WebServer server(80);

const unsigned long TIEMPO_RETENCION_LUZ = 10000;
unsigned long tiempoApagadoRele1 = 0;

// Variables compartidas entre núcleos (Core 0: Telegram / Core 1: Web y Sensores)
volatile float tempActual = 0.0;
volatile float humActual = 0.0;
volatile bool enviarAlertaGas = false;
volatile bool enviarAlertaUltrasonico = false;
volatile float distanciaAlerta = 0.0;

typedef struct __attribute__((packed)) struct_mensaje {
  bool alertaGas;
  int valorGas;
} struct_mensaje;

struct_mensaje datosNodo2;
bool alertaGasEnviada = false;

void OnDataRecv(const esp_now_recv_info *info, const uint8_t *incomingData, int len) {
  if (len == sizeof(struct_mensaje)) {
    memcpy(&datosNodo2, incomingData, sizeof(datosNodo2));
  }
}

String keyboardJson = "[[\"/rele2_on\", \"/rele2_off\"],"
                      "[\"/rele3_on\", \"/rele3_off\"],"
                      "[\"/rele4_on\", \"/rele4_off\"],"
                      "[\"/estado\"]]";

void handleNewMessages(int numNewMessages) {
  for (int i = 0; i < numNewMessages; i++) {
    String chat_id = String(bot.messages[i].chat_id);
    String text = bot.messages[i].text;

    if (text == "/rele2_on") {
      digitalWrite(RELAY2_PIN, LOW);
      bot.sendMessage(CHAT_ID, "Relé 2 Encendido 💡", "");
    }
    else if (text == "/rele2_off") {
      digitalWrite(RELAY2_PIN, HIGH);
      bot.sendMessage(CHAT_ID, "Relé 2 Apagado 🌑", "");
    }
    else if (text == "/rele3_on") {
      digitalWrite(RELAY3_PIN, LOW);
      bot.sendMessage(CHAT_ID, "Relé 3 Encendido 💡", "");
    }
    else if (text == "/rele3_off") {
      digitalWrite(RELAY3_PIN, HIGH);
      bot.sendMessage(CHAT_ID, "Relé 3 Apagado 🌑", "");
    }
    else if (text == "/rele4_on") {
      digitalWrite(RELAY4_PIN, LOW);
      bot.sendMessage(CHAT_ID, "Relé 4 Encendido 💡", "");
    }
    else if (text == "/rele4_off") {
      digitalWrite(RELAY4_PIN, HIGH);
      bot.sendMessage(CHAT_ID, "Relé 4 Apagado 🌑", "");
    }
    else if (text == "/estado") {
      String estadoMsg = "📊 Estado del Sistema:\n";
      estadoMsg += "Temp: " + String(tempActual) + "°C\n";
      estadoMsg += "Humedad: " + String(humActual) + "%\n";
      estadoMsg += "Gas (MQ2): " + String(datosNodo2.valorGas) +
                   (datosNodo2.valorGas < 500 ? " (NORMAL)\n" : (datosNodo2.valorGas < 1500 ? " (MODERADO)\n" : " (ALERTA)\n"));
      estadoMsg += "Rele 2: " + String(digitalRead(RELAY2_PIN) == LOW ? "Encendido.\n" : "Apagado.\n");
      estadoMsg += "Rele 3: " + String(digitalRead(RELAY3_PIN) == LOW ? "Encendido.\n" : "Apagado.\n");
      estadoMsg += "Rele 4: " + String(digitalRead(RELAY4_PIN) == LOW ? "Encendido." : "Apagado.");
      bot.sendMessage(CHAT_ID, estadoMsg, "");
    }
    else {
      bot.sendMessageWithReplyKeyboard(chat_id, "Selecciona una opción:", "", keyboardJson, true);
    }
  }
}

// --- TAREA DEDICADA PARA TELEGRAM EN EL NÚCLEO 0 (RESPUESTA INMEDIATA) ---
void tareaTelegram(void *pvParameters) {
  for (;;) {
    if (WiFi.status() == WL_CONNECTED) {
      if (enviarAlertaGas) {
        enviarAlertaGas = false;
        bot.sendMessage(CHAT_ID, "⚠️ ¡ALERTA! El sensor MQ-2 detectó gas o humo en el Nodo 2. Valor: " + String(datosNodo2.valorGas), "");
      }

      if (enviarAlertaUltrasonico) {
        enviarAlertaUltrasonico = false;
        bot.sendMessage(CHAT_ID, "🚨 ¡Aviso! Objeto fuera del rango de 0-10 cm. Distancia medida: " + String(distanciaAlerta) + " cm", "");
      }

      int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
      if (numNewMessages > 0) {
        handleNewMessages(numNewMessages);
      }
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

float medirDistancia() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duracion = pulseIn(ECHO_PIN, HIGH, 30000);
  return (duracion * 0.0343) / 2.0;
}

void handleRoot() {
  server.send(200, "text/html", index_html);
}

void handleData() {
  String json = "{";
  json += "\"temp\":" + String(tempActual) + ",";
  json += "\"hum\":" + String(humActual) + ",";
  json += "\"mq2\":" + String(datosNodo2.valorGas) + ",";
  json += "\"r2\":" + String(digitalRead(RELAY2_PIN) == LOW ? "true" : "false") + ",";
  json += "\"r3\":" + String(digitalRead(RELAY3_PIN) == LOW ? "true" : "false") + ",";
  json += "\"r4\":" + String(digitalRead(RELAY4_PIN) == LOW ? "true" : "false");
  json += "}";

  server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
  server.send(200, "application/json", json);
}

void handleRelay() {
  if (server.hasArg("id") && server.hasArg("state")) {
    int id = server.arg("id").toInt();
    bool state = (server.arg("state").toInt() == 1);

    if (id == 2) digitalWrite(RELAY2_PIN, state ? LOW : HIGH);
    if (id == 3) digitalWrite(RELAY3_PIN, state ? LOW : HIGH);
    if (id == 4) digitalWrite(RELAY4_PIN, state ? LOW : HIGH);
  }
  server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
  server.send(200, "text/plain", "OK");
}

void setup() {
  Serial.begin(115200);

  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);
  pinMode(RELAY3_PIN, OUTPUT);
  pinMode(RELAY4_PIN, OUTPUT);

  digitalWrite(RELAY1_PIN, HIGH);
  digitalWrite(RELAY2_PIN, HIGH);
  digitalWrite(RELAY3_PIN, HIGH);
  digitalWrite(RELAY4_PIN, HIGH);

  pinMode(PIR_PIN, INPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  dht.begin();

  WiFi.mode(WIFI_AP_STA);
  WiFi.begin(ssid, password);
  secured_client.setCACert(TELEGRAM_CERTIFICATE_ROOT);
  bot.longPoll = 1; // Mantiene el socket abierto 1s para recibir comandos sin retardo

  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
  }

  // Única impresión en consola al iniciar
  Serial.print("IP Web: ");
  Serial.println(WiFi.localIP());
  Serial.print("Canal WiFi: ");
  Serial.println(WiFi.channel());

  if (esp_now_init() != ESP_OK) {
    return;
  }
  esp_now_register_recv_cb(OnDataRecv);

  server.on("/", handleRoot);
  server.on("/api/data", handleData);
  server.on("/api/relay", handleRelay);
  server.begin();

  xTaskCreatePinnedToCore(
    tareaTelegram,
    "TareaTelegram",
    8192,
    NULL,
    1,
    NULL,
    0
  );
}

unsigned long tiempoUltimaRevisionSensores = 0;
bool ultrasonicoAvisoEnviado = false;

void loop() {
  server.handleClient();

  // 1. Lógica local Relé 1 (Luz + PIR con retención)
  int nivelLuz = analogRead(LDR_PIN);
  int movimiento = digitalRead(PIR_PIN);

  if (nivelLuz < UMBRAL_LUZ_OSCURO && movimiento == HIGH) {
    tiempoApagadoRele1 = millis() + TIEMPO_RETENCION_LUZ;
  }
  if (millis() < tiempoApagadoRele1) {
    digitalWrite(RELAY1_PIN, LOW);
  } else {
    digitalWrite(RELAY1_PIN, HIGH);
  }

  // 2. Activar bandera de alerta de gas (la envía el Core 0)
  if (datosNodo2.alertaGas && !alertaGasEnviada) {
    enviarAlertaGas = true;
    alertaGasEnviada = true;
  } else if (!datosNodo2.alertaGas) {
    alertaGasEnviada = false;
  }

  // 3. Revisar DHT22 y Ultrasónico cada 3 segundos
  if (millis() - tiempoUltimaRevisionSensores > 3000) {
    tiempoUltimaRevisionSensores = millis();

    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) {
      tempActual = t;
      humActual = h;
    }

    float dist = medirDistancia();

    if ((dist > 10.0 || (dist > 0.0 && dist < 0.5)) && !ultrasonicoAvisoEnviado) {
      distanciaAlerta = dist;
      enviarAlertaUltrasonico = true;
      ultrasonicoAvisoEnviado = true;
    } else if (dist >= 0.5 && dist <= 10.0) {
      ultrasonicoAvisoEnviado = false;
    }
  }

  delay(20);
}

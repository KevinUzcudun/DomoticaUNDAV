#include <esp_now.h>
#include <WiFi.h>
#include <esp_wifi.h>

#define MQ2_PIN 35
#define BUZZER_PIN 25
#define UMBRAL_GAS 1500 

// Pines de los LEDs
#define LED_VERDE 14
#define LED_AMARILLO 27
#define LED_ROJO 26

uint8_t macNodo1[] = {0x04, 0xb2, 0x47, 0x05, 0xa5, 0xf8}; // MAC del Nodo 1

typedef struct __attribute__((packed)) struct_mensaje {
  bool alertaGas;
  int valorGas;
} struct_mensaje;

struct_mensaje miData;
esp_now_peer_info_t peerInfo;

unsigned long tiempoUltimoEnvio = 0;
const unsigned long INTERVALO_ENVIO = 200;

volatile bool entregaExitosa = false;
int fallosConsecutivos = 0;

// Callback que confirma si el Nodo 1 recibió el paquete en el canal actual
void OnDataSent(const wifi_tx_info_t *info, esp_now_send_status_t status) {
  if (status == ESP_NOW_SEND_SUCCESS) {
    entregaExitosa = true;
    fallosConsecutivos = 0;
  } else {
    entregaExitosa = false;
    fallosConsecutivos++;
  }
}

// Barre los canales 1 al 13 hasta encontrar en cuál está escuchando el Nodo 1
void sincronizarCanalNodo1() {
  for (int canal = 1; canal <= 13; canal++) {
    esp_wifi_set_channel(canal, WIFI_SECOND_CHAN_NONE);
    peerInfo.channel = canal;
    esp_now_mod_peer(&peerInfo);

    entregaExitosa = false;
    esp_now_send(macNodo1, (uint8_t *)&miData, sizeof(miData));
    delay(40); // Espera la confirmación (ACK) del Nodo 1

    if (entregaExitosa) {
      fallosConsecutivos = 0;
      Serial.print("Sincronizado con Nodo 1 en canal WiFi: ");
      Serial.println(canal);
      return;
    }
  }
}

void setup() {
  Serial.begin(115200);
  
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  pinMode(LED_VERDE, OUTPUT);
  pinMode(LED_AMARILLO, OUTPUT);
  pinMode(LED_ROJO, OUTPUT);
  
  digitalWrite(LED_VERDE, LOW);
  analogWrite(LED_AMARILLO, 0);
  digitalWrite(LED_ROJO, LOW);
  
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  if (esp_now_init() != ESP_OK) {
    Serial.println("Error iniciando ESP-NOW");
    return;
  }

  esp_now_register_send_cb(OnDataSent);

  memcpy(peerInfo.peer_addr, macNodo1, 6);
  peerInfo.channel = 1;  
  peerInfo.encrypt = false;
  
  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Error al agregar Peer");
    return;
  }

  miData.alertaGas = false;
  miData.valorGas = 0;

  // Busca automáticamente el canal del Nodo 1 al arrancar
  sincronizarCanalNodo1();
}

void loop() {
  int sumaLecturas = 0;
  for (int i = 0; i < 5; i++) {
    sumaLecturas += analogRead(MQ2_PIN);
    delayMicroseconds(500);
  }
  int lecturaGas = sumaLecturas / 5;
  
  if (lecturaGas < 500) {
    digitalWrite(LED_VERDE, HIGH);
    analogWrite(LED_AMARILLO, 0);
    digitalWrite(LED_ROJO, LOW);
    digitalWrite(BUZZER_PIN, LOW);
    miData.alertaGas = false;
  } else if (lecturaGas >= 500 && lecturaGas <= UMBRAL_GAS) {
    digitalWrite(LED_VERDE, LOW);
    int brilloAmarillo = map(lecturaGas, 500, UMBRAL_GAS, 20, 255);
    analogWrite(LED_AMARILLO, brilloAmarillo);
    digitalWrite(LED_ROJO, LOW);
    digitalWrite(BUZZER_PIN, LOW);
    miData.alertaGas = false;
  } else {
    digitalWrite(LED_VERDE, LOW);
    analogWrite(LED_AMARILLO, 0);
    digitalWrite(LED_ROJO, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);
    miData.alertaGas = true;
  }
  
  miData.valorGas = lecturaGas;

  if (millis() - tiempoUltimoEnvio >= INTERVALO_ENVIO) {
    tiempoUltimoEnvio = millis();

    // Si fallan 5 envíos seguidos (ej. el Nodo 1 cambió de canal), re-sincroniza solo
    if (fallosConsecutivos >= 5) {
      sincronizarCanalNodo1();
    } else {
      esp_now_send(macNodo1, (uint8_t *)&miData, sizeof(miData));
    }
  }
}

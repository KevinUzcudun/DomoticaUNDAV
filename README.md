# 🏠 DomoticaUNDAV — Sistema Domótico Distribuido con ESP32

![Platform](https://img.shields.io/badge/Platform-ESP32-blue?logo=espressif)
![Protocol](https://img.shields.io/badge/Protocol-ESP--NOW%20%7C%20HTTP%20%7C%20HTTPS-orange)
![OS](https://img.shields.io/badge/RTOS-FreeRTOS%20Dual--Core-green)
![License](https://img.shields.io/badge/License-MIT-lightgrey)

Sistema de automatización, monitoreo ambiental y seguridad residencial desarrollado sobre dos microcontroladores **ESP32** interconectados de forma inalámbrica mediante **ESP-NOW**. Combina control local autónomo, una **interfaz web embebida** en tiempo real y un **bot de Telegram** ejecutándose en paralelo mediante **FreeRTOS**.

> Proyecto desarrollado para la asignatura **Arquitectura y Elaboración de Datos II** — Ingeniería en Informática, **Universidad Nacional de Avellaneda (UNDAV)**.

---

## 📐 Arquitectura del Sistema

El sistema divide la carga de procesamiento entre dos nodos especializados:

<p align="center">
  <img src="assets/arquitectura_sistema.svg" alt="Diagrama de Arquitectura del Sistema Domótico" width="100%">
</p>

* **Nodo 1 (`Nodo1_central`):** Actúa como unidad central en modo `WIFI_AP_STA`. Utiliza arquitectura **Dual-Core con FreeRTOS**:
  * **Core 0:** Ejecuta de forma dedicada la tarea del bot de Telegram (`longPoll = 1s`), garantizando respuesta inmediata a comandos y envío instantáneo de alertas sin bloquear el servidor web.
  * **Core 1:** Gestiona el servidor HTTP local (puerto `80`), la API REST en formato JSON, la lectura de sensores ambientales/seguridad y la lógica autónoma de iluminación.
* **Nodo 2 (`Nodo2_Gas_ESPNOW`):** Nodo remoto dedicado a la detección de gases inflamables y humo mediante un sensor **MQ-2**. Envía telemetría cada `200 ms` al Nodo 1 por **ESP-NOW** e incorpora una rutina de **auto-sincronización de canal Wi-Fi (canales 1 al 13)** para reconectarse automáticamente si el router del Nodo 1 cambia de canal.

---

## ✨ Características Principales

* **Iluminación Autónoma Inteligente (Relé 1):** Activa automáticamente la luminaria durante **10 segundos** únicamente cuando se detecta movimiento (**PIR HC-SR501**) y el nivel de luz ambiental está por debajo del umbral configurado (**LDR < 1600**).
* **Detección de Gas en 3 Niveles (MQ-2):** Señalización visual progresiva mediante LED verde, LED amarillo con intensidad proporcional por **PWM**, LED rojo y alarma acústica con buzzer.
* **Monitoreo de Perímetro / Proximidad (HC-SR04):** Supervisa objetos dentro de una ventana segura de `0.5 cm` a `10.0 cm` y dispara una notificación push en Telegram si el objeto sale de rango.
* **Dashboard Web Embebido (`index.h`):** Alojado directamente en la memoria flash (`PROGMEM`) del ESP32. Muestra temperatura y humedad en vivo, un gráfico dinámico de concentración de gas con **Chart.js** y control de los relés 2, 3 y 4 con protección anti-rebote en la interfaz.
* **Bot de Telegram Interactivo:** Permite consultar el estado completo del hogar y conmutar cargas de forma remota desde cualquier red.

<p align="center">
  <img src="assets/estados_mq2.svg" alt="Estados del Sensor de Gas MQ-2" width="100%">
</p>

---

## 🔌 Hardware y Mapa de Pines (GPIO)

### Nodo 1 — Unidad Central (`Nodo1_central`)

| Componente | Función | Pin ESP32 | Notas Técnicas |
| :--- | :--- | :---: | :--- |
| **DHT22** | Temperatura y Humedad | `GPIO 4` | Lectura cada 3 segundos |
| **HC-SR04 (TRIG)** | Sensor Ultrasónico (Disparo) | `GPIO 13` | Salida digital |
| **HC-SR04 (ECHO)** | Sensor Ultrasónico (Eco) | `GPIO 12` | Timeout `30 ms` |
| **HC-SR501 (PIR)** | Detector de Movimiento | `GPIO 14` | Entrada digital |
| **Sensor LDR** | Nivel de Iluminación Ambiental | `GPIO 34` | Entrada ADC (`Umbral < 1600`) |
| **Módulo Relé — Canal 1** | Luz Automática (PIR + LDR) | `GPIO 23` | Lógica activa en bajo (`LOW`), retención `10s` |
| **Módulo Relé — Canal 2** | Carga Controlada 2 | `GPIO 19` | Control vía Web y Telegram |
| **Módulo Relé — Canal 3** | Carga Controlada 3 | `GPIO 18` | Control vía Web y Telegram |
| **Módulo Relé — Canal 4** | Carga Controlada 4 | `GPIO 5` | Control vía Web y Telegram |

### Nodo 2 — Sensor Remoto de Gas (`Nodo2_Gas_ESPNOW`)

| Componente | Función | Pin ESP32 | Notas Técnicas |
| :--- | :--- | :---: | :--- |
| **Sensor MQ-2** | Detección de Gas / Humo | `GPIO 35` | Entrada ADC (promedio de 5 muestras) |
| **LED Verde** | Indicador Estado Normal | `GPIO 14` | `Lectura < 500` |
| **LED Amarillo** | Indicador Nivel Moderado | `GPIO 27` | Salida PWM (`500` a `1500`) |
| **LED Rojo** | Indicador Alerta Crítica | `GPIO 26` | `Lectura > 1500` |
| **Buzzer Activo** | Alarma Sonora Local | `GPIO 25` | Se activa junto con el LED Rojo |

---

## 🤖 Comandos del Bot de Telegram

Al enviar cualquier mensaje al bot, se despliega un teclado personalizado (`ReplyKeyboard`) con las siguientes acciones:

| Comando | Acción |
| :--- | :--- |
| `/estado` | Devuelve Temperatura (°C), Humedad (%), valor y nivel del sensor MQ-2 y estado actual de los Relés 2, 3 y 4. |
| `/rele2_on` / `/rele2_off` | Enciende o apaga el **Relé 2**. |
| `/rele3_on` / `/rele3_off` | Enciende o apaga el **Relé 3**. |
| `/rele4_on` / `/rele4_off` | Enciende o apaga el **Relé 4**. |

---

## 🌐 Endpoints de la API Local (Nodo 1)

El servidor web integrado expone los siguientes endpoints HTTP en la IP asignada al Nodo 1:

* `GET /` — Sirve la interfaz web principal (`index_html` desde `PROGMEM`).
* `GET /api/data` — Devuelve un JSON con las lecturas actuales y el estado de los relés:
  ```json
  {
    "temp": 24.5,
    "hum": 58.0,
    "mq2": 320,
    "r2": true,
    "r3": false,
    "r4": false
  }
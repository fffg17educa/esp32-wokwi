# Montaje base Wokwi ESP32-S3 - 2.º GM Instalaciones domóticas

Proyecto base para simular un sistema domótico básico en **Wokwi** con placa **ESP32-S3-DevKitC-1** (`board-esp32-s3-devkitc-1`).

## Conexiones (Pines GPIO)

| Periférico | Componente Wokwi | Pin ESP32-S3 | Función |
| :--- | :--- | :--- | :--- |
| Sensor de movimiento PIR | `wokwi-pir-motion-sensor` (`pir1`) | **GPIO 4** | Entrada digital (`INPUT`) |
| Contacto / Boya (pulsador) | `wokwi-pushbutton` (`btn1`) | **GPIO 5** | Entrada con resistencia interna (`INPUT_PULLUP`) |
| Módulo de relé | `wokwi-relay-module` (`relay1`) | **GPIO 15** | Salida digital (`OUTPUT`) |
| Microservomotor | `wokwi-servo` (`servo1`) | **GPIO 17** | Salida PWM nativa LEDC (50 Hz, 14 bits) |

## Funcionamiento

- **PIR + Relé**: al detectar movimiento en `GPIO 4`, activa el relé (`GPIO 15`) durante **8 segundos** mediante `millis()` (sin bloqueos).
- **Contacto / Boya + Servomotor**:
  - Circuito **abierto** (`HIGH` por pull-up) → servomotor a **180°**.
  - Circuito **cerrado** (`LOW` a GND) → servomotor a **0°** (con antirrebote de `50 ms`).
- **Monitor serie**: envía mensajes de estado a **`115200` baudios** en cada cambio de entrada o salida.

## Compilación y simulación en Wokwi

1. Compilar el firmware para ESP32-S3 con `arduino-cli`:
   ```bash
   arduino-cli compile --fqbn esp32:esp32:esp32s3 --output-dir build sketch
   ```
2. Iniciar la simulación en VS Code con la extensión **Wokwi Simulator** (`wokwi.toml` apunta a `build/sketch.ino.bin` y `build/sketch.ino.elf`).

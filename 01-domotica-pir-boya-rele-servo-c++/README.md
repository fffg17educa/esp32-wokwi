# 01 - Domótica básica: PIR, Contacto/Boya, Relé y Servomotor

Práctica base de **2.º GM de Instalaciones domóticas** sobre placa **ESP32-S3-DevKitC-1** (`board-esp32-s3-devkitc-1`).

## Conexiones (Pines GPIO)

| Periférico | Componente Wokwi | Pin ESP32-S3 | Modo / Señal |
| :--- | :--- | :--- | :--- |
| Sensor PIR | `wokwi-pir-motion-sensor` (`pir1`) | **GPIO 4** | Entrada digital (`INPUT`) |
| Contacto / Boya | `wokwi-pushbutton` (`btn1`) | **GPIO 5** | Entrada con pull-up (`INPUT_PULLUP`) |
| Módulo de relé | `wokwi-relay-module` (`relay1`) | **GPIO 15** | Salida digital (`OUTPUT`) |
| Microservomotor | `wokwi-servo` (`servo1`) | **GPIO 17** | Salida PWM nativa LEDC (50 Hz, 14 bits) |

## Resumen de funcionamiento

- **PIR + Relé**: al detectar movimiento en `GPIO 4`, activa el relé (`GPIO 15`) durante **8 segundos** mediante `millis()` sin bloqueos.
- **Contacto / Boya + Servo**: abierto (`HIGH`) coloca el servomotor a **180°**; cerrado (`LOW` a GND) lo devuelve a **0°** (antirrebote de `50 ms`).
- **Monitor serie**: informa de cada cambio de entrada o salida a **`115200` baudios**.

## Compilación y simulación

Desde esta carpeta (`01-domotica-pir-boya-rele-servo-c++/`):

```bash
arduino-cli compile --fqbn esp32:esp32:esp32s3 --output-dir build sketch
```

`wokwi.toml` apunta a `build/sketch.ino.bin` y `build/sketch.ino.elf` para ejecutar la simulación directamente en Wokwi.

## Licencia

Publicado por fffg17educa bajo licencia Creative Commons Atribución-NoComercial-CompartirIgual 4.0 Internacional (CC BY-NC-SA 4.0).
- Reconocimiento (BY): debes citar adecuadamente la autoría (fffg17educa), enlazar a la licencia e indicar si se han realizado modificaciones.
- No comercial (NC): no se permite el uso de este material ni de sus derivados con fines comerciales.
- Compartir igual (SA): si remezclas, adaptas o construyes sobre este material, debes distribuir tu contribución bajo la misma licencia CC BY-NC-SA 4.0.
Consulta el texto legal completo en: https://creativecommons.org/licenses/by-nc-sa/4.0/deed.es

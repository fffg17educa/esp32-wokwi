# 02 - Domótica básica en MicroPython: PIR, Contacto/Boya, Relé y Servomotor

Implementación en **MicroPython** para **ESP32-S3-DevKitC-1** (`board-esp32-s3-devkitc-1`).

## Conexiones (Pines GPIO)

| Periférico | Componente Wokwi | Pin ESP32-S3 | Modo / Señal |
| :--- | :--- | :--- | :--- |
| Sensor PIR | `wokwi-pir-motion-sensor` (`pir1`) | **GPIO 4** | Entrada digital (`Pin.IN`) |
| Contacto / Boya | `wokwi-pushbutton` (`btn1`) | **GPIO 5** | Entrada con pull-up (`Pin.IN, Pin.PULL_UP`) |
| Módulo de relé | `wokwi-relay-module` (`relay1`) | **GPIO 15** | Salida digital (`Pin.OUT`) |
| Microservomotor | `wokwi-servo` (`servo1`) | **GPIO 17** | Salida PWM a 50 Hz (`duty_u16`, 544–2400 µs) |

## Funcionamiento

- **Bucle no bloqueante**: utiliza `time.ticks_ms()` y `time.ticks_diff()` para gestionar tiempos sin detener la ejecución.
- **PIR + Relé**: al detectar movimiento en `GPIO 4`, activa el relé (`GPIO 15`) durante **8000 ms**.
- **Contacto / Boya + Servomotor**: con antirrebote de **50 ms** en `GPIO 5`, sitúa el servomotor a **180°** cuando el contacto está abierto (`1`) y a **0°** cuando se cierra (`0`).
- **Consola serie**: muestra los cambios de estado de entradas y salidas por el monitor serie.

## Simulación en Wokwi

### Wokwi para VS Code
1. Descarga el firmware oficial de MicroPython para **ESP32-S3** (`ESP32_GENERIC_S3`) desde [micropython.org/download/ESP32_GENERIC_S3](https://micropython.org/download/ESP32_GENERIC_S3/) y guárdalo en esta carpeta como `firmware.bin` (excluido de Git por `.gitignore`).
2. Inicia el simulador en VS Code (`F1` → **Wokwi: Start Simulator**) usando `diagram.json` y `wokwi.toml` (`rfc2217ServerPort = 4000`).
3. Ejecuta `main.py` sobre la placa simulada con `mpremote`:
   ```bash
   mpremote connect port:rfc2217://localhost:4000 run main.py
   ```
   *(Para dejarlo guardado en la flash virtual: `mpremote connect port:rfc2217://localhost:4000 fs cp main.py :main.py`)*.

### Wokwi Web
Importa `diagram.json` y `main.py` en un proyecto MicroPython para `board-esp32-s3-devkitc-1`.

## Licencia

Publicado por fffg17educa bajo licencia Creative Commons Atribución-NoComercial-CompartirIgual 4.0 Internacional (CC BY-NC-SA 4.0).
- Reconocimiento (BY): debes citar adecuadamente la autoría (fffg17educa), enlazar a la licencia e indicar si se han realizado modificaciones.
- No comercial (NC): no se permite el uso de este material ni de sus derivados con fines comerciales.
- Compartir igual (SA): si remezclas, adaptas o construyes sobre este material, debes distribuir tu contribución bajo la misma licencia CC BY-NC-SA 4.0.
Consulta el texto legal completo en: https://creativecommons.org/licenses/by-nc-sa/4.0/deed.es

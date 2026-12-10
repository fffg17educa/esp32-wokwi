# 03 - Huerto y riego automatizado en C++ (ESP32-S3)

Ampliación del montaje base para simular un sistema de **huerto domótico y riego automatizado** en **ESP32-S3-DevKitC-1** (`board-esp32-s3-devkitc-1`) con bucle principal 100 % no bloqueante (`millis()`).

## Conexiones (Pines GPIO)

| Periférico | Componente Wokwi | Pin ESP32-S3 | Función |
| :--- | :--- | :--- | :--- |
| Sensor de humedad de suelo | `wokwi-potentiometer` (`potHumedad`) | **GPIO 4** | Entrada analógica ADC (`0–100 %`) |
| Nivel depósito / Boya | `wokwi-pushbutton` (`btnBoya`) | **GPIO 5** | Entrada `INPUT_PULLUP` (`LOW` = con agua) |
| Sensor de presencia PIR | `wokwi-pir-motion-sensor` (`pirHuerto`) | **GPIO 6** | Entrada digital (`INPUT`) |
| Relé bomba + piloto azul | `wokwi-relay-module` (`relayBomba`) + `ledBomba` | **GPIO 15** | Salida digital (`OUTPUT`) |
| Relé iluminación + piloto amarillo | `wokwi-relay-module` (`relayLuz`) + `ledLuz` | **GPIO 16** | Salida digital (`OUTPUT`) |
| Válvula / Servomotor de riego | `wokwi-servo` (`servoValvula`) | **GPIO 17** | Salida PWM LEDC (50 Hz, `0°` cerrada / `90°` abierta) |

## Funcionamiento

- **Riego automático con histéresis**: lee la humedad cada `500 ms`; si baja del `35 %` y el depósito tiene agua (`GPIO 5` en `LOW`), abre la válvula (`90°`) y activa la bomba (`GPIO 15`). Se detiene al alcanzar el `60 %` o tras un máximo de seguridad de `10 s`.
- **Protección de bomba en vacío**: si la boya pasa a estado abierto (`HIGH`), corta inmediatamente el riego y cierra la válvula (`0°`).
- **Iluminación por presencia**: al detectar movimiento en `GPIO 6`, activa `GPIO 16` durante `8 s` mediante `millis()`.
- **Monitor serie**: muestra lecturas y cambios de estado a `115200` baudios.

## Puntos marcados con `[REVISAR HARDWARE]`

- `[REVISAR HARDWARE]` **`potHumedad` (GPIO 4)**: sustituir el potenciómetro de simulación por el sensor real de humedad de suelo (capacitivo o resistivo), verificando su tensión de alimentación (`3.3 V`) y calibrando los valores ADC.
- `[REVISAR HARDWARE]` **`relayBomba` / `relayLuz` (GPIO 15 y GPIO 16)**: comprobar si los módulos de relé reales se disparan por nivel alto (`HIGH`) o bajo (`LOW`).

## Compilación y simulación

Desde esta carpeta (`03-domotica-huerto-riego-c++/`):

```bash
arduino-cli compile --fqbn esp32:esp32:esp32s3 --output-dir build sketch
```

## Licencia

Publicado por fffg17educa bajo licencia Creative Commons Atribución-NoComercial-CompartirIgual 4.0 Internacional (CC BY-NC-SA 4.0).
- Reconocimiento (BY): debes citar adecuadamente la autoría (fffg17educa), enlazar a la licencia e indicar si se han realizado modificaciones.
- No comercial (NC): no se permite el uso de este material ni de sus derivados con fines comerciales.
- Compartir igual (SA): si remezclas, adaptas o construyes sobre este material, debes distribuir tu contribución bajo la misma licencia CC BY-NC-SA 4.0.
Consulta el texto legal completo en: https://creativecommons.org/licenses/by-nc-sa/4.0/deed.es

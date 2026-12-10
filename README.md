# Colección de montajes Wokwi - 2.º GM Instalaciones domóticas

Repositorio organizado por prácticas para simular circuitos y firmware en **Wokwi** (VS Code o Wokwi Web).

## Índice de montajes

| Práctica | Placa | Pines utilizados | Resumen de funcionamiento |
| :--- | :--- | :--- | :--- |
| [01-domotica-pir-boya-rele-servo-c++](./01-domotica-pir-boya-rele-servo-c++/) | `board-esp32-s3-devkitc-1` | PIR: `GPIO 4` · Boya (`INPUT_PULLUP`): `GPIO 5` · Relé: `GPIO 15` · Servo (LEDC): `GPIO 17` | Activa el relé 8 s al detectar movimiento (`millis()`), mueve el servo a 180°/0° según el contacto/boya (antirrebote 50 ms) y reporta estados por serie a `115200` baudios. |
| [02-domotica-pir-boya-rele-servo-micropython](./02-domotica-pir-boya-rele-servo-micropython/) | `board-esp32-s3-devkitc-1` (MicroPython) | PIR: `GPIO 4` · Boya (`PULL_UP`): `GPIO 5` · Relé: `GPIO 15` · Servo (`PWM` 50 Hz): `GPIO 17` | Versión MicroPython no bloqueante (`ticks_ms`/`ticks_diff`): relé 8000 ms por PIR, servo 180°/0° (`duty_u16`, 544–2400 µs) con antirrebote de 50 ms. |
| [03-domotica-huerto-riego-c++](./03-domotica-huerto-riego-c++/) | `board-esp32-s3-devkitc-1` (C++) | Humedad (`ADC`): `GPIO 4` · Boya: `GPIO 5` · PIR: `GPIO 6` · Relé bomba: `GPIO 15` · Relé luz: `GPIO 16` · Válvula servo: `GPIO 17` | Huerto domótico no bloqueante (`millis()`): riego automático con histéresis (`35–60 %`), corte por depósito vacío, límite 10 s e iluminación por PIR. |
| [04-domotica-toldos-persianas-c++](./04-domotica-toldos-persianas-c++/) | `board-esp32-s3-devkitc-1` (C++) | LDR (`ADC`): `GPIO 4` · Lluvia (`ADC`): `GPIO 5` · Subir/Bajar: `GPIO 6/7` · Relés subir/bajar: `GPIO 15/16` · FC Arriba/Abajo: `GPIO 17/18` | Control de toldos/persianas por dos relés (`millis()`): finales de carrera, protección ante pulsación simultánea, tiempo muerto de 500 ms, lluvia y sol. |

## Estructura del repositorio

- Cada montaje se guarda en su propia carpeta numerada (por ejemplo, `01-domotica-pir-boya-rele-servo-c++/`).
- Cuando un montaje disponga de varias implementaciones de lenguaje, se separan en subcarpetas (por ejemplo, `arduino/` y `micropython/`) dentro de su carpeta.
- Para compilar y simular una práctica con `arduino-cli` y la extensión de Wokwi en VS Code, entra en su carpeta y ejecuta el comando indicado en su `README.md`.

## Licencia

Publicado por fffg17educa bajo licencia Creative Commons Atribución-NoComercial-CompartirIgual 4.0 Internacional (CC BY-NC-SA 4.0).
- Reconocimiento (BY): debes citar adecuadamente la autoría (fffg17educa), enlazar a la licencia e indicar si se han realizado modificaciones.
- No comercial (NC): no se permite el uso de este material ni de sus derivados con fines comerciales.
- Compartir igual (SA): si remezclas, adaptas o construyes sobre este material, debes distribuir tu contribución bajo la misma licencia CC BY-NC-SA 4.0.
Consulta el texto legal completo en: https://creativecommons.org/licenses/by-nc-sa/4.0/deed.es

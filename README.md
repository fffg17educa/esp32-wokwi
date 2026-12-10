# Colección de montajes Wokwi - 2.º GM Instalaciones domóticas

Repositorio organizado por prácticas para simular circuitos y firmware en **Wokwi** (VS Code o Wokwi Web).

## Índice de montajes

| Práctica | Placa | Pines utilizados | Resumen de funcionamiento |
| :--- | :--- | :--- | :--- |
| [01-domotica-pir-boya-rele-servo](./01-domotica-pir-boya-rele-servo/) | `board-esp32-s3-devkitc-1` | PIR: `GPIO 4` · Boya (`INPUT_PULLUP`): `GPIO 5` · Relé: `GPIO 15` · Servo (LEDC): `GPIO 17` | Activa el relé 8 s al detectar movimiento (`millis()`), mueve el servo a 180°/0° según el contacto/boya (antirrebote 50 ms) y reporta estados por serie a `115200` baudios. |
| [02-domotica-pir-boya-rele-servo-micropython](./02-domotica-pir-boya-rele-servo-micropython/) | `board-esp32-s3-devkitc-1` (MicroPython) | PIR: `GPIO 4` · Boya (`PULL_UP`): `GPIO 5` · Relé: `GPIO 15` · Servo (`PWM` 50 Hz): `GPIO 17` | Versión MicroPython no bloqueante (`ticks_ms`/`ticks_diff`): relé 8000 ms por PIR, servo 180°/0° (`duty_u16`, 544–2400 µs) con antirrebote de 50 ms. |

## Estructura del repositorio

- Cada montaje se guarda en su propia carpeta numerada (por ejemplo, `01-domotica-pir-boya-rele-servo/`).
- Cuando un montaje disponga de varias implementaciones de lenguaje, se separan en subcarpetas (por ejemplo, `arduino/` y `micropython/`) dentro de su carpeta.
- Para compilar y simular una práctica con `arduino-cli` y la extensión de Wokwi en VS Code, entra en su carpeta y ejecuta el comando indicado en su `README.md`.

## Licencia

Publicado por fffg17educa bajo licencia Creative Commons Atribución-NoComercial-CompartirIgual 4.0 Internacional (CC BY-NC-SA 4.0).
- Reconocimiento (BY): debes citar adecuadamente la autoría (fffg17educa), enlazar a la licencia e indicar si se han realizado modificaciones.
- No comercial (NC): no se permite el uso de este material ni de sus derivados con fines comerciales.
- Compartir igual (SA): si remezclas, adaptas o construyes sobre este material, debes distribuir tu contribución bajo la misma licencia CC BY-NC-SA 4.0.
Consulta el texto legal completo en: https://creativecommons.org/licenses/by-nc-sa/4.0/deed.es

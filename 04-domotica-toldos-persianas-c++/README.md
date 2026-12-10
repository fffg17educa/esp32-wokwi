# 04 - Control domótico de toldos y persianas en C++ (ESP32-S3)

Montaje en **ESP32-S3-DevKitC-1** (`board-esp32-s3-devkitc-1`) para automatización de toldos y persianas mediante **maniobra con dos relés**, finales de carrera superior/inferior, sensores ambientales, control manual y bucle 100 % no bloqueante (`millis()`).

## Conexiones (Pines GPIO)

| Periférico | Componente Wokwi | Pin ESP32-S3 | Función |
| :--- | :--- | :--- | :--- |
| Sensor de luminosidad (LDR) | `wokwi-photoresistor-sensor` (`ldrLuz`) | **GPIO 4** | Entrada analógica ADC (`AO`, `0–100 %`) |
| Sensor de lluvia (simulado) | `wokwi-potentiometer` (`potLluvia`) | **GPIO 5** | Entrada analógica ADC (`0–100 %`) |
| Pulsador manual subir | `wokwi-pushbutton` (`btnSubir`) | **GPIO 6** | Entrada `INPUT_PULLUP` |
| Pulsador manual bajar | `wokwi-pushbutton` (`btnBajar`) | **GPIO 7** | Entrada `INPUT_PULLUP` |
| Relé subir + piloto verde | `wokwi-relay-module` (`relaySubir`) + `ledSubir` | **GPIO 15** | Salida digital (`OUTPUT`) |
| Relé bajar + piloto rojo | `wokwi-relay-module` (`relayBajar`) + `ledBajar` | **GPIO 16** | Salida digital (`OUTPUT`) |
| Fin de carrera ARRIBA | `wokwi-pushbutton` (`fcArriba`) | **GPIO 17** | Entrada `INPUT_PULLUP` (`LOW` = tope superior) |
| Fin de carrera ABAJO | `wokwi-pushbutton` (`fcAbajo`) | **GPIO 18** | Entrada `INPUT_PULLUP` (`LOW` = tope inferior) |

## Funcionamiento

- **Maniobra con dos relés y enclavamiento**: nunca se activan simultáneamente `relaySubir` y `relayBajar`; al invertir el sentido se aplica un tiempo muerto de seguridad de `500 ms`.
- **Finales de carrera superior e inferior**:
  - Al activarse **Fin carrera ARRIBA** (`GPIO 17`) durante la subida, corta `relaySubir` de inmediato, pasa a estado `PARADO` e informa por el monitor serie (bloqueando nuevas órdenes de subir mientras esté en el tope superior).
  - Al activarse **Fin carrera ABAJO** (`GPIO 18`) durante la bajada, corta `relayBajar` de inmediato, pasa a estado `PARADO` e informa por el monitor serie (bloqueando nuevas órdenes de bajar mientras esté en el tope inferior).
  - Incluye además un corte de seguridad por tiempo máximo de maniobra (`30 s`).
- **Protección ante pulsación simultánea (`Subir` y `Bajar` a la vez)**: si ambos pulsadores se presionan simultáneamente, apaga ambos relés de inmediato, bloquea la maniobra, avisa por el monitor serie y exige soltar ambos botones y esperar el tiempo muerto (`500 ms`) antes de aceptar otra orden.
- **Prioridad de lluvia**: si la lluvia alcanza el `50 %`, recoge automáticamente el toldo (si no está en el tope superior) y bloquea la bajada manual.
- **Automatismo solar**: sin lluvia y sin conflicto de botones, ordena bajar con luminosidad `>= 65 %` y subir con luminosidad `<= 30 %` al cruzar los umbrales.

## Puntos marcados con `[REVISAR HARDWARE]`

- `[REVISAR HARDWARE]` **`ldrLuz` (GPIO 4)**: ajustar umbrales `UMBRAL_SOL_ALTO` y `UMBRAL_SOL_BAJO` según la respuesta del sensor solar real.
- `[REVISAR HARDWARE]` **`potLluvia` (GPIO 5)**: sustituir el potenciómetro por el sensor real de lluvia/viento (analógico o digital) disponible en taller.
- `[REVISAR HARDWARE]` **`fcArriba` / `fcAbajo` (GPIO 17 y GPIO 18)**: comprobar en los finales de carrera reales si el contacto cableado es NA o NC de seguridad (en montaje real se recomienda NC ante rotura de conductor).
- `[REVISAR HARDWARE]` **`relaySubir` / `relayBajar` (GPIO 15 y GPIO 16)**: comprobar la polaridad de disparo de los relés reales y **añadir enclavamiento eléctrico físico mediante contactos NC cruzados** en motores tubulares de `230 V AC` además del enclavamiento por software.
- `[REVISAR HARDWARE]` **`TIEMPO_MAX_MANIOBRA_MS`**: ajustar los `30 s` de protección al tiempo real de recorrido completo del motor tubular.

## Compilación y simulación

Desde esta carpeta (`04-domotica-toldos-persianas-c++/`):

```bash
arduino-cli compile --fqbn esp32:esp32:esp32s3 --output-dir build sketch
```

## Licencia

Publicado por fffg17educa bajo licencia Creative Commons Atribución-NoComercial-CompartirIgual 4.0 Internacional (CC BY-NC-SA 4.0).
- Reconocimiento (BY): debes citar adecuadamente la autoría (fffg17educa), enlazar a la licencia e indicar si se han realizado modificaciones.
- No comercial (NC): no se permite el uso de este material ni de sus derivados con fines comerciales.
- Compartir igual (SA): si remezclas, adaptas o construyes sobre este material, debes distribuir tu contribución bajo la misma licencia CC BY-NC-SA 4.0.
Consulta el texto legal completo en: https://creativecommons.org/licenses/by-nc-sa/4.0/deed.es

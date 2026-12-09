import time
from machine import Pin, PWM

# Definición de pines (ESP32-S3-DevKitC-1)
PIN_PIR = 4
PIN_BOYA = 5
PIN_RELE = 15
PIN_SERVO = 17

# Tiempos en milisegundos
DURACION_RELE_MS = 8000
REBOTE_BOYA_MS = 50

# Inicialización de entradas y salidas
pir = Pin(PIN_PIR, Pin.IN)
boya = Pin(PIN_BOYA, Pin.IN, Pin.PULL_UP)
rele = Pin(PIN_RELE, Pin.OUT)
servo = PWM(Pin(PIN_SERVO), freq=50)

rele.value(0)
print("[SALIDA] Relé: DESACTIVADO")

angulo_actual = -1


def mover_servo(angulo):
    """Mueve el servomotor calculando duty_u16() para pulsos de 544 us a 2400 us."""
    global angulo_actual
    if angulo_actual != angulo:
        angulo_actual = angulo
        pulso_us = 544 + int((angulo * (2400 - 544)) / 180)
        duty_u16 = int((pulso_us * 65535) / 20000)
        servo.duty_u16(duty_u16)
        print(f"[SALIDA] Servomotor movido a {angulo_actual}°")


estado_boya = boya.value()
lectura_boya_anterior = estado_boya
ultimo_cambio_boya_ms = time.ticks_ms()

if estado_boya == 1:
    print("[ENTRADA] Contacto / Boya inicial: ABIERTO")
    mover_servo(180)
else:
    print("[ENTRADA] Contacto / Boya inicial: CERRADO")
    mover_servo(0)

estado_pir = pir.value()
print(
    "[ENTRADA] PIR inicial:",
    "MOVIMIENTO DETECTADO" if estado_pir == 1 else "SIN MOVIMIENTO",
)

rele_activo = False
tiempo_inicio_rele_ms = 0

while True:
    ahora_ms = time.ticks_ms()

    pir_actual = pir.value()
    if pir_actual != estado_pir:
        estado_pir = pir_actual
        print(
            "[ENTRADA] PIR:",
            "MOVIMIENTO DETECTADO" if pir_actual == 1 else "SIN MOVIMIENTO",
        )

    if pir_actual == 1 and not rele_activo:
        rele_activo = True
        tiempo_inicio_rele_ms = ahora_ms
        rele.value(1)
        print("[SALIDA] Relé: ACTIVADO (8 s)")

    if rele_activo and time.ticks_diff(ahora_ms, tiempo_inicio_rele_ms) >= DURACION_RELE_MS:
        rele_activo = False
        rele.value(0)
        print("[SALIDA] Relé: DESACTIVADO (fin de temporización)")

    lectura_boya = boya.value()
    if lectura_boya != lectura_boya_anterior:
        lectura_boya_anterior = lectura_boya
        ultimo_cambio_boya_ms = ahora_ms

    if time.ticks_diff(ahora_ms, ultimo_cambio_boya_ms) >= REBOTE_BOYA_MS:
        if lectura_boya != estado_boya:
            estado_boya = lectura_boya
            if estado_boya == 1:
                print("[ENTRADA] Contacto / Boya: ABIERTO")
                mover_servo(180)
            else:
                print("[ENTRADA] Contacto / Boya: CERRADO")
                mover_servo(0)

    time.sleep_ms(10)

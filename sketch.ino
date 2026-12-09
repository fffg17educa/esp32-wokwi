#include <Arduino.h>
#include <ESP32Servo.h>

// Definición de pines según el montaje en diagram.json
const int PIN_PIR   = 18; // Sensor de movimiento PIR (entrada digital)
const int PIN_BOYA  = 19; // Pulsador "Contacto / Boya" (entrada con pull-up interno)
const int PIN_RELE  = 21; // Módulo de relé (salida digital)
const int PIN_SERVO = 22; // Microservomotor (salida PWM)

// Configuración de tiempos (en milisegundos)
const unsigned long DURACION_RELE_MS = 8000; // 8 segundos de activación del relé
const unsigned long REBOTE_BOYA_MS   = 50;   // Antirrebote para el contacto / boya

// Objeto para controlar el servomotor
Servo servoBoya;

// Variables de estado para detectar cambios en entradas y salidas
int estadoPirAnterior  = LOW;
int estadoBoyaAnterior = HIGH;
int lecturaBoyaAnterior = HIGH;
unsigned long ultimoCambioBoyaMs = 0;

bool releActivo = false;
unsigned long tiempoInicioReleMs = 0;
int anguloServoActual = -1;

void moverServo(int nuevoAngulo) {
  if (anguloServoActual != nuevoAngulo) {
    anguloServoActual = nuevoAngulo;
    servoBoya.write(anguloServoActual);
    Serial.print("[SALIDA] Servomotor movido a ");
    Serial.print(anguloServoActual);
    Serial.println("°");
  }
}

void setup() {
  // Inicialización del monitor serie a 115200 baudios
  Serial.begin(115200);
  Serial.println("Iniciando sistema domótico básico ESP32...");

  // Configuración de entradas y salidas
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_BOYA, INPUT_PULLUP);
  pinMode(PIN_RELE, OUTPUT);

  // Estado inicial del relé: apagado
  digitalWrite(PIN_RELE, LOW);
  releActivo = false;
  Serial.println("[SALIDA] Relé: DESACTIVADO");

  // Inicialización del servomotor en GPIO 22
  servoBoya.attach(PIN_SERVO, 500, 2400);

  // Lectura inicial del contacto/boya y posicionamiento del servo
  estadoBoyaAnterior = digitalRead(PIN_BOYA);
  lecturaBoyaAnterior = estadoBoyaAnterior;
  if (estadoBoyaAnterior == HIGH) {
    Serial.println("[ENTRADA] Contacto / Boya inicial: ABIERTO");
    moverServo(90);
  } else {
    Serial.println("[ENTRADA] Contacto / Boya inicial: CERRADO");
    moverServo(0);
  }

  // Lectura inicial del sensor PIR
  estadoPirAnterior = digitalRead(PIN_PIR);
  Serial.print("[ENTRADA] PIR inicial: ");
  Serial.println(estadoPirAnterior == HIGH ? "MOVIMIENTO DETECTADO" : "SIN MOVIMIENTO");
}

void loop() {
  unsigned long ahoraMs = millis();

  // 1. Lectura del sensor PIR (GPIO 18)
  int estadoPirActual = digitalRead(PIN_PIR);
  if (estadoPirActual != estadoPirAnterior) {
    estadoPirAnterior = estadoPirActual;
    if (estadoPirActual == HIGH) {
      Serial.println("[ENTRADA] PIR: MOVIMIENTO DETECTADO");
    } else {
      Serial.println("[ENTRADA] PIR: SIN MOVIMIENTO");
    }
  }

  // Activar o refrescar el temporizador de 8 segundos del relé al detectar movimiento
  if (estadoPirActual == HIGH) {
    tiempoInicioReleMs = ahoraMs;
    if (!releActivo) {
      releActivo = true;
      digitalWrite(PIN_RELE, HIGH);
      Serial.println("[SALIDA] Relé: ACTIVADO (8 s)");
    }
  }

  // Apagar el relé cuando hayan pasado 8 segundos sin bloquear con delay()
  if (releActivo && (ahoraMs - tiempoInicioReleMs >= DURACION_RELE_MS)) {
    releActivo = false;
    digitalWrite(PIN_RELE, LOW);
    Serial.println("[SALIDA] Relé: DESACTIVADO (fin de temporización)");
  }

  // 2. Lectura del pulsador "Contacto / Boya" (GPIO 19, INPUT_PULLUP) con antirrebote
  int lecturaBoya = digitalRead(PIN_BOYA);
  if (lecturaBoya != lecturaBoyaAnterior) {
    ultimoCambioBoyaMs = ahoraMs;
    lecturaBoyaAnterior = lecturaBoya;
  }

  if ((ahoraMs - ultimoCambioBoyaMs) >= REBOTE_BOYA_MS) {
    if (lecturaBoya != estadoBoyaAnterior) {
      estadoBoyaAnterior = lecturaBoya;
      if (estadoBoyaAnterior == HIGH) {
        // Pull-up activo -> circuito abierto
        Serial.println("[ENTRADA] Contacto / Boya: ABIERTO");
        moverServo(90);
      } else {
        // Conectado a GND -> circuito cerrado
        Serial.println("[ENTRADA] Contacto / Boya: CERRADO");
        moverServo(0);
      }
    }
  }
}

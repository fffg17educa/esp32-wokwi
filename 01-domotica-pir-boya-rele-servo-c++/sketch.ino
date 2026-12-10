#include <Arduino.h>

// Definición de pines según el montaje en diagram.json (ESP32-S3-DevKitC-1)
const int PIN_PIR   = 4;  // Sensor de movimiento PIR (entrada digital)
const int PIN_BOYA  = 5;  // Pulsador "Contacto / Boya" (entrada con pull-up interno)
const int PIN_RELE  = 15; // Módulo de relé (salida digital)
const int PIN_SERVO = 17; // Microservomotor (salida PWM nativa LEDC)

// Configuración de tiempos (en milisegundos)
const unsigned long DURACION_RELE_MS = 8000; // 8 segundos de activación del relé
const unsigned long REBOTE_BOYA_MS   = 50;   // Antirrebote para el contacto / boya

// Variables de estado para detectar cambios en entradas y salidas
int estadoPirAnterior     = LOW;
int estadoBoyaAnterior    = HIGH;
int lecturaBoyaAnterior   = HIGH;
unsigned long ultimoCambioBoyaMs = 0;

bool releActivo = false;
unsigned long tiempoInicioReleMs = 0;
int anguloServoActual = -1;

// 50 Hz = periodo 20000 us. Resolución 14 bits (0..16383)
void moverServo(int nuevoAngulo) {
  if (anguloServoActual != nuevoAngulo) {
    anguloServoActual = nuevoAngulo;
    uint32_t pulsoUs = map(anguloServoActual, 0, 180, 544, 2400);
    uint32_t duty = (pulsoUs * 16384UL) / 20000UL;
    ledcWrite(PIN_SERVO, duty);
    Serial.print("[SALIDA] Servomotor movido a ");
    Serial.print(anguloServoActual);
    Serial.println("°");
  }
}

void setup() {
  // Inicialización del monitor serie a 115200 baudios
  Serial.begin(115200);
  Serial.println("Iniciando sistema domótico básico ESP32-S3...");

  // Configuración de entradas y salidas
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_BOYA, INPUT_PULLUP);
  pinMode(PIN_RELE, OUTPUT);

  // Estado inicial del relé: apagado
  digitalWrite(PIN_RELE, LOW);
  releActivo = false;
  Serial.println("[SALIDA] Relé: DESACTIVADO");

  // Inicialización de PWM nativo LEDC para el servomotor en GPIO 17 (50 Hz, 14 bits)
  ledcAttach(PIN_SERVO, 50, 14);

  // Lectura inicial del contacto/boya y posicionamiento del servo
  estadoBoyaAnterior = digitalRead(PIN_BOYA);
  lecturaBoyaAnterior = estadoBoyaAnterior;
  if (estadoBoyaAnterior == HIGH) {
    Serial.println("[ENTRADA] Contacto / Boya inicial: ABIERTO");
    moverServo(180);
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

  // 1. Lectura del sensor PIR (GPIO 4)
  int estadoPirActual = digitalRead(PIN_PIR);
  if (estadoPirActual != estadoPirAnterior) {
    estadoPirAnterior = estadoPirActual;
    Serial.println(estadoPirActual == HIGH ? "[ENTRADA] PIR: MOVIMIENTO DETECTADO" : "[ENTRADA] PIR: SIN MOVIMIENTO");
  }

  // Activar el relé durante 8 segundos al detectar movimiento
  if (estadoPirActual == HIGH) {
    if (!releActivo) {
      releActivo = true;
      tiempoInicioReleMs = ahoraMs;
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

  // 2. Lectura del pulsador "Contacto / Boya" (GPIO 5, INPUT_PULLUP) con antirrebote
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
        moverServo(180);
      } else {
        // Conectado a GND -> circuito cerrado
        Serial.println("[ENTRADA] Contacto / Boya: CERRADO");
        moverServo(0);
      }
    }
  }
}

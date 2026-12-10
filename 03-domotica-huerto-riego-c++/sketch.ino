#include <Arduino.h>

// ============================================================================
// Proyecto 03 - Huerto y riego automatizado (ESP32-S3, 100 % no bloqueante)
// ============================================================================

// Pines de entradas (ESP32-S3-DevKitC-1)
// [REVISAR HARDWARE] potHumedad simula un sensor capacitivo de humedad de suelo (0-3.3V).
// En montaje real, comprobar si el sensor trabaja a 3.3V y ajustar UMBRAL_RIEGO / ADC.
const int PIN_HUMEDAD = 4;  // Entrada analógica ADC (humedad de suelo)
const int PIN_BOYA    = 5;  // Pulsador "Nivel depósito / Boya" (INPUT_PULLUP: LOW = agua OK)
const int PIN_PIR     = 6;  // Sensor PIR de presencia en el huerto

// Pines de salidas
// [REVISAR HARDWARE] Verificar si los módulos de relé reales son activos en HIGH o LOW.
const int PIN_RELE_BOMBA = 15; // Relé + piloto LED de bomba de riego
const int PIN_RELE_LUZ   = 16; // Relé + piloto LED de iluminación del huerto
const int PIN_SERVO_VALV = 17; // Servomotor / electroválvula de riego (PWM LEDC)

// Parámetros de control y tiempos (ms)
const unsigned long INTERVALO_LECTURA_MS = 500;   // Muestreo de humedad
const unsigned long MAX_RIEGO_MS         = 10000; // Seguridad: máximo 10 s de riego continuo
const unsigned long DURACION_LUZ_MS      = 8000;  // Iluminación temporizada por PIR (8 s)
const unsigned long REBOTE_BOYA_MS       = 50;    // Antirrebote del contacto de boya

// Umbrales de humedad con histéresis (%)
const int HUMEDAD_INICIO_RIEGO_PCT = 35; // Inicia riego por debajo del 35 %
const int HUMEDAD_FIN_RIEGO_PCT    = 60; // Detiene riego al alcanzar el 60 %

// Variables de estado
int humedadActualPct      = 0;
int humedadReportadaPct   = -10;
unsigned long ultimaLecturaMs = 0;

int estadoBoyaAnterior    = HIGH;
int lecturaBoyaAnterior   = HIGH;
unsigned long ultimoCambioBoyaMs = 0;
bool depositoConAgua      = false;

int estadoPirAnterior     = LOW;
bool luzActiva            = false;
unsigned long tiempoInicioLuzMs = 0;

bool riegoActivo          = false;
unsigned long tiempoInicioRiegoMs = 0;

int anguloValvulaActual   = -1;

// PWM nativo LEDC: 50 Hz (periodo 20000 us), 14 bits (0..16383)
void moverValvula(int nuevoAngulo) {
  if (anguloValvulaActual != nuevoAngulo) {
    anguloValvulaActual = nuevoAngulo;
    uint32_t pulsoUs = map(anguloValvulaActual, 0, 180, 544, 2400);
    uint32_t duty = (pulsoUs * 16384UL) / 20000UL;
    ledcWrite(PIN_SERVO_VALV, duty);
    Serial.print("[SALIDA] Válvula (servo) a ");
    Serial.print(anguloValvulaActual);
    Serial.println("°");
  }
}

void activarRiego(unsigned long ahoraMs) {
  if (!riegoActivo) {
    riegoActivo = true;
    tiempoInicioRiegoMs = ahoraMs;
    moverValvula(90); // Abrir válvula
    digitalWrite(PIN_RELE_BOMBA, HIGH);
    Serial.println("[SALIDA] Riego ACTIVADO (bomba ON, válvula 90°)");
  }
}

void detenerRiego(const char* motivo) {
  if (riegoActivo) {
    riegoActivo = false;
    digitalWrite(PIN_RELE_BOMBA, LOW);
    moverValvula(0); // Cerrar válvula
    Serial.print("[SALIDA] Riego DESACTIVADO (");
    Serial.print(motivo);
    Serial.println(")");
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("Iniciando sistema domótico de huerto y riego (ESP32-S3)...");

  pinMode(PIN_HUMEDAD, INPUT);
  pinMode(PIN_BOYA, INPUT_PULLUP);
  pinMode(PIN_PIR, INPUT);

  pinMode(PIN_RELE_BOMBA, OUTPUT);
  pinMode(PIN_RELE_LUZ, OUTPUT);
  digitalWrite(PIN_RELE_BOMBA, LOW);
  digitalWrite(PIN_RELE_LUZ, LOW);

  ledcAttach(PIN_SERVO_VALV, 50, 14);
  moverValvula(0);

  // Lectura inicial de depósito (LOW = boya cerrada = depósito con agua)
  estadoBoyaAnterior = digitalRead(PIN_BOYA);
  lecturaBoyaAnterior = estadoBoyaAnterior;
  depositoConAgua = (estadoBoyaAnterior == LOW);
  Serial.print("[ENTRADA] Depósito inicial: ");
  Serial.println(depositoConAgua ? "CON AGUA" : "VACÍO (riego bloqueado)");

  // Lectura inicial de PIR
  estadoPirAnterior = digitalRead(PIN_PIR);
  Serial.print("[ENTRADA] PIR huerto inicial: ");
  Serial.println(estadoPirAnterior == HIGH ? "PRESENCIA" : "SIN PRESENCIA");
}

void loop() {
  unsigned long ahoraMs = millis();

  // 1. Lectura del nivel de depósito / boya con antirrebote (50 ms)
  int lecturaBoya = digitalRead(PIN_BOYA);
  if (lecturaBoya != lecturaBoyaAnterior) {
    ultimoCambioBoyaMs = ahoraMs;
    lecturaBoyaAnterior = lecturaBoya;
  }

  if (ahoraMs - ultimoCambioBoyaMs >= REBOTE_BOYA_MS) {
    if (lecturaBoya != estadoBoyaAnterior) {
      estadoBoyaAnterior = lecturaBoya;
      depositoConAgua = (estadoBoyaAnterior == LOW);
      Serial.print("[ENTRADA] Depósito / Boya: ");
      Serial.println(depositoConAgua ? "CON AGUA" : "VACÍO");

      if (!depositoConAgua && riegoActivo) {
        detenerRiego("seguridad: depósito vacío");
      }
    }
  }

  // 2. Lectura periódica de humedad de suelo (cada 500 ms)
  if (ahoraMs - ultimaLecturaMs >= INTERVALO_LECTURA_MS) {
    ultimaLecturaMs = ahoraMs;
    int lecturaAdc = analogRead(PIN_HUMEDAD); // 0..4095 en ESP32-S3
    humedadActualPct = map(lecturaAdc, 0, 4095, 0, 100);

    if (abs(humedadActualPct - humedadReportadaPct) >= 5) {
      humedadReportadaPct = humedadActualPct;
      Serial.print("[ENTRADA] Humedad suelo: ");
      Serial.print(humedadActualPct);
      Serial.println(" %");
    }

    // Lógica de riego con histéresis y protección de depósito
    if (depositoConAgua) {
      if (!riegoActivo && humedadActualPct < HUMEDAD_INICIO_RIEGO_PCT) {
        activarRiego(ahoraMs);
      } else if (riegoActivo && humedadActualPct >= HUMEDAD_FIN_RIEGO_PCT) {
        detenerRiego("humedad objetivo alcanzada");
      }
    }
  }

  // Protección de tiempo máximo de riego continuo (10 s)
  if (riegoActivo && (ahoraMs - tiempoInicioRiegoMs >= MAX_RIEGO_MS)) {
    detenerRiego("tiempo máximo de seguridad");
  }

  // 3. Lectura de presencia PIR e iluminación temporizada (8 s)
  int estadoPirActual = digitalRead(PIN_PIR);
  if (estadoPirActual != estadoPirAnterior) {
    estadoPirAnterior = estadoPirActual;
    Serial.println(estadoPirActual == HIGH ? "[ENTRADA] PIR huerto: PRESENCIA" : "[ENTRADA] PIR huerto: SIN PRESENCIA");
  }

  if (estadoPirActual == HIGH) {
    tiempoInicioLuzMs = ahoraMs;
    if (!luzActiva) {
      luzActiva = true;
      digitalWrite(PIN_RELE_LUZ, HIGH);
      Serial.println("[SALIDA] Iluminación huerto: ACTIVADA (8 s)");
    }
  }

  if (luzActiva && (ahoraMs - tiempoInicioLuzMs >= DURACION_LUZ_MS)) {
    luzActiva = false;
    digitalWrite(PIN_RELE_LUZ, LOW);
    Serial.println("[SALIDA] Iluminación huerto: DESACTIVADA");
  }
}

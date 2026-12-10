#include <Arduino.h>

// ============================================================================
// Proyecto 04 - Control domótico de toldos y persianas (ESP32-S3, dos relés)
// ============================================================================

// Pines de entradas (ESP32-S3-DevKitC-1)
// [REVISAR HARDWARE] ldrLuz (AO) simula un sensor crepuscular/solar; comprobar rango ADC real.
// [REVISAR HARDWARE] potLluvia simula un sensor de lluvia/viento (en Wokwi no existe sensor de lluvia).
const int PIN_LUZ       = 4;  // Entrada analógica ADC (módulo LDR)
const int PIN_LLUVIA    = 5;  // Entrada analógica ADC (potenciómetro simulando lluvia)
const int PIN_BTN_SUBIR = 6;  // Pulsador manual SUBIR / RECOGER (INPUT_PULLUP)
const int PIN_BTN_BAJAR = 7;  // Pulsador manual BAJAR / EXTENDER (INPUT_PULLUP)

// [REVISAR HARDWARE] Comprobar en los finales de carrera reales si el contacto es NA (LOW al pisar)
// o NC de seguridad (HIGH al pisar/abrir circuito, recomendado ante rotura de cable).
const int PIN_FC_ARRIBA = 17; // Final de carrera superior (INPUT_PULLUP: LOW = tope arriba)
const int PIN_FC_ABAJO  = 18; // Final de carrera inferior (INPUT_PULLUP: LOW = tope abajo)

// Pines de salidas (maniobra con dos relés y pilotos)
// [REVISAR HARDWARE] Comprobar si los relés reales son activos en HIGH o LOW y añadir
// enclavamiento eléctrico físico mediante contactos NC cruzados en motores tubulares 230 V AC.
const int PIN_RELE_SUBIR = 15; // Relé + piloto verde: dirección SUBIR / RECOGER
const int PIN_RELE_BAJAR = 16; // Relé + piloto rojo: dirección BAJAR / EXTENDER

// Parámetros de tiempo (ms)
const unsigned long INTERVALO_SENSORES_MS  = 400;   // Lectura periódica de luz y lluvia
const unsigned long TIEMPO_MUERTO_MS       = 500;   // Pausa de seguridad al invertir o tras conflicto
// [REVISAR HARDWARE] Ajustar TIEMPO_MAX_MANIOBRA_MS al tiempo real de recorrido del motor tubular.
const unsigned long TIEMPO_MAX_MANIOBRA_MS = 30000; // Protección de recorrido máximo (30 s)
const unsigned long REBOTE_MS              = 50;    // Antirrebote para pulsadores y finales de carrera

// Umbrales (%)
const int UMBRAL_LLUVIA_PCT = 50; // >= 50 % activa protección y recoge el toldo
const int UMBRAL_SOL_ALTO   = 65; // >= 65 % ordena bajar/extender
const int UMBRAL_SOL_BAJO   = 30; // <= 30 % ordena subir/recoger

enum EstadoMotor { MOTOR_PARADO, MOTOR_SUBIENDO, MOTOR_BAJANDO, MOTOR_PAUSA_INVERSION };
enum ZonaSolar { SOL_NEUTRO, SOL_ALTO, SOL_BAJO };

struct EntradaAntirrebote {
  int pin;
  int estado;
  int lecturaAnterior;
  unsigned long ultimoCambioMs;
};

EntradaAntirrebote btnSubir = { PIN_BTN_SUBIR, HIGH, HIGH, 0 };
EntradaAntirrebote btnBajar = { PIN_BTN_BAJAR, HIGH, HIGH, 0 };
EntradaAntirrebote fcArriba = { PIN_FC_ARRIBA, HIGH, HIGH, 0 };
EntradaAntirrebote fcAbajo  = { PIN_FC_ABAJO,  HIGH, HIGH, 0 };

EstadoMotor estadoMotor = MOTOR_PARADO;
EstadoMotor proximoSentido = MOTOR_PARADO;
ZonaSolar zonaSolarAnterior = SOL_NEUTRO;

unsigned long ultimaLecturaSensoresMs = 0;
unsigned long inicioManiobraMs        = 0;
unsigned long inicioPausaInversionMs  = 0;

bool alertaLluvia = false;
bool bloqueoSimultaneo = false;
bool contandoPausaSimultanea = false;
unsigned long inicioPausaSimultaneaMs = 0;

int luzReportadaPct = -10;
int lluviaReportadaPct = -10;

bool actualizarEntrada(EntradaAntirrebote& entrada, unsigned long ahoraMs, bool& cambioDetectado) {
  cambioDetectado = false;
  int lectura = digitalRead(entrada.pin);
  if (lectura != entrada.lecturaAnterior) {
    entrada.lecturaAnterior = lectura;
    entrada.ultimoCambioMs = ahoraMs;
  }
  if ((ahoraMs - entrada.ultimoCambioMs >= REBOTE_MS) && (lectura != entrada.estado)) {
    entrada.estado = lectura;
    cambioDetectado = true;
  }
  return entrada.estado == LOW;
}

void apagarReles() {
  digitalWrite(PIN_RELE_SUBIR, LOW);
  digitalWrite(PIN_RELE_BAJAR, LOW);
}

void detenerMotor(const char* motivo) {
  apagarReles();
  estadoMotor = MOTOR_PARADO;
  proximoSentido = MOTOR_PARADO;
  Serial.print("[SALIDA] Maniobra DETENIDA (");
  Serial.print(motivo);
  Serial.println(") -> relés OFF");
}

void activarReleSentido(EstadoMotor sentido, const char* origen, unsigned long ahoraMs) {
  apagarReles();
  if (sentido == MOTOR_SUBIENDO) {
    if (fcArriba.estado == LOW) {
      estadoMotor = MOTOR_PARADO;
      Serial.println("[FIN CARRERA] Tope SUPERIOR activo: orden de SUBIR bloqueada");
      return;
    }
    estadoMotor = MOTOR_SUBIENDO;
    inicioManiobraMs = ahoraMs;
    digitalWrite(PIN_RELE_SUBIR, HIGH);
    Serial.print("[SALIDA] Relé SUBIR ACTIVADO (");
  } else if (sentido == MOTOR_BAJANDO) {
    if (fcAbajo.estado == LOW) {
      estadoMotor = MOTOR_PARADO;
      Serial.println("[FIN CARRERA] Tope INFERIOR activo: orden de BAJAR bloqueada");
      return;
    }
    if (alertaLluvia) {
      estadoMotor = MOTOR_PARADO;
      Serial.println("[SEGURIDAD] Lluvia activa: orden de BAJAR bloqueada");
      return;
    }
    estadoMotor = MOTOR_BAJANDO;
    inicioManiobraMs = ahoraMs;
    digitalWrite(PIN_RELE_BAJAR, HIGH);
    Serial.print("[SALIDA] Relé BAJAR ACTIVADO (");
  } else {
    estadoMotor = MOTOR_PARADO;
    return;
  }
  Serial.print(origen);
  Serial.println(")");
}

void solicitarSentido(EstadoMotor sentidoDeseado, const char* origen, unsigned long ahoraMs) {
  if (bloqueoSimultaneo) {
    Serial.println("[SEGURIDAD] Orden rechazada: bloqueo por pulsación simultánea");
    return;
  }
  if (sentidoDeseado == MOTOR_SUBIENDO && fcArriba.estado == LOW) {
    Serial.println("[FIN CARRERA] Tope SUPERIOR ya alcanzado: SUBIR bloqueado");
    return;
  }
  if (sentidoDeseado == MOTOR_BAJANDO && fcAbajo.estado == LOW) {
    Serial.println("[FIN CARRERA] Tope INFERIOR ya alcanzado: BAJAR bloqueado");
    return;
  }
  if (sentidoDeseado == MOTOR_BAJANDO && alertaLluvia) {
    Serial.println("[SEGURIDAD] Bajada bloqueada por alerta de lluvia");
    return;
  }

  if (sentidoDeseado == estadoMotor) {
    return;
  }

  // Enclavamiento con tiempo muerto al invertir sentido
  if ((estadoMotor == MOTOR_SUBIENDO && sentidoDeseado == MOTOR_BAJANDO) ||
      (estadoMotor == MOTOR_BAJANDO && sentidoDeseado == MOTOR_SUBIENDO)) {
    apagarReles();
    estadoMotor = MOTOR_PAUSA_INVERSION;
    proximoSentido = sentidoDeseado;
    inicioPausaInversionMs = ahoraMs;
    Serial.print("[SEGURIDAD] Pausa de inversión (500 ms) solicitada por ");
    Serial.println(origen);
    return;
  }

  if (estadoMotor == MOTOR_PAUSA_INVERSION) {
    proximoSentido = sentidoDeseado;
    return;
  }

  activarReleSentido(sentidoDeseado, origen, ahoraMs);
}

void setup() {
  Serial.begin(115200);
  Serial.println("Iniciando control domótico de toldos y persianas (ESP32-S3, 2 relés)...");

  pinMode(PIN_LUZ, INPUT);
  pinMode(PIN_LLUVIA, INPUT);
  pinMode(PIN_BTN_SUBIR, INPUT_PULLUP);
  pinMode(PIN_BTN_BAJAR, INPUT_PULLUP);
  pinMode(PIN_FC_ARRIBA, INPUT_PULLUP);
  pinMode(PIN_FC_ABAJO, INPUT_PULLUP);

  pinMode(PIN_RELE_SUBIR, OUTPUT);
  pinMode(PIN_RELE_BAJAR, OUTPUT);
  apagarReles();

  fcArriba.estado = fcArriba.lecturaAnterior = digitalRead(PIN_FC_ARRIBA);
  fcAbajo.estado  = fcAbajo.lecturaAnterior  = digitalRead(PIN_FC_ABAJO);
  btnSubir.estado = btnSubir.lecturaAnterior = digitalRead(PIN_BTN_SUBIR);
  btnBajar.estado = btnBajar.lecturaAnterior = digitalRead(PIN_BTN_BAJAR);

  Serial.print("[ENTRADA] Fin carrera ARRIBA inicial: ");
  Serial.println(fcArriba.estado == LOW ? "ACTIVO" : "LIBRE");
  Serial.print("[ENTRADA] Fin carrera ABAJO inicial: ");
  Serial.println(fcAbajo.estado == LOW ? "ACTIVO" : "LIBRE");
  Serial.println("[SALIDA] Estado inicial: PARADO (relés OFF)");
}

void loop() {
  unsigned long ahoraMs = millis();

  // 1. Lectura filtrada de botones y finales de carrera
  bool cambioSubir = false, cambioBajar = false, cambioFcArriba = false, cambioFcAbajo = false;
  bool subirPulsado  = actualizarEntrada(btnSubir, ahoraMs, cambioSubir);
  bool bajarPulsado  = actualizarEntrada(btnBajar, ahoraMs, cambioBajar);
  bool arribaActivo  = actualizarEntrada(fcArriba, ahoraMs, cambioFcArriba);
  bool abajoActivo   = actualizarEntrada(fcAbajo, ahoraMs, cambioFcAbajo);

  bool ambosCrudosPulsados = (digitalRead(PIN_BTN_SUBIR) == LOW && digitalRead(PIN_BTN_BAJAR) == LOW);
  bool ambosSueltos = (digitalRead(PIN_BTN_SUBIR) == HIGH && digitalRead(PIN_BTN_BAJAR) == HIGH &&
                       !subirPulsado && !bajarPulsado);

  // 2. Protección prioritaria ante pulsación simultánea (Subir y Bajar a la vez)
  if (ambosCrudosPulsados || (subirPulsado && bajarPulsado)) {
    apagarReles();
    if (!bloqueoSimultaneo || estadoMotor != MOTOR_PARADO) {
      estadoMotor = MOTOR_PARADO;
      proximoSentido = MOTOR_PARADO;
      bloqueoSimultaneo = true;
      contandoPausaSimultanea = false;
      Serial.println("[SEGURIDAD] CONFLICTO: Subir y Bajar pulsados a la vez -> relés OFF, maniobra bloqueada. Suelte ambos botones.");
    } else {
      contandoPausaSimultanea = false;
    }
  } else if (bloqueoSimultaneo) {
    if (ambosSueltos) {
      if (!contandoPausaSimultanea) {
        contandoPausaSimultanea = true;
        inicioPausaSimultaneaMs = ahoraMs;
        Serial.println("[SEGURIDAD] Ambos botones sueltos: iniciando pausa de seguridad (500 ms)...");
      } else if (ahoraMs - inicioPausaSimultaneaMs >= TIEMPO_MUERTO_MS) {
        bloqueoSimultaneo = false;
        contandoPausaSimultanea = false;
        Serial.println("[SEGURIDAD] Conflicto liberado tras pausa de seguridad (500 ms). Listo para nueva orden.");
      }
    } else {
      contandoPausaSimultanea = false;
      if ((cambioSubir && subirPulsado) || (cambioBajar && bajarPulsado)) {
        Serial.println("[SEGURIDAD] Orden ignorada: espere a soltar ambos botones y finalizar la pausa de seguridad.");
      }
    }
  }

  // 3. Finales de carrera superior e inferior (corte inmediato)
  if (cambioFcArriba) {
    Serial.print("[ENTRADA] Fin carrera ARRIBA: ");
    Serial.println(arribaActivo ? "ACTIVO" : "LIBRE");
  }
  if (cambioFcAbajo) {
    Serial.print("[ENTRADA] Fin carrera ABAJO: ");
    Serial.println(abajoActivo ? "ACTIVO" : "LIBRE");
  }

  if (arribaActivo && estadoMotor == MOTOR_SUBIENDO) {
    apagarReles();
    estadoMotor = MOTOR_PARADO;
    proximoSentido = MOTOR_PARADO;
    Serial.println("[FIN CARRERA] Tope SUPERIOR alcanzado: relé SUBIR cortado -> PARADO");
  }
  if (abajoActivo && estadoMotor == MOTOR_BAJANDO) {
    apagarReles();
    estadoMotor = MOTOR_PARADO;
    proximoSentido = MOTOR_PARADO;
    Serial.println("[FIN CARRERA] Tope INFERIOR alcanzado: relé BAJAR cortado -> PARADO");
  }

  // 4. Órdenes manuales (solo si no hay bloqueo por pulsación simultánea)
  if (!bloqueoSimultaneo) {
    if (cambioSubir && subirPulsado) {
      Serial.println("[ENTRADA] Pulsador MANUAL SUBIR");
      solicitarSentido(MOTOR_SUBIENDO, "manual subir", ahoraMs);
    }
    if (cambioBajar && bajarPulsado) {
      Serial.println("[ENTRADA] Pulsador MANUAL BAJAR");
      solicitarSentido(MOTOR_BAJANDO, "manual bajar", ahoraMs);
    }
  }

  // 5. Lectura periódica de luz y lluvia (cada 400 ms)
  if (ahoraMs - ultimaLecturaSensoresMs >= INTERVALO_SENSORES_MS) {
    ultimaLecturaSensoresMs = ahoraMs;

    int luzPct = map(analogRead(PIN_LUZ), 0, 4095, 0, 100);
    int lluviaPct = map(analogRead(PIN_LLUVIA), 0, 4095, 0, 100);

    if (abs(luzPct - luzReportadaPct) >= 5) {
      luzReportadaPct = luzPct;
      Serial.print("[ENTRADA] Luminosidad: ");
      Serial.print(luzPct);
      Serial.println(" %");
    }
    if (abs(lluviaPct - lluviaReportadaPct) >= 5) {
      lluviaReportadaPct = lluviaPct;
      Serial.print("[ENTRADA] Lluvia: ");
      Serial.print(lluviaPct);
      Serial.println(" %");
    }

    bool nuevaAlerta = (lluviaPct >= UMBRAL_LLUVIA_PCT);
    if (nuevaAlerta != alertaLluvia) {
      alertaLluvia = nuevaAlerta;
      Serial.println(alertaLluvia ? "[SEGURIDAD] ALERTA DE LLUVIA: recogiendo toldo" : "[SEGURIDAD] Fin de alerta de lluvia");
    }

    if (!bloqueoSimultaneo) {
      if (alertaLluvia) {
        if (!arribaActivo && estadoMotor != MOTOR_SUBIENDO) {
          solicitarSentido(MOTOR_SUBIENDO, "seguridad lluvia", ahoraMs);
        }
      } else {
        ZonaSolar zonaActual = SOL_NEUTRO;
        if (luzPct >= UMBRAL_SOL_ALTO) {
          zonaActual = SOL_ALTO;
        } else if (luzPct <= UMBRAL_SOL_BAJO) {
          zonaActual = SOL_BAJO;
        }

        if (zonaActual != zonaSolarAnterior) {
          zonaSolarAnterior = zonaActual;
          if (zonaActual == SOL_ALTO && !abajoActivo) {
            solicitarSentido(MOTOR_BAJANDO, "automatismo solar", ahoraMs);
          } else if (zonaActual == SOL_BAJO && !arribaActivo) {
            solicitarSentido(MOTOR_SUBIENDO, "automatismo crepuscular", ahoraMs);
          }
        }
      }
    }
  }

  // 6. Gestión de pausa de inversión (enclavamiento temporal)
  if (estadoMotor == MOTOR_PAUSA_INVERSION && (ahoraMs - inicioPausaInversionMs >= TIEMPO_MUERTO_MS)) {
    EstadoMotor destino = proximoSentido;
    proximoSentido = MOTOR_PARADO;
    if (bloqueoSimultaneo) {
      estadoMotor = MOTOR_PARADO;
    } else {
      activarReleSentido(destino, "tras pausa de seguridad", ahoraMs);
    }
  }

  // 7. Protección por tiempo máximo de maniobra (si no actúa el final de carrera)
  if ((estadoMotor == MOTOR_SUBIENDO || estadoMotor == MOTOR_BAJANDO) &&
      (ahoraMs - inicioManiobraMs >= TIEMPO_MAX_MANIOBRA_MS)) {
    detenerMotor("tiempo máximo de maniobra 30 s");
  }
}

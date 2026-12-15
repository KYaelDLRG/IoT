/*
 * ============================================================================
 * MONITOR DE ENERGÍA EDGE 24/7 - FIRMWARE v2.3 (PERSISTENCIA EEPROM + WDT SAFE)
 * Hardware: Arduino UNO R4 WiFi + Optoacoplador 4N35 + LEDs + Zumbador + Botón
 * Stack: WiFiS3, WiFiSSLClient, WDT (Renesas RA4M1), Arduino_LED_Matrix, EEPROM
 *
 * POLÍTICA ESTRICTA DE NOTIFICACIONES TELEGRAM (CERO SPAM):
 * - CERO mensajes al iniciar o reiniciar con red normal (setup silencioso).
 * - CERO mensajes en latidos periódicos (MUESTREO_OK solo va a Supabase).
 * - Envía alerta Telegram en 2 casos reales:
 *   1) CORTE ELÉCTRICO REAL (>= 0.50 s) con cooldown de 10 s.
 *   2) DESCONEXIÓN A INTERNET (>= 10.0 s sin Wi-Fi o sin salida WAN/HTTPS),
 *      persistiendo el tiempo offline en EEPROM ante reinicios por WDT y
 *      reportando al reconectarse con cooldown independiente de 30 s.
 * ============================================================================
 */

#include <WiFiS3.h>
#include <WiFiSSLClient.h>
#include <WDT.h>
#include <Arduino_LED_Matrix.h>
#include <EEPROM.h>
#include "secrets.h"  // Credenciales locales en secrets.h (ignorado por Git)

// Direcciones en EEPROM (Flash emulada en Renesas RA4M1) para sobrevivir reinicios por WDT
const int     EEPROM_ADDR_MAGIC   = 0;     // 1 byte: 0xA5 = desconexión activa
const int     EEPROM_ADDR_SEG_OFF = 4;     // 4 bytes (float): segundos acumulados offline
const uint8_t EEPROM_MAGIC_VAL    = 0xA5;

// ============================================================================
// 1. CONFIGURACIÓN DE MODO OPERATIVO
// ============================================================================
// true  = Modo laboratorio/pruebas (latido a Supabase cada 15 s)
// false = Modo producción 24/7     (latido a Supabase cada 5 min - Recomendado)
#define MODO_DIDACTICO true

// ============================================================================
// 2. PINES Y PARÁMETROS TEMPORALES / ANTI-SPAM
// ============================================================================
const uint8_t PIN_OPTO      = 2;  // D2: Colector 4N35 (LOW = Hay luz, HIGH = Corte)
const uint8_t PIN_LED_VERDE = 3;  // D3: Red estable
const uint8_t PIN_LED_ROJO  = 4;  // D4: Corte activo
const uint8_t PIN_ZUMBADOR  = 5;  // D5: Zumbador activo
const uint8_t PIN_BOTON     = 6;  // D6: Push button silenciador (INPUT_PULLUP)

#if MODO_DIDACTICO
  const unsigned long INTERVALO_LATIDO_MS   = 15000UL;   // 15 segundos (solo Supabase)
  const float UMBRAL_MICROCORTE_SEG         = 3.0f;
  const float UMBRAL_APAGON_PROLONGADO_SEG  = 10.0f;
#else
  const unsigned long INTERVALO_LATIDO_MS   = 300000UL;  // 5 minutos (288/día, solo Supabase)
  const float UMBRAL_MICROCORTE_SEG         = 5.0f;
  const float UMBRAL_APAGON_PROLONGADO_SEG  = 60.0f;
#endif

// Filtros Anti-Ruido y Anti-Spam independientes (Luz vs Internet)
const float         DURACION_MIN_CORTE_SEG       = 0.50f;    // Ignorar roces eléctricos < 500 ms
const float         DURACION_MIN_OFFLINE_SEG     = 10.0f;    // Reportar caída de Internet >= 10 s
const unsigned long COOLDOWN_TELEGRAM_CORTE_MS   = 10000UL;  // Cooldown 10 s entre alertas de luz
const unsigned long COOLDOWN_TELEGRAM_WAN_MS     = 30000UL;  // Cooldown 30 s entre alertas de Internet
const unsigned long INTERVALO_REINTENTO_HTTPS_MS = 5000UL;   // Espera no bloqueante entre reintentos TLS
const uint8_t       MAX_FALLOS_RED               = 3;
const uint16_t      CAPACIDAD_COLA               = 100;

// ============================================================================
// 3. ESTRUCTURAS, COLA CIRCULAR OFFLINE Y MATRIZ LED 8x12
// ============================================================================
struct EventoEnergia {
  char tipo_evento[24];
  char estado_red[24];
  float duracion_seg;
  uint32_t cortes_acumulados;
  float uptime_pct;
  bool enviar_telegram;
};

EventoEnergia colaEventos[CAPACIDAD_COLA];
uint16_t colaInicio = 0;
uint16_t colaFin    = 0;
uint16_t colaCount  = 0;

ArduinoLEDMatrix matrix;
WiFiSSLClient sslClient;    // Cliente TLS exclusivo para Supabase
WiFiSSLClient tgSslClient;  // Cliente TLS exclusivo para Telegram (evita colisión de socket)

const uint8_t ICONO_OK[8][12] = {
  {0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,1,0,0},
  {0,0,0,0,0,0,0,0,1,1,0,0},
  {0,0,1,0,0,0,0,1,1,0,0,0},
  {0,0,1,1,0,0,1,1,0,0,0,0},
  {0,0,0,1,1,1,1,0,0,0,0,0},
  {0,0,0,0,1,1,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t ICONO_CORTE[8][12] = {
  {0,0,0,0,0,1,1,0,0,0,0,0},
  {0,0,0,0,0,1,1,0,0,0,0,0},
  {0,0,0,0,0,1,1,0,0,0,0,0},
  {0,0,0,0,0,1,1,0,0,0,0,0},
  {0,0,0,0,0,1,1,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,1,1,0,0,0,0,0},
  {0,0,0,0,0,1,1,0,0,0,0,0}
};

const uint8_t ICONO_OFFLINE[8][12] = {
  {0,0,1,0,0,0,0,0,0,1,0,0},
  {0,0,0,1,0,0,0,0,1,0,0,0},
  {0,0,0,0,1,0,0,1,0,0,0,0},
  {0,0,0,0,0,1,1,0,0,0,0,0},
  {0,0,0,0,0,1,1,0,0,0,0,0},
  {0,0,0,0,1,0,0,1,0,0,0,0},
  {0,0,0,1,0,0,0,0,1,0,0,0},
  {0,0,1,0,0,0,0,0,0,1,0,0}
};

// ============================================================================
// 4. VARIABLES VOLÁTILES (ISR) Y ESTADO GLOBAL
// ============================================================================
volatile bool corteActivoISR        = false;
volatile bool eventoRestauradoISR   = false;
volatile unsigned long tInicioCorte = 0;
volatile unsigned long tFinCorte    = 0;
volatile unsigned long tUltimoISR   = 0;

bool alarmaSilenciada                  = false;
bool estadoZumbador                    = false;
bool wdtActivo                         = false;
bool sinInternetActivo                 = false;
unsigned long tInicioSinInternetMs     = 0;
unsigned long tUltimoLatido            = 0;
unsigned long tUltimoBeep              = 0;
unsigned long tUltimoIntentoWiFi       = 0;
unsigned long tUltimoIntentoHttpsMs    = 0;
unsigned long tUltimoTelegramCorteMs   = 0;
unsigned long tUltimoTelegramWanMs     = 0;
unsigned long tUltimoExitoSupaMs       = 0;
unsigned long tUltimoGuardadoEepromMs  = 0;
unsigned long tArranqueMs              = 0;
uint32_t cortesAcumuladosSesion        = 0;
float tiempoSinLuzSesionSeg            = 0.0f;
uint8_t fallosConsecutivosRed          = 0;

// ============================================================================
// 5. PROTOTIPOS DE FUNCIONES
// ============================================================================
void isrDetectarEnergia();
void refrescarWatchdog();
void mostrarIcono(const uint8_t icono[8][12]);
bool encolarEvento(const char* tipo, const char* estado, float duracion, bool notificarTG);
bool conectarWiFi();
void sincronizarNTP();
void guardarEstadoOfflineEEPROM(float segAcumulados);
void limpiarEstadoOfflineEEPROM();
void marcarInicioSinInternet(unsigned long marcaMs);
bool enviarSupabase(const EventoEnergia& ev);
bool enviarTelegramAlerta(const EventoEnergia& ev);
void procesarColaOffline();
void manejarAlarmaLocal();

// ============================================================================
// 6. RUTINA DE INTERRUPCIÓN POR HARDWARE (ISR EN D2 - < 1 ms)
// ============================================================================
void isrDetectarEnergia() {
  unsigned long ahora = millis();
  if (ahora - tUltimoISR < 25) return;  // Antirrebote rápido (25 ms)
  tUltimoISR = ahora;

  bool sinLuz = (digitalRead(PIN_OPTO) == HIGH);

  if (sinLuz && !corteActivoISR) {
    corteActivoISR = true;
    tInicioCorte   = ahora;
    digitalWrite(PIN_LED_VERDE, LOW);
    digitalWrite(PIN_LED_ROJO, HIGH);
  } else if (!sinLuz && corteActivoISR) {
    corteActivoISR      = false;
    tFinCorte           = ahora;
    eventoRestauradoISR = true;
    digitalWrite(PIN_LED_ROJO, LOW);
    digitalWrite(PIN_LED_VERDE, HIGH);
  }
}

void refrescarWatchdog() {
  if (wdtActivo) {
    WDT.refresh();
  }
}

// ============================================================================
// 7. SETUP (SILENCIOSO EN TELEGRAM — CERO MENSAJES DE ARRANQUE NORMAL)
// ============================================================================
void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(PIN_OPTO, INPUT_PULLUP);
  pinMode(PIN_LED_VERDE, OUTPUT);
  pinMode(PIN_LED_ROJO, OUTPUT);
  pinMode(PIN_ZUMBADOR, OUTPUT);
  pinMode(PIN_BOTON, INPUT_PULLUP);

  digitalWrite(PIN_ZUMBADOR, LOW);
  sslClient.setTimeout(2500);    // Timeout acotado (< WDT 5.5s) para evitar resets por red lenta
  tgSslClient.setTimeout(2500);  // Timeout acotado para Telegram TLS

  matrix.begin();

  // Estado inicial físico
  bool sinLuzInicial = (digitalRead(PIN_OPTO) == HIGH);
  corteActivoISR = sinLuzInicial;
  if (sinLuzInicial) {
    tInicioCorte = millis();
  }
  digitalWrite(PIN_LED_VERDE, !sinLuzInicial);
  digitalWrite(PIN_LED_ROJO, sinLuzInicial);
  mostrarIcono(sinLuzInicial ? ICONO_CORTE : ICONO_OK);

  attachInterrupt(digitalPinToInterrupt(PIN_OPTO), isrDetectarEnergia, CHANGE);

  // Conectar Wi-Fi + NTP ANTES de activar el Watchdog (evita bucles de reset al arrancar)
  bool wifiInicialOk = conectarWiFi();
  if (wifiInicialOk) {
    sincronizarNTP();
  } else {
    marcarInicioSinInternet(millis());
  }

  // Iniciar Hardware Watchdog Timer (~5.5 s en Renesas RA4M1)
  if (WDT.begin(5500)) {
    wdtActivo = true;
    Serial.println(F("[WDT] Watchdog activo (5.5s)."));
  } else {
    Serial.println(F("[WDT] Aviso: Watchdog no disponible."));
  }

  tArranqueMs        = millis();
  tUltimoLatido      = tArranqueMs;
  tUltimoExitoSupaMs = tArranqueMs;

  // Verificar si venimos de un reinicio del Watchdog durante una caída de Internet
  if (wifiInicialOk && EEPROM.read(EEPROM_ADDR_MAGIC) == EEPROM_MAGIC_VAL) {
    float segPrevios = 15.0f;
    EEPROM.get(EEPROM_ADDR_SEG_OFF, segPrevios);
    if (segPrevios < DURACION_MIN_OFFLINE_SEG || isnan(segPrevios) || segPrevios > 604800.0f) {
      segPrevios = 15.0f;
    }
    limpiarEstadoOfflineEEPROM();
    Serial.print(F("[WAN] Recuperado tras reinicio WDT. Tiempo offline acumulado: "));
    Serial.print(segPrevios, 2);
    Serial.println(F(" s"));
    encolarEvento("RECONEXION_RED", "ONLINE_RESTAURADO", segPrevios, true);
  } else if (!sinLuzInicial) {
    // Primer latido silencioso a Supabase (enviar_telegram = false)
    encolarEvento("MUESTREO_OK", "RED_ESTABLE", 0.0f, false);
  }

  Serial.println(F("[SYS] Monitor Edge v2.3 listo (EEPROM WAN + Telegram Cortes/Internet)."));
}

// ============================================================================
// 8. LOOP PRINCIPAL
// ============================================================================
void loop() {
  refrescarWatchdog();

  // 1. Revisar botón silenciador (D6 activo en LOW)
  if (corteActivoISR && digitalRead(PIN_BOTON) == LOW) {
    alarmaSilenciada = true;
    digitalWrite(PIN_ZUMBADOR, LOW);
  }

  // 2. Manejar alarma sonora e indicador visual durante corte
  manejarAlarmaLocal();

  // 3. Procesar restauración de energía capturada por ISR
  if (eventoRestauradoISR) {
    noInterrupts();
    unsigned long inicio = tInicioCorte;
    unsigned long fin    = tFinCorte;
    eventoRestauradoISR  = false;
    interrupts();

    alarmaSilenciada = false;
    digitalWrite(PIN_ZUMBADOR, LOW);

    float duracionSeg = (fin >= inicio) ? ((fin - inicio) / 1000.0f) : 0.0f;

    // Filtrar micro-ruido mecánico menor a 0.50 s para no generar falsas alertas
    if (duracionSeg < DURACION_MIN_CORTE_SEG) {
      Serial.print(F("[FILTRO] Transitorio ignorado (< 0.50s): "));
      Serial.println(duracionSeg, 2);
      mostrarIcono((WiFi.status() == WL_CONNECTED && !sinInternetActivo) ? ICONO_OK : ICONO_OFFLINE);
    } else {
      cortesAcumuladosSesion++;
      tiempoSinLuzSesionSeg += duracionSeg;

      const char* tipo = "CORTE_BREVE";
      if (duracionSeg <= UMBRAL_MICROCORTE_SEG) {
        tipo = "MICROCORTE";
      } else if (duracionSeg >= UMBRAL_APAGON_PROLONGADO_SEG) {
        tipo = "APAGON_PROLONGADO";
      }

      // Cooldown anti-spam exclusivo para cortes eléctricos (10 s)
      unsigned long ahoraEv = millis();
      bool permitirTelegram = (tUltimoTelegramCorteMs == 0) ||
                              (ahoraEv - tUltimoTelegramCorteMs >= COOLDOWN_TELEGRAM_CORTE_MS);
      if (permitirTelegram) {
        tUltimoTelegramCorteMs = ahoraEv;
      }

      Serial.print(F("[CORTE] "));
      Serial.print(tipo);
      Serial.print(F(" | Duracion: "));
      Serial.print(duracionSeg, 2);
      Serial.print(F(" s | Telegram: "));
      Serial.println(permitirTelegram ? F("SI") : F("OMITIDO (cooldown 10s)"));

      encolarEvento(tipo, "RESTAURADA", duracionSeg, permitirTelegram);
      mostrarIcono((WiFi.status() == WL_CONNECTED && !sinInternetActivo) ? ICONO_OK : ICONO_OFFLINE);
    }
  }

  // 4. Generar latido periódico silencioso (SOLO Supabase, NUNCA Telegram)
  unsigned long ahora = millis();
  if (!corteActivoISR && (ahora - tUltimoLatido >= INTERVALO_LATIDO_MS)) {
    tUltimoLatido = ahora;
    encolarEvento("MUESTREO_OK", "RED_ESTABLE", 0.0f, false);
  }

  // 5. Vigilar Internet y sincronizar cola offline con Supabase + Telegram
  procesarColaOffline();
}

// ============================================================================
// 9. FUNCIONES AUXILIARES
// ============================================================================
void mostrarIcono(const uint8_t icono[8][12]) {
  uint8_t bmp[8][12];
  memcpy(bmp, icono, sizeof(bmp));
  matrix.renderBitmap(bmp, 8, 12);
}

void manejarAlarmaLocal() {
  if (corteActivoISR) {
    mostrarIcono(ICONO_CORTE);
    if (!alarmaSilenciada) {
      unsigned long ahora = millis();
      if (ahora - tUltimoBeep >= 500) {
        tUltimoBeep = ahora;
        estadoZumbador = !estadoZumbador;
        digitalWrite(PIN_ZUMBADOR, estadoZumbador ? HIGH : LOW);
      }
    } else {
      digitalWrite(PIN_ZUMBADOR, LOW);
    }
  } else {
    digitalWrite(PIN_ZUMBADOR, LOW);
  }
}

bool encolarEvento(const char* tipo, const char* estado, float duracion, bool notificarTG) {
  if (colaCount >= CAPACIDAD_COLA) {
    colaInicio = (colaInicio + 1) % CAPACIDAD_COLA;
    colaCount--;
  }

  strncpy(colaEventos[colaFin].tipo_evento, tipo, sizeof(colaEventos[colaFin].tipo_evento) - 1);
  colaEventos[colaFin].tipo_evento[sizeof(colaEventos[colaFin].tipo_evento) - 1] = '\0';

  strncpy(colaEventos[colaFin].estado_red, estado, sizeof(colaEventos[colaFin].estado_red) - 1);
  colaEventos[colaFin].estado_red[sizeof(colaEventos[colaFin].estado_red) - 1] = '\0';

  colaEventos[colaFin].duracion_seg      = duracion;
  colaEventos[colaFin].cortes_acumulados = cortesAcumuladosSesion;

  float segOperacion = (millis() - tArranqueMs) / 1000.0f;
  float uptimeSesion = 100.0f;
  if (segOperacion > 0.1f) {
    float ratio = tiempoSinLuzSesionSeg / segOperacion;
    if (ratio > 1.0f) ratio = 1.0f;
    uptimeSesion = 100.0f * (1.0f - ratio);
  }
  colaEventos[colaFin].uptime_pct = uptimeSesion;

  // Blindaje anti-spam: MUESTREO_OK jamás se envía a Telegram; cortes y RECONEXION_RED sí cuando corresponde
  bool esLatidoSilencioso = (strcmp(tipo, "MUESTREO_OK") == 0);
  colaEventos[colaFin].enviar_telegram = (!esLatidoSilencioso && notificarTG);

  colaFin = (colaFin + 1) % CAPACIDAD_COLA;
  colaCount++;
  return true;
}

bool conectarWiFi() {
  Serial.print(F("[WiFi] Conectando a "));
  Serial.println(WIFI_SSID);

  refrescarWatchdog();
  WiFi.disconnect();
  refrescarWatchdog();
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  refrescarWatchdog();

  unsigned long inicio = millis();
  while ((WiFi.status() != WL_CONNECTED || WiFi.localIP() == IPAddress(0, 0, 0, 0)) &&
         (millis() - inicio < 8000UL)) {
    refrescarWatchdog();
    delay(200);
  }

  if (WiFi.status() == WL_CONNECTED && WiFi.localIP() != IPAddress(0, 0, 0, 0)) {
    Serial.print(F("[WiFi] Conectado. IP: "));
    Serial.println(WiFi.localIP());
    fallosConsecutivosRed = 0;
    if (!corteActivoISR && !sinInternetActivo) mostrarIcono(ICONO_OK);
    return true;
  }

  Serial.println(F("[WiFi] Sin conexion o sin IP valida. Modo cola offline activo."));
  if (!corteActivoISR) mostrarIcono(ICONO_OFFLINE);
  return false;
}

void sincronizarNTP() {
  unsigned long t0 = millis();
  unsigned long epoch = WiFi.getTime();
  while (epoch < 1700000000UL && (millis() - t0 < 4000UL)) {
    refrescarWatchdog();
    delay(250);
    epoch = WiFi.getTime();
  }
  if (epoch > 0) {
    Serial.print(F("[NTP] Sincronizado. Epoch: "));
    Serial.println(epoch);
  }
}

void guardarEstadoOfflineEEPROM(float segAcumulados) {
  refrescarWatchdog();
  EEPROM.write(EEPROM_ADDR_MAGIC, EEPROM_MAGIC_VAL);
  EEPROM.put(EEPROM_ADDR_SEG_OFF, segAcumulados);
  refrescarWatchdog();
}

void limpiarEstadoOfflineEEPROM() {
  refrescarWatchdog();
  EEPROM.write(EEPROM_ADDR_MAGIC, 0x00);
  float cero = 0.0f;
  EEPROM.put(EEPROM_ADDR_SEG_OFF, cero);
  refrescarWatchdog();
}

void marcarInicioSinInternet(unsigned long marcaMs) {
  unsigned long ahora = millis();
  if (!sinInternetActivo) {
    sinInternetActivo = true;
    tInicioSinInternetMs = marcaMs;
    tUltimoGuardadoEepromMs = ahora;

    // Si ya había segundos acumulados en EEPROM de un ciclo previo, sumarlos
    float segBase = 12.0f;
    if (EEPROM.read(EEPROM_ADDR_MAGIC) == EEPROM_MAGIC_VAL) {
      float prev = 0.0f;
      EEPROM.get(EEPROM_ADDR_SEG_OFF, prev);
      if (!isnan(prev) && prev > 0.0f && prev < 604800.0f) {
        segBase = prev + 6.0f;
      }
    }
    guardarEstadoOfflineEEPROM(segBase);

    if (!corteActivoISR) {
      mostrarIcono(ICONO_OFFLINE);
    }
    Serial.println(F("[WAN] Sin Internet detectado. Cronometro guardado en EEPROM..."));
  } else if (ahora - tUltimoGuardadoEepromMs >= 5000UL) {
    // Actualizar contador en EEPROM cada 5 s por si ocurre un reinicio de WDT durante WiFi.begin()
    tUltimoGuardadoEepromMs = ahora;
    float segTranscurridos = (ahora >= tInicioSinInternetMs)
                               ? ((ahora - tInicioSinInternetMs) / 1000.0f)
                               : 10.0f;
    if (segTranscurridos < 10.0f) segTranscurridos = 10.0f;
    guardarEstadoOfflineEEPROM(segTranscurridos);
  }
}

void procesarColaOffline() {
  unsigned long ahora = millis();

  // 1. Vigilar caída física de enlace Wi-Fi / DHCP incluso si la cola está vacía
  if (WiFi.status() != WL_CONNECTED || WiFi.localIP() == IPAddress(0, 0, 0, 0)) {
    marcarInicioSinInternet(ahora);
    if (!corteActivoISR && (ahora - tUltimoIntentoWiFi >= 15000UL)) {
      tUltimoIntentoWiFi = ahora;
      if (conectarWiFi()) {
        sincronizarNTP();
        // Si la cola estaba vacía al recuperar Wi-Fi, encolar sonda inmediata para verificar salida real a Internet
        if (colaCount == 0) {
          tUltimoLatido = millis();
          encolarEvento("MUESTREO_OK", "RED_ESTABLE", 0.0f, false);
        }
      }
    }
    return;
  }

  // Si venía sin Internet y ya hay Wi-Fi pero la cola quedó vacía, encolar sonda inmediata
  if (sinInternetActivo && colaCount == 0 && !corteActivoISR) {
    tUltimoLatido = ahora;
    encolarEvento("MUESTREO_OK", "RED_ESTABLE", 0.0f, false);
  }

  if (colaCount == 0 || corteActivoISR) return;

  // Espaciar reintentos HTTPS fallidos (5 s) para no bloquear el lazo principal
  if (fallosConsecutivosRed > 0 && (ahora - tUltimoIntentoHttpsMs < INTERVALO_REINTENTO_HTTPS_MS)) {
    return;
  }

  unsigned long tAntesEnvio = millis();
  tUltimoIntentoHttpsMs = tAntesEnvio;

  EventoEnergia& ev = colaEventos[colaInicio];
  bool okSupa = enviarSupabase(ev);

  if (okSupa) {
    unsigned long ahoraRec = millis();
    tUltimoExitoSupaMs = ahoraRec;

    // 2. Si venía de estar sin Internet, cerrar cronómetro, limpiar EEPROM y encolar RECONEXION_RED
    if (sinInternetActivo) {
      float segOffline = (ahoraRec >= tInicioSinInternetMs)
                           ? ((ahoraRec - tInicioSinInternetMs) / 1000.0f)
                           : 0.0f;
      sinInternetActivo = false;
      tInicioSinInternetMs = 0;
      limpiarEstadoOfflineEEPROM();
      if (!corteActivoISR) mostrarIcono(ICONO_OK);

      if (segOffline >= DURACION_MIN_OFFLINE_SEG) {
        bool permitirTgWan = (tUltimoTelegramWanMs == 0) ||
                             (ahoraRec - tUltimoTelegramWanMs >= COOLDOWN_TELEGRAM_WAN_MS);
        if (permitirTgWan) {
          tUltimoTelegramWanMs = ahoraRec;
        }

        Serial.print(F("[WAN] Internet restaurado tras "));
        Serial.print(segOffline, 2);
        Serial.print(F(" s offline | Telegram: "));
        Serial.println(permitirTgWan ? F("SI") : F("OMITIDO (cooldown 30s)"));

        encolarEvento("RECONEXION_RED", "ONLINE_RESTAURADO", segOffline, permitirTgWan);
      }
    }

    // 3. Enviar alerta a Telegram si corresponde (Corte eléctrico real o RECONEXION_RED)
    if (ev.enviar_telegram && strcmp(ev.tipo_evento, "MUESTREO_OK") != 0) {
      delay(350);
      refrescarWatchdog();

      bool okTg = enviarTelegramAlerta(ev);
      if (!okTg) {
        delay(600);
        refrescarWatchdog();
        enviarTelegramAlerta(ev);
      }
      ev.enviar_telegram = false;
    }

    colaInicio = (colaInicio + 1) % CAPACIDAD_COLA;
    colaCount--;
    fallosConsecutivosRed = 0;
  } else {
    // Falló alcance HTTPS a Supabase (sin salida WAN/ISP aunque haya Wi-Fi local)
    unsigned long marcaInicioFallo = tAntesEnvio;
    if (!sinInternetActivo && tUltimoExitoSupaMs > 0 && tAntesEnvio > tUltimoExitoSupaMs) {
      marcaInicioFallo = tUltimoExitoSupaMs + ((tAntesEnvio - tUltimoExitoSupaMs) / 2UL);
    }
    marcarInicioSinInternet(marcaInicioFallo);
    fallosConsecutivosRed++;
    Serial.print(F("[RED] Fallo consecutivo #"));
    Serial.println(fallosConsecutivosRed);

    if (fallosConsecutivosRed >= MAX_FALLOS_RED) {
      Serial.println(F("[RED] Reiniciando modulo Wi-Fi..."));
      fallosConsecutivosRed = 0;
      conectarWiFi();
    }
  }
}

bool enviarSupabase(const EventoEnergia& ev) {
  refrescarWatchdog();
  if (!sslClient.connect(SUPABASE_HOST, 443)) {
    refrescarWatchdog();
    sslClient.stop();
    Serial.println(F("[SUPA] Error de conexion SSL."));
    return false;
  }
  refrescarWatchdog();

  char payload[220];
  int payloadLen = snprintf(
    payload, sizeof(payload),
    "{\"tipo_evento\":\"%s\",\"estado_red\":\"%s\",\"duracion_seg\":%.2f,\"cortes_acumulados\":%lu,\"uptime_pct\":%.3f}",
    ev.tipo_evento, ev.estado_red, ev.duracion_seg,
    (unsigned long)ev.cortes_acumulados, ev.uptime_pct
  );
  if (payloadLen < 0) payloadLen = 0;
  if (payloadLen >= (int)sizeof(payload)) payloadLen = (int)sizeof(payload) - 1;

  // Envío directo de cabeceras y cuerpo para evitar truncamiento de la API key JWT
  sslClient.print(F("POST "));
  sslClient.print(SUPABASE_PATH);
  sslClient.println(F(" HTTP/1.1"));
  sslClient.print(F("Host: "));
  sslClient.println(SUPABASE_HOST);
  sslClient.print(F("apikey: "));
  sslClient.println(SUPABASE_KEY);
  sslClient.print(F("Authorization: Bearer "));
  sslClient.println(SUPABASE_KEY);
  sslClient.println(F("Content-Type: application/json"));
  sslClient.println(F("Prefer: return=minimal"));
  sslClient.print(F("Content-Length: "));
  sslClient.println(payloadLen);
  sslClient.println(F("Connection: close"));
  sslClient.println();
  sslClient.print(payload);

  unsigned long t0 = millis();
  bool exito = false;
  char linea[64] = {0};

  while ((sslClient.connected() || sslClient.available()) && (millis() - t0 < 3500UL)) {
    refrescarWatchdog();
    if (sslClient.available()) {
      size_t len = sslClient.readBytesUntil('\n', linea, sizeof(linea) - 1);
      linea[len] = '\0';
      if (strstr(linea, "201") != nullptr || strstr(linea, "200") != nullptr || strstr(linea, "204") != nullptr) {
        exito = true;
      }
      break;
    }
    delay(5);
  }

  sslClient.stop();
  refrescarWatchdog();

  if (exito) {
    Serial.println(F("[SUPA] Registro guardado OK."));
  } else {
    Serial.print(F("[SUPA] Sin HTTP 201. Respuesta: "));
    Serial.println(linea[0] ? linea : "Sin respuesta");
  }
  return exito;
}

bool enviarTelegramAlerta(const EventoEnergia& ev) {
  // Jamás enviar latidos periódicos MUESTREO_OK
  if (strcmp(ev.tipo_evento, "MUESTREO_OK") == 0) return false;

  refrescarWatchdog();
  tgSslClient.stop();  // Asegurar socket limpio antes de conectar
  if (!tgSslClient.connect(TG_HOST, 443)) {
    refrescarWatchdog();
    tgSslClient.stop();
    Serial.println(F("[TG] Error de conexion SSL con api.telegram.org."));
    return false;
  }
  refrescarWatchdog();

  char texto[240];
  if (strcmp(ev.tipo_evento, "RECONEXION_RED") == 0) {
    unsigned long totalSeg = (unsigned long)(ev.duracion_seg + 0.5f);
    unsigned long mins = totalSeg / 60UL;
    unsigned long segs = totalSeg % 60UL;
    snprintf(
      texto, sizeof(texto),
      "[WAN] DESCONEXION A INTERNET DETECTADA\\n- Estado: Conexion restaurada (EN LINEA)\\n- Tiempo sin Internet: %lum %lus (%.2f s)\\n- Energia AC: %s",
      mins, segs, ev.duracion_seg,
      corteActivoISR ? "EN CORTE" : "ESTABLE"
    );
  } else {
    snprintf(
      texto, sizeof(texto),
      "[AC] CORTE ELECTRICO DETECTADO\\n- Tipo: %s\\n- Duracion sin luz: %.2f s\\n- Estado actual: Energia restaurada\\n- Cortes en sesion: %lu",
      ev.tipo_evento, ev.duracion_seg, (unsigned long)ev.cortes_acumulados
    );
  }

  char payload[360];
  int payloadLen = snprintf(
    payload, sizeof(payload),
    "{\"chat_id\":\"%s\",\"text\":\"%s\"}",
    TG_CHAT_ID, texto
  );
  if (payloadLen < 0) payloadLen = 0;
  if (payloadLen >= (int)sizeof(payload)) payloadLen = (int)sizeof(payload) - 1;

  // Envío directo de cabeceras y cuerpo para evitar límites de buffer
  tgSslClient.print(F("POST /bot"));
  tgSslClient.print(TG_BOT_TOKEN);
  tgSslClient.println(F("/sendMessage HTTP/1.1"));
  tgSslClient.print(F("Host: "));
  tgSslClient.println(TG_HOST);
  tgSslClient.println(F("Content-Type: application/json"));
  tgSslClient.print(F("Content-Length: "));
  tgSslClient.println(payloadLen);
  tgSslClient.println(F("Connection: close"));
  tgSslClient.println();
  tgSslClient.print(payload);

  unsigned long t0 = millis();
  bool ok = false;
  char statusLine[64] = {0};
  bool statusLeido = false;

  while ((tgSslClient.connected() || tgSslClient.available()) && (millis() - t0 < 3500UL)) {
    refrescarWatchdog();
    if (tgSslClient.available()) {
      char linea[128] = {0};
      size_t len = tgSslClient.readBytesUntil('\n', linea, sizeof(linea) - 1);
      linea[len] = '\0';

      if (!statusLeido) {
        strncpy(statusLine, linea, sizeof(statusLine) - 1);
        statusLeido = true;
        if (strstr(statusLine, "200") != nullptr) {
          ok = true;
          break;
        }
      } else if (!ok && strstr(linea, "\"description\"") != nullptr) {
        Serial.print(F("[TG] Detalle API: "));
        Serial.println(linea);
        break;
      }
    }
    delay(5);
  }

  tgSslClient.stop();
  refrescarWatchdog();

  if (ok) {
    Serial.println(F("[TG] Alerta enviada OK (HTTP 200)."));
  } else {
    Serial.print(F("[TG] Sin confirmacion 200. Respuesta: "));
    Serial.println(statusLine[0] ? statusLine : "Sin respuesta");
  }
  return ok;
}
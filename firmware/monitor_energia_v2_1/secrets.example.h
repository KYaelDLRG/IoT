/*
 * ============================================================================
 * PLANTILLA DE CREDENCIALES - MONITOR DE ENERGÍA EDGE 24/7 (v2.1)
 * ============================================================================
 * INSTRUCCIONES:
 * 1. Copia este archivo en esta misma carpeta con el nombre `secrets.h`.
 * 2. Reemplaza los valores de ejemplo con tus credenciales reales.
 * 3. NUNCA subas `secrets.h` a GitHub (ya está protegido en `.gitignore`).
 * ============================================================================
 */

#ifndef SECRETS_H
#define SECRETS_H

// Red Wi-Fi 2.4 GHz (ESP32-S3 del Arduino UNO R4 WiFi opera en 2.4 GHz)
const char* WIFI_SSID     = "TU_WIFI_SSID";
const char* WIFI_PASS     = "TU_WIFI_PASSWORD";

// Supabase REST API (PostgREST - sin prefijo https:// en SUPABASE_HOST)
const char* SUPABASE_HOST = "tu-proyecto.supabase.co";
const char* SUPABASE_KEY  = "TU_SUPABASE_ANON_KEY";
const char* SUPABASE_PATH = "/rest/v1/telemetria_energia_edge";

// Telegram Bot API
const char* TG_HOST       = "api.telegram.org";
const char* TG_BOT_TOKEN  = "TU_BOT_TOKEN";
const char* TG_CHAT_ID    = "TU_CHAT_ID";

#endif // SECRETS_H

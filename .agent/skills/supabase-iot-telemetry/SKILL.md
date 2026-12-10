---
name: supabase-iot-telemetry
description: >-
  PostgreSQL and Supabase patterns for 24/7 IoT Edge telemetry: idempotent DDL,
  America/Mexico_City timezone analytics, RLS-safe views (security_invoker = true),
  and serverless offline watchdog jobs using pg_cron and pg_net with Telegram alerts.
---

# PostgreSQL & Supabase IoT Telemetry (`supabase-iot-telemetry`)

Use this skill when designing, modifying, or auditing SQL schemas, analytical views, RLS permissions, and `pg_cron` / `pg_net` jobs in `cloud/supabase_schema.sql`.

## 1. Timezone & Storage Standards
- **UTC Storage:** Always store event timestamps as `timestamptz NOT NULL DEFAULT NOW()`.
- **Local Analytics (`America/Mexico_City`):** Every daily grouping (`DATE(...)`), 24h KPI human timestamp, and alert string (`to_char(...)`) MUST explicitly convert via `AT TIME ZONE 'America/Mexico_City'`.
- **Daily Uptime Formula:** Compute real daily uptime over `86400.0` seconds:
  `ROUND((100.0 * (1.0 - LEAST(COALESCE(SUM(duracion_seg) FILTER (WHERE tipo_evento <> 'MUESTREO_OK'), 0), 86400.0) / 86400.0))::numeric, 3)`.

## 2. Security, Views & RLS
- **Invoker Security on Views:** Every view exposed to `anon` or `authenticated` roles MUST declare `WITH (security_invoker = true)` so PostgreSQL 15+ enforces underlying RLS policies instead of bypassing them as view owner.
- **Scoped `SECURITY DEFINER`:** Only background cron functions (e.g., `public.verificar_arduino_offline()`) that invoke `net.http_post` and update internal singleton state (`public.monitor_estado_alerta`) may use `SECURITY DEFINER`.
- **Zero Hardcoded Secrets:** Keep `TU_BOT_TOKEN` and `TU_CHAT_ID` placeholders in versioned SQL files; never commit real Telegram tokens or Supabase keys.

## 3. Serverless Watchdog (`pg_cron` + `pg_net`) & Idempotency
- **Idempotent Scripts:** Use `CREATE EXTENSION IF NOT EXISTS`, `CREATE TABLE IF NOT EXISTS`, `CREATE INDEX IF NOT EXISTS`, `CREATE OR REPLACE VIEW`, `ON CONFLICT (id) DO NOTHING`, and conditionally unschedule existing cron jobs (`WHERE EXISTS (SELECT 1 FROM cron.job WHERE jobname = ...)`).
- **Anti-Spam Singleton State:** Track `offline_notificado` in a single-row table (`id int PRIMARY KEY DEFAULT 1 CHECK (id = 1)`) so an offline device (`> 10 min` without heartbeat) triggers exactly one outage alert and one recovery alert.

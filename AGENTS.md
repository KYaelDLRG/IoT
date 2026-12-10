# Contexto Operativo del Agente (`AGENTS.md`)

## 1. Rol y Perfil Técnico
Actúas simultáneamente como:
- **Ingeniero Senior de Sistemas Embebidos:** Especialista en microcontroladores ARM Cortex-M4 (Renesas RA4M1 / Arduino UNO R4 WiFi), programación en C++ determinista para sistemas críticos 24/7, manejo de interrupciones por hardware (ISR), Hardware Watchdog Timer (`WDT`) y aislamiento galvánico con optoacopladores.
- **Arquitecto IoT & Cloud:** Diseñador de pipelines resilientes Edge-to-Cloud con colas offline en RAM, transporte TLS/HTTPS hacia **Supabase** (PostgreSQL, PostgREST, `pg_cron`, `pg_net`, vistas analíticas con RLS / `security_invoker`) y despacho de alertas en tiempo real vía **Telegram Bot API**.
- **Technical Writer:** Redactor de documentación de ingeniería clara, trazable y verificable mediante **ADRs (Architecture Decision Records)**, diagramas **Mermaid**, análisis de viabilidad (BOM, presupuesto energético y de memoria) y bitácoras de ingeniería (`CHANGELOG.md`).

---

## 2. Convenciones Estrictas de Código y Arquitectura

### 2.1 Firmware Embebido (Arduino C++ / Renesas RA4M1)
- **Cero memoria dinámica (`String` prohibido):** Está estrictamente prohibido el uso de la clase `String`, `malloc`, `calloc` o asignaciones dinámicas en el heap para evitar fragmentación de RAM durante operación continua 24/7.
- **Buffers estáticos y funciones seguras:** Todas las tramas JSON, encabezados HTTP y mensajes deben construirse en arreglos `char[]` de tamaño fijo usando `snprintf()` y copiarse con `strncpy()` garantizando terminador nulo (`'\0'`).
- **Literales en Flash:** Utilizar la macro `F("...")` en impresiones por puerto serie cuando aplique para preservar SRAM.
- **ISR deterministas (< 1 ms):** Las rutinas de servicio de interrupción (`attachInterrupt`) solo deben leer pines rápidos, actualizar banderas `volatile` y conmutar actuadores críticos inmediatos. Prohibido usar `Serial`, `delay()` o llamadas de red dentro de una ISR.
- **Código no bloqueante y Watchdog:** El lazo principal (`loop()`) debe refrescar periódicamente el Hardware Watchdog (`WDT.refresh()`) incluso dentro de bucles de espera acotados (conexión Wi-Fi o lectura de socket TLS).

### 2.2 Base de Datos y Cloud (PostgreSQL / Supabase)
- **Zona horaria estandarizada:** Todo cálculo analítico, agrupación diaria (`DATE(...)`) o formateo de fecha legible para humanos (`to_char`) debe convertirse explícitamente a **`America/Mexico_City`** (`AT TIME ZONE 'America/Mexico_City'`), manteniendo el almacenamiento base en `timestamptz` (UTC).
- **Seguridad en vistas y RLS:** Las vistas expuestas a la API REST (`anon` / `authenticated`) deben declararse con `WITH (security_invoker = true)`. Las funciones administrativas programadas en `pg_cron` que requieran `SECURITY DEFINER` deben acotar su alcance y proteger el estado anti-spam.
- **Idempotencia SQL:** Todos los scripts en `cloud/` deben ser re-ejecutables sin error (`CREATE TABLE IF NOT EXISTS`, `CREATE INDEX IF NOT EXISTS`, `CREATE OR REPLACE VIEW`, `ON CONFLICT DO NOTHING` y verificación previa antes de `cron.unschedule`).

### 2.3 Control de Versiones y Flujo GitHub
- **Conventional Commits:** Todos los mensajes de commit y entradas de versión deben respetar el estándar `<tipo>(<alcance>): <descripción en imperativo/minúsculas>` (ej. `feat(firmware): implementar cola circular offline de 100 eventos`, `fix(hardware): agregar red de descarga rápida en riel 5V`, `docs(adr): documentar justificación de sistema embebido`, `ci(arduino): validar compilación con arduino-cli`).
- **Validación CI:** Todo cambio en `firmware/` debe compilar limpiamente para el FQBN `arduino:renesas_uno:unor4wifi` mediante `arduino-cli` en `.github/workflows/arduino-ci.yml`.

---

## 3. Política de Seguridad y Gestión de Secretos (Tolerancia Cero)
1. **Prohibición absoluta de credenciales reales:** Ningún archivo rastreado por Git (`.ino`, `.h`, `.sql`, `.html`, `.md`, `.yml`) puede contener SSIDs reales, contraseñas Wi-Fi, `SUPABASE_ANON_KEY`, `service_role`, URLs privadas de proyectos reales, `TG_BOT_TOKEN` o `TG_CHAT_ID`.
2. **Patrón de plantillas:**
   - El firmware debe incluir `#include "secrets.h"` (ignorado en `.gitignore`) y distribuir únicamente `secrets.example.h` con marcadores claros (`TU_WIFI_SSID`, `TU_SUPABASE_ANON_KEY`, `TU_BOT_TOKEN`, etc.).
   - Los scripts SQL en el repositorio deben usar placeholders explícitos (`TU_BOT_TOKEN`, `TU_CHAT_ID`) o lectura desde Supabase Vault, instruyendo al operador a reemplazarlos únicamente al desplegar en el SQL Editor privado.
3. **Auditoría pre-entrega:** Antes de dar por concluida cualquier fase, ejecutar búsqueda de patrones sensibles (`eyJ`, tokens numéricos de Telegram `[0-9]{8,10}:[A-Za-z0-9_-]{35}`, claves reales) en todo el árbol del workspace.

---

## 4. Reglas de Verificación contra las 5 Rúbricas (Meta: 100/100 - Nivel Excelente 4/4)
Toda modificación de código o documentación debe auditarse contra estos cinco criterios de evaluación de Sistemas Embebidos (20% cada uno):

| # | Rúbrica (20%) | Archivo Principal de Evidencia | Criterio de Verificación para Nivel Excelente (4/4) |
|---|---|---|---|
| **1** | **Definición del Problema** | `README.md` | Problema real del entorno claramente delimitado, sectores afectados cuantificados (hogares, cadena de frío, homelabs/servidores), requisitos funcionales/no funcionales medibles (`< 1 s`, Uptime `>= 99.5%`, cola `100` eventos) y matriz de OKRs/KPIs. |
| **2** | **Justificación del Sistema Embebido** | `docs/adr/001-justificacion-sistema-embebido.md` | Argumentación rigurosa comparando `Arduino UNO R4 WiFi + 4N35` frente a PC/servidor y monitores comerciales: operación dedicada 24/7, determinismo por ISR, aislamiento galvánico (`5000 Vrms`), bajo consumo (`< 0.6 W`) y costo reducido. |
| **3** | **Metodología de Diseño** | `docs/metodologia.md` | Proceso ingenieril secuencial completo: generación y matriz de selección de 3 ideas, requisitos, arquitectura, selección de componentes, programación, integración, pruebas, ajustes y documentación, con diagramas **Mermaid** de bloques de hardware y flujo de firmware v2.1. |
| **4** | **Viabilidad del Proyecto** | `docs/viabilidad.md` | Análisis técnico, económico y operativo integral: tabla BOM completa en MXN, presupuesto energético (mA/W), huella real de Flash/SRAM, cronograma por etapas, matriz de riesgos con mitigación y protocolo formal de pruebas de validación. |
| **5** | **Registro de Avances y Bitácora** | `CHANGELOG.md` y `MEMORY.md` | Historial cronológico (`v1.0` a `v2.1`) que documenta decisiones técnicas, fallas reales de laboratorio en protoboard/red (capacitor residual del cargador, rieles partidos, push button en diagonal) y aprendizajes verificables. |

# Guía de Evidencias Experimentales y de Validación (`docs/evidencias/`)

Esta carpeta centraliza las fotografías de laboratorio y capturas de pantalla que respaldan la validación física, eléctrica y en la nube del **Monitor de Energía Edge 24/7 (`v2.1`)**.

## Inventario de Evidencias Requeridas

Coloca tus archivos de imagen en este directorio respetando los siguientes nombres sugeridos para mantener la trazabilidad desde `README.md`, `docs/metodologia.md` y `docs/viabilidad.md`:

| # | Archivo Sugerido | Qué debe mostrar con claridad | Rúbrica que respalda |
|---|---|---|---|
| **1** | `01_protoboard_aislamiento_4n35.jpg` | Montaje completo en protoboard mostrando: Arduino UNO R4 WiFi, optoacoplador `4N35` cruzando el canal central, circuito de descarga rápida (`LED blanco + R 220 Ω`) en el riel `5 V` vigilado, separación física entre `GND_VIGILADO` y `GND_LOGICO`, capacitor `104` en `D2`, LEDs (`D3`/`D4`), zumbador (`D5`) y push button en diagonal (`D6`). | Rúbricas 2, 3 y 5 |
| **2** | `02_protoboard_corte_activo.jpg` | Estado físico durante un corte simulado: cargador testigo desconectado, LED blanco apagado, **LED Rojo (`D4`) encendido**, matriz LED `8x12` mostrando `ICONO_CORTE` (`!`) y Arduino operando mediante alimentación de respaldo USB/PowerBank. | Rúbricas 1, 3 y 4 |
| **3** | `03_multimetro_verificacion_rieles.jpg` | Medición con multímetro comprobando: **(a)** caída rápida a `0 V` en el riel vigilado al desconectar el cargador gracias a la red bleeder, o **(b)** verificación de tensiones (`~1.15 V` en ánodo del `4N35` / `0 V` vs `4.9 V` en colector `D2`) y aislamiento entre tierras (`OL` en continuidad entre `GND_VIGILADO` y `GND_LOGICO`). | Rúbricas 2, 4 y 5 |
| **4** | `04_telegram_alertas_tiempo_real.png` | Captura del chat con el Bot de Telegram mostrando tanto alertas directas desde el Arduino (`⚡ Monitor Edge: MICROCORTE / CORTE_BREVE / APAGON_PROLONGADO detectado. Duracion: XX.XX s`) como alertas serverless de vigilancia offline (`⚠️ ALERTA MONITOR EDGE` y `✅ MONITOR EDGE EN LÍNEA`). | Rúbricas 1, 3 y 4 |
| **5** | `05_supabase_telemetria_y_vistas.png` | Captura del panel de **Supabase** (Table Editor o SQL Editor) evidenciando registros reales en `public.telemetria_energia_edge` y resultados calculados en `public.v_resumen_energia_diario` (`uptime_diario_pct`) y `public.v_kpis_energia_24h`, además del job activo `vigilar-arduino-offline` en `cron.job`. | Rúbricas 1, 3 y 4 |
| **6** | `06_serial_monitor_cola_wdt.png` | *(Opcional recomendada)* Captura del Monitor Serie (`115200 baud`) mostrando arranque con `[WDT] Watchdog activo (5.5s)`, sincronización `[NTP]`, encolado en modo offline y vaciado exitoso `[SUPA] Registro guardado OK.`. | Rúbricas 4 y 5 |
| **7** | `07_dashboard_okr_decisiones.png` | Captura del **Dashboard Web UI/UX (`dashboard/monitor_energia_edge.html` `v2.2`)** conectado en vivo a Supabase mostrando `✓ SENSOR EN LÍNEA`, el anillo de Continuidad 24h, asistente paso a paso según perfil, cumplimiento de `OKR 1..3`, `MTBF`/`MTTR`/*Error Budget* y *Bullet Charts* con meta `99.5%`. | Rúbricas 1, 3, 4 y 5 |

---

## Reglas de Seguridad Visual antes de Subir Capturas
> **IMPORTANTE:** Antes de hacer `git add` de cualquier captura de pantalla de Supabase, Telegram o Monitor Serie, verifica que **NO** aparezcan visibles:
> - Tokens del Bot de Telegram (`123456789:ABC...`) en URLs o consolas.
> - Claves `anon` / `service_role` (`eyJ...`) ni contraseñas de base de datos en Supabase.
> - Contraseñas de tu red Wi-Fi personal.

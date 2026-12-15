# Bitácora de Ingeniería y Registro de Avances (`CHANGELOG.md`)

> **Proyecto:** Monitor de Energía Edge 24/7  
> **Rúbrica Asociada:** Rúbrica 5 — Registro de Avances, Iteraciones, Evidencias y Aprendizajes (20%)  
> **Convención:** Basado en [Keep a Changelog](https://keepachangelog.com/es-ES/1.1.0/) y etiquetas de [Conventional Commits](https://www.conventionalcommits.org/es/v1.0.0/).

---

## Resumen Cronológico de Iteraciones y Trazabilidad de Evidencias

| Versión | Etapa / Periodo | Hito Principal Alcanzado | Evidencias Técnicas y Experimentales Vinculadas |
|---|---|---|---|
| **`v1.0.0`** | Semana 1 (Días 1–3) | Montaje base con aislamiento galvánico `4N35` y corrección de rieles partidos en protoboard. | [`docs/evidencias/README.md`](docs/evidencias/README.md) (`01_protoboard_aislamiento_4n35.jpg`, `03_multimetro_verificacion_rieles.jpg`) |
| **`v1.1.0`** | Semana 1–2 (Días 4–6) | Migración de *polling* a interrupción externa por hardware `ISR` en `D2` (`< 1 ms`). | [`monitor_energia_v2_1.ino`](firmware/monitor_energia_v2_1/monitor_energia_v2_1.ino) (`isrDetectarEnergia`, secciones críticas `noInterrupts()`) |
| **`v1.2.0`** | Semana 2 (Días 7–10) | HMI completa (`D3–D6`), botón en diagonal y red *bleeder* (`LED blanco + 220 Ω`) contra latencia capacitiva. | [`docs/evidencias/README.md`](docs/evidencias/README.md) (`02_protoboard_corte_activo.jpg`, pruebas `PV-02` y `PV-03` en [`docs/viabilidad.md`](docs/viabilidad.md)) |
| **`v2.0.0`** | Semana 3 (Días 11–14) | Cliente TLS `WiFiSSLClient` hacia Supabase/Telegram, matriz `8x12` y eliminación total de `String`. | [`docs/evidencias/README.md`](docs/evidencias/README.md) (`04_telegram_alertas_tiempo_real.png`, `06_serial_monitor_cola_wdt.png`) |
| **`v2.1.0`** | Semana 3–4 (Días 15–18) | Cola circular offline (`100` eventos), `WDT 5.5 s`, vistas `America/Mexico_City`, watchdog `pg_cron` y CI/CD. | [`cloud/supabase_schema.sql`](cloud/supabase_schema.sql), [`.github/workflows/arduino-ci.yml`](.github/workflows/arduino-ci.yml) y `05_supabase_telemetria_y_vistas.png` |
| **`v2.2.0`** | Semana 4 (Días 19–20) | Rediseño experto UI/UX del **Centro Web de Decisiones (`monitor_energia_edge.html`)** con OKRs, KPIs (`MTBF`/`MTTR`/`Error Budget`), filtro temporal `Desde/Hasta` en zona CDMX, polling en vivo sin caché y política anti-spam en Telegram. | [`dashboard/monitor_energia_edge.html`](dashboard/monitor_energia_edge.html), [`dashboard/README.md`](dashboard/README.md), prueba `PV-07` y `07_dashboard_okr_decisiones.png` |
| **`v2.4.0`** | Semana 4 (Día 21) | Rastreo extremo a extremo de **desconexiones de Internet, reconexiones (`RECONEXION_RED`) y tiempos offline** en firmware, vista `v_incidentes_conectividad` en Supabase y pestaña/franja WAN en vivo en Dashboard `v2.4`. | [`monitor_energia_v2_1.ino`](firmware/monitor_energia_v2_1/monitor_energia_v2_1.ino), [`supabase_schema.sql`](cloud/supabase_schema.sql) y [`monitor_energia_edge.html`](dashboard/monitor_energia_edge.html) |
| **`v3.0.0`** | Semana 4 (Día 21) | Rediseño completo a **Consola Operativa Condensada y Multi-Gráfico (`v3.0`)** con las skills `frontend-design`, `kpi-dashboard-design` y `data-visualization`: 8 KPIs con sparklines y `P50/P90/P95`, Bento Grid de 5 gráficos SVG interactivos, *cross-filtering* y 3 tablas ordenables (`aria-sort`). | [`dashboard/monitor_energia_edge.html`](dashboard/monitor_energia_edge.html), [`dashboard/README.md`](dashboard/README.md) y [`.agent/skills/`](.agent/skills) |
| **`v3.1.0` / `FW v2.3`** | Semana 4 (Día 22) | **Persistencia `EEPROM` del tiempo sin Internet ante reinicios `WDT`**, doble socket TLS (`sslClient` + `tgSslClient`), mensajes ASCII `[AC]`/`[WAN]` en Firmware `v2.3`, y **filtros contextuales dinámicos WAN/AC + ocultamiento estricto `[hidden]`** en Consola `v3.1`. | [`monitor_energia_v2_1.ino`](firmware/monitor_energia_v2_1/monitor_energia_v2_1.ino), [`monitor_energia_edge.html`](dashboard/monitor_energia_edge.html) y [`dashboard/README.md`](dashboard/README.md) |

---

## [`v3.1.0` / `Firmware v2.3`] — Semana 4 (Diciembre 2026): Persistencia EEPROM Offline ante WDT, Doble Cliente TLS y Filtros Contextuales WAN/AC (Actual)

### Actividades y Decisiones Técnicas Implementadas
- `feat(firmware)`: Actualización de [`monitor_energia_v2_1.ino`](firmware/monitor_energia_v2_1/monitor_energia_v2_1.ino) a **Firmware `v2.3`** incorporando **`#include <EEPROM.h>`** (`guardarEstadoOfflineEEPROM` / `limpiarEstadoOfflineEEPROM`, bandera `0xA5` y acumulador `float` actualizado cada `5 s`) para preservar el tiempo exacto desconectado de Internet incluso si el Hardware Watchdog (`WDT 5.5 s`) reinicia el MCU durante bloqueos prolongados de reconexión Wi-Fi, despachando `RECONEXION_RED` a Supabase y Telegram al recuperar enlace en `setup()`.
- `fix(firmware)`: Separación de dos instancias TLS independientes (**`sslClient`** para Supabase y **`tgSslClient`** para Telegram Bot API) con limpieza previa de socket (`tgSslClient.stop()`), margen de estabilización (`350 ms` / `600 ms`), prefijos ASCII puros (`[WAN]` y `[AC]`), diagnóstico de respuestas `"description"` de Telegram y estimación de punto medio (`tUltimoExitoSupaMs`) cuando cae el ISP con Wi-Fi local activo.
- `feat(dashboard)`: Evolución de [`dashboard/monitor_energia_edge.html`](dashboard/monitor_energia_edge.html) y [`dashboard/README.md`](dashboard/README.md) a **`v3.1`**, agregando filtros contextuales dinámicos de desconexión WAN (**`Todas WAN`**, **`Edge RAM`**, **`Brecha Cloud`**, **`En curso`**) que alternan automáticamente con los filtros de severidad eléctrica según la pestaña activa, además de blindar `[hidden] { display: none !important; }` sobre paneles flexibles.

### Dificultades Encontradas, Ajustes y Aprendizajes (`FW v2.3` / `UI v3.1`)
- **Dificultad (Reinicio por Watchdog durante reconexión Wi-Fi borraba el cronómetro offline en RAM y colisión de socket TLS consecutivo):** Si el router tardaba en responder durante `WiFi.begin()`, un eventual reset de `WDT` reiniciaba `sinInternetActivo = false`, perdiendo la duración previa de la caída; asimismo, abrir una segunda sesión TLS inmediata hacia `api.telegram.org` sobre el mismo `WiFiSSLClient` recién cerrado con Supabase o enviar emojis UTF-8 multibyte podía fallar en el puente ESP32-S3.
  - *Ajuste:* Se respaldó el tiempo offline en `EEPROM` cada `5 s`, se redujo la espera de `conectarWiFi()` a `8 s` con refrescos `WDT` cada `200 ms`, se desacopló `tgSslClient` y se adoptaron etiquetas ASCII `[WAN]`/`[AC]`, logrando entrega confiable de ambas alertas en pruebas reales.
- **Dificultad (Tarjetas con `display: flex` permanecían visibles al cambiar de pestaña):** En CSS, `.chart-card` y `.table-card` definían `display: flex`, sobreescribiendo el estilo predeterminado del navegador para el atributo `hidden`.
  - *Ajuste:* Se declaró `[hidden] { display: none !important; }` globalmente y se conmutaron dinámicamente `#ev-filter-group` y `#conn-filter-group`.

---

## [`v3.0.0`] — Semana 4 (Diciembre 2026): Consola Operativa Condensada y Multi-Gráfico (`Dashboard v3.0`)

### Actividades y Decisiones Técnicas Implementadas
- `chore(skills)`: Incorporación en [`.agent/skills/`](.agent/skills) de las skills verificadas [`frontend-design`](.agent/skills/frontend-design/SKILL.md) (`anthropics/skills`), [`kpi-dashboard-design`](.agent/skills/kpi-dashboard-design/SKILL.md) (`wshobson/agents`) y [`data-visualization`](.agent/skills/data-visualization/SKILL.md) (`anthropics/knowledge-work-plugins`).
- `feat(dashboard)`: Rediseño integral de [`dashboard/monitor_energia_edge.html`](dashboard/monitor_energia_edge.html) a `v3.0` con **cockpit superior compacto (`< 11%` viewport)**, conmutador de densidad (`Condensada` / `Cómoda`), semáforo dual en vivo (`AC 127V` + `Internet WAN` segundo a segundo) y **cinta de 8 KPIs condensados con micro-sparklines SVG** y cálculo estadístico de percentiles **`P50`, `P90` y `P95`**.
- `feat(dashboard)`: Construcción de un motor ligero **100% SVG nativo** (cero librerías externas CDN) que despliega simultáneamente en una **matriz Bento de 12 columnas**: (1) curva dual `Uptime AC` vs `Disponibilidad WAN` con banda SLA `99.500%`, (2) columnas apiladas diarias de severidad desde base cero, (3) **mapa de calor horario `7 días × 24 horas CDMX`**, (4) **histograma operativo de duraciones y dimensionamiento UPS** y (5) **carril dual swimlane (`AC` vs `WAN`)** junto con medidores compactos de `OKR 1..3`.
- `feat(dashboard)`: Implementación de **cross-filtering interactivo** (clic o teclado en puntos/barras/celdas filtra las tablas inferiores) y **ordenamiento accesible por columna (`aria-sort`)** con buscador instantáneo sobre las 3 tablas de auditoría.
- `feat(firmware)`: Habilitación en [`monitor_energia_v2_1.ino`](firmware/monitor_energia_v2_1/monitor_energia_v2_1.ino) de alertas directas por **Telegram** al recuperarse de una **desconexión a Internet (`RECONEXION_RED >= 10 s`)**, reportando el tiempo exacto sin red (`Xm Ys`) y estado de energía AC, con *cooldown* independiente de `30 s`, sonda inmediata al reconectar Wi-Fi con cola vacía y reintento único ante latencia DNS del router (manteniendo cero mensajes en arranque normal y en `MUESTREO_OK`).

---

## [`v2.4.0`] — Semana 4 (Diciembre 2026): Rastreo de Conectividad WAN, Reconexiones y Tiempos Desconectado

### Actividades y Decisiones Técnicas Implementadas
- `feat(firmware)`: Incorporación de cronometraje determinista de pérdida de Internet (`sinInternetActivo`, `tInicioSinInternetMs`, `marcarInicioSinInternet()`) en [`monitor_energia_v2_1.ino`](firmware/monitor_energia_v2_1/monitor_energia_v2_1.ino). Al recuperar enlace con Supabase tras una caída `>= 10 s`, el Arduino encola `RECONEXION_RED` (`estado_red = "ONLINE_RESTAURADO"`, `duracion_seg = segOffline`, `enviar_telegram = false`) sin enviar mensajes a Telegram ni usar memoria dinámica.
- `feat(cloud)`: Creación de la vista [`public.v_incidentes_conectividad`](cloud/supabase_schema.sql) (`WITH (security_invoker = true)`) en zona horaria `America/Mexico_City`, combinando eventos `RECONEXION_RED` (`EDGE_COLA_RAM`) y silencios `> 600 s` detectados mediante `LAG(created_at)` (`BRECHA_CLOUD`), además de aislar explícitamente los cortes eléctricos (`IN ('MICROCORTE', 'CORTE_BREVE', 'APAGON_PROLONGADO')`) en `v_resumen_energia_diario` y `v_kpis_energia_24h` para que las caídas de Wi-Fi nunca afecten el `% Uptime` eléctrico.
- `feat(dashboard)`: Actualización de [`monitor_energia_edge.html`](dashboard/monitor_energia_edge.html) a `v2.4` con franja superior en vivo (`#wan-live-strip`) tri-estado (`CON INTERNET`, `INTERMITENCIA`, `SIN INTERNET`) actualizada segundo a segundo, nueva pestaña **«Conectividad e Internet»** con 4 KPIs WAN (`Estado Actual`, `Disponibilidad WAN %`, `Tiempo Total Desconectado`, `Desconexión Más Larga`), tabla cronológica de caídas/reconexiones integrada al filtro `Desde`–`Hasta` y respaldo transparente en cliente cuando la vista SQL aún no ha sido ejecutada.

---

## [`v2.2.0`] — Semana 4 (Diciembre 2026): Centro Web de Decisiones UI/UX (OKRs & KPIs) y Sincronización en Vivo

### Actividades y Decisiones Técnicas Implementadas
- `feat(dashboard)`: Evolución de [`dashboard/monitor_energia_edge.html`](dashboard/monitor_energia_edge.html) a un **Centro de Decisiones centrado en el usuario** bajo estándares WCAG AA (`ui-ux-pro-max` + `web-design-guidelines`): anillo SVG de continuidad 24h, chips táctiles (`44×44 px`, 100% SVG sin emojis) por perfil (*Cadena de Frío*, *Homelab / IT*, *Hogar Crítico*), revelación progresiva por pestañas sincronizadas en URL (`?vista=...&perfil=...`), glosario interactivo con `popover` nativo, *Bullet Charts* con línea meta `99.500%`, filtros de severidad y exportación `.csv`.
- `feat(dashboard)`: Cálculo prescriptivo en cliente de cumplimiento **`OKR 1..3`** y **6 KPIs ejecutivos**: `Uptime 24h/Periodo`, `Colchón SLA (Error Budget 432 s/día)`, `MTBF`, `MTTR + Corte Máximo`, `Índice de Inestabilidad` y `Salud del Sensor`.
- `feat(dashboard)`: Incorporación de **filtro interactivo por rango de fechas (`Desde` / `Hasta` + atajos `Hoy`, `7 días`, `30 días`, `Todo`)** sincronizado en URL (`?desde=...&hasta=...`), ejecutando consultas PostgREST alineadas a **`America/Mexico_City` (`-06:00`)** para evitar pérdida de cortes nocturnos y recalculando KPIs, gráficas y exportación `.csv` del periodo seleccionado.
- `fix(dashboard)`: Eliminación de lecturas obsoletas por caché HTTP (`cache: "no-store"`, `Cache-Control: no-cache`), auto-refresco predeterminado cada `15 s` (con opción `5 s`), verificación cruzada contra el último `ID` real de `telemetria_energia_edge` y contador vivo segundo a segundo.
- `fix(firmware,cloud)`: Homologación de las columnas `cortes_acumulados` y `uptime_pct` en [`monitor_energia_v2_1.ino`](firmware/monitor_energia_v2_1/monitor_energia_v2_1.ino) y valores `DEFAULT` en [`supabase_schema.sql`](cloud/supabase_schema.sql), más plantilla segura [`supabase_config.example.js`](dashboard/supabase_config.example.js) (`*.local.js` aislado en `.gitignore`).
- `fix(telegram)`: Implementación de **política estricta anti-spam en Telegram** (cero alertas en `setup()`, cero alertas en `MUESTREO_OK`, filtro anti-glitch `>= 0.50 s`, *cooldown* `10 s`, activación de `WDT` posterior a Wi-Fi con `sslClient.setTimeout(2500)` y rearme silencioso con *cooldown* de `30 min` en `verificar_arduino_offline()`), limitando los mensajes exclusivamente a **cortes eléctricos reales** y **estado fuera de línea (`> 10 min`)**.

### Dificultades Encontradas, Ajustes y Aprendizajes (`v2.2`)
- **Dificultad (Sensor transmitiendo pero interfaz mostrando estado anterior / error `400` en PostgREST):** Al añadir un parámetro arbitrario `?_ts=...` para romper caché, PostgREST interpretaba `_ts` como filtro de columna inexistente (`HTTP 400`); además, la tabla en producción exigía `NOT NULL` en `cortes_acumulados` y `uptime_pct`.
  - *Ajuste:* Se utilizó la directiva estándar Fetch `cache: "no-store"` + encabezados `Cache-Control: no-cache` (sin ensuciar la URL de PostgREST) junto con lectura cruzada del último `id` insertado, logrando reflejar `✓ SENSOR EN LÍNEA` en tiempo real cada `15 s`.

### Evidencias Verificables de la Iteración
- Interfaz funcional en [`dashboard/monitor_energia_edge.html`](dashboard/monitor_energia_edge.html), guía en [`dashboard/README.md`](dashboard/README.md), prueba `PV-07` en [`docs/viabilidad.md`](docs/viabilidad.md) y captura `07_dashboard_okr_decisiones.png` en [`docs/evidencias/`](docs/evidencias/README.md).

---

## [`v2.1.0`] — Semana 3–4 (Diciembre 2026): Arquitectura Edge-to-Cloud Resiliente 24/7, Dashboard y CI/CD (Actual)

### Actividades y Decisiones Técnicas Implementadas
- `feat(firmware)`: Implementación de **cola circular estática offline de `100` eventos** (`EventoEnergia colaEventos[100]`, `4,800 bytes` fijos) en SRAM sin uso de memoria dinámica (`0` instancias de `String` o `malloc`) para garantizar operación `24/7` libre de fragmentación de heap.
- `feat(firmware)`: Activación del **Hardware Watchdog Timer (`WDT.begin(5500)`)** nativo del MCU Renesas RA4M1 con refresco estratégico en `loop()` y en bucles acotados de Wi-Fi/SSL, más política de autocuración que reinicia el radio Wi-Fi tras `3` fallos HTTPS consecutivos (`MAX_FALLOS_RED = 3`).
- `feat(firmware)`: Incorporación de doble perfil compilable mediante `#define MODO_DIDACTICO` (`15 s` latido / umbrales `3 s` y `10 s` para demostración en laboratorio vs `5 min` latido / `288` diarios / umbrales `5 s` y `60 s` en producción `24/7`).
- `feat(cloud)`: Despliegue en **Supabase ([`cloud/supabase_schema.sql`](cloud/supabase_schema.sql))** de las vistas analíticas `v_resumen_energia_diario` y `v_kpis_energia_24h` estandarizadas a la zona horaria **`America/Mexico_City`** con `WITH (security_invoker = true)`, calculando el `% Uptime` real sobre `86,400 s`.
- `feat(cloud)`: Programación de vigilancia activa serverless con **`pg_cron` (`*/5 * * * *`) + `pg_net`** (`verificar_arduino_offline()`) y tabla singleton anti-spam `monitor_estado_alerta`, disparando alertas a Telegram cuando el Arduino supera `10 minutos` sin reportar latidos y notificando su reconexión.
- `feat(dashboard)`: Construcción del panel analítico [`dashboard/monitor_energia_edge.html`](dashboard/monitor_energia_edge.html) conectado a las vistas `v_kpis_energia_24h` y `v_resumen_energia_diario` (con modo simulación/demo integrado y configuración local segura sin credenciales hardcodeadas).
- `refactor(security)`: Extracción de credenciales de red, Supabase y Telegram hacia `secrets.h` (protegido por [`.gitignore`](.gitignore)), publicando únicamente la plantilla limpia [`secrets.example.h`](firmware/monitor_energia_v2_1/secrets.example.h).
- `ci(arduino)`: Configuración de flujo de Integración Continua en GitHub Actions ([`.github/workflows/arduino-ci.yml`](.github/workflows/arduino-ci.yml)) que valida compilación limpia con `arduino-cli` para `arduino:renesas_uno:unor4wifi`.

### Dificultades Encontradas, Ajustes y Aprendizajes (`v2.1`)
- **Dificultad (Pérdida de eventos cuando el apagón apaga también el módem doméstico):** En pruebas realistas se comprobó que al cortarse la energía general de una casa/oficina, el módem del proveedor de Internet se apaga inmediatamente, por lo que intentar hacer un `POST` directo en el instante del corte siempre fallaba.
  - *Ajuste:* Se desacopló la captura (productor en RAM) de la transmisión HTTPS (consumidor asíncrono en `procesarColaOffline()`), reteniendo hasta `100` eventos con su duración exacta hasta que el router termina de sincronizar nuevamente con el ISP.
- **Dificultad (Desfase de fechas en cortes nocturnos después de las 18:00 h locales):** PostgreSQL almacena `timestamptz` en UTC (`+6 h` respecto al centro de México), haciendo que cortes ocurridos a las `20:00 h` locales aparecieran contabilizados en el día siguiente.
  - *Ajuste:* Se aplicó conversión explícita `AT TIME ZONE 'America/Mexico_City'` en todas las agrupaciones `DATE(...)` y mensajes `to_char(...)` de Telegram.

### Evidencias Verificables de la Iteración
- Código auditable en [`monitor_energia_v2_1.ino`](firmware/monitor_energia_v2_1/monitor_energia_v2_1.ino#L49-L66), [`supabase_schema.sql`](cloud/supabase_schema.sql#L40-L221) y [`monitor_energia_edge.html`](dashboard/monitor_energia_edge.html).
- Protocolo validado `PV-04`, `PV-05` y `PV-06` en [`docs/viabilidad.md`](docs/viabilidad.md#L101-L110) + capturas `04_telegram_alertas_tiempo_real.png` y `05_supabase_telemetria_y_vistas.png` en [`docs/evidencias/`](docs/evidencias/README.md).

---

## [`v2.0.0`] — Semana 3 (Noviembre–Diciembre 2026): Integración HTTPS Directa con Supabase y Telegram Bot API

### Actividades y Decisiones Técnicas Implementadas
- `feat(firmware)`: Implementación de cliente TLS nativo (`WiFiSSLClient` en puerto `443`) sobre el coprocesador ESP32-S3 del Arduino UNO R4 WiFi para insertar telemetría JSON directamente en la API REST PostgREST de Supabase (`/rest/v1/telemetria_energia_edge`) con cabecera `Prefer: return=minimal`.
- `feat(firmware)`: Despacho directo de notificaciones a **Telegram Bot API** (`/bot<TOKEN>/sendMessage`) al restaurarse el suministro eléctrico, informando clasificación y duración en segundos.
- `feat(firmware)`: Sincronización de reloj por red **NTP** (`WiFi.getTime()`) al establecer conexión Wi-Fi y renderizado de tres estados visuales en la matriz LED integrada `8x12` (`ICONO_OK`, `ICONO_CORTE`, `ICONO_OFFLINE`).

### Dificultades Encontradas, Ajustes y Aprendizajes (`v2.0`)
- **Dificultad (Riesgo de inestabilidad por uso de `String` en peticiones HTTPS):** Las primeras pruebas armando cabeceras HTTP con concatenación de objetos `String` presentaban riesgo de fragmentar los `32 KB` de SRAM tras cientos de latidos TLS.
  - *Ajuste:* Se reescribieron `enviarSupabase()` y `enviarTelegram()` empleando arreglos estáticos `char payload[160..256]` y `char request[512]` formateados con `snprintf()` y verificación estricta de código HTTP `201`/`200`.

### Evidencias Verificables de la Iteración
- Implementación libre de Heap en [`monitor_energia_v2_1.ino`](firmware/monitor_energia_v2_1/monitor_energia_v2_1.ino#L369-L468) y registro en Monitor Serie (`06_serial_monitor_cola_wdt.png`).

---

## [`v1.2.0`] — Semana 2 (Noviembre 2026): HMI Local, Silenciador y Red de Descarga Rápida

### Actividades y Decisiones Técnicas Implementadas
- `feat(hardware)`: Adición de alarma sonora intermitente no bloqueante (`500 ms` con `millis()`) en zumbador activo (`D5`), indicadores luminosos dedicados LED Verde (`D3`) / LED Rojo (`D4`) y botón físico silenciador en `D6` (`INPUT_PULLUP`).
- `fix(hardware)`: Instalación de **capacitor cerámico `104` (`100 nF`)** entre `D2` y `GND_LOGICO` combinado con ventana de antirrebote por software de `25 ms` dentro de la ISR.
- `fix(hardware)`: Incorporación del **circuito de descarga rápida ("bleeder": LED blanco + resistencia de `220 Ω`)** en paralelo sobre el riel vigilado de `5 V`.

### Dificultades Reales de Laboratorio y Aprendizajes Clave (`v1.2`)
1. **Latencia de `4 s` a `12 s` por capacitor residual del cargador testigo:**
   - *Problema observado:* Al desconectar el cargador USB de `127 V AC`, el Arduino tardaba varios segundos en enterarse del corte y los microcortes de `1–3 s` no se detectaban.
   - *Diagnóstico:* El capacitor electrolítico de salida del cargador quedaba cargado porque el LED infrarrojo del `4N35` por sí solo consumía muy poca corriente una vez que la tensión bajaba ligeramente.
   - *Solución y aprendizaje:* El conjunto `LED blanco + R 220 Ω` impuso una carga de descarga rápida (`~9.1 mA`) y además proporcionó confirmación visual directa en el lado primario, reduciendo la caída de tensión a **`< 150 ms`**.
2. **Silenciamiento permanente por orientación del Push Button de 4 pines (`D6`):**
   - *Problema observado:* Al montar el botón táctil en protoboard, el pin `D6` leía `LOW` permanentemente aunque nadie presionara el botón, impidiendo que sonara el zumbador.
   - *Diagnóstico:* Los botones táctiles cuadrados de `6x6 mm` tienen pares de patas internamente unidas de fábrica; conectarlo en pines contiguos del mismo riel cerraba el circuito siempre.
   - *Solución y aprendizaje:* Conectar siempre las **esquinas opuestas (en diagonal)** entre `D6` y `GND_LOGICO`, garantizando conmutación real independientemente de la rotación de `90°`.

### Evidencias Verificables de la Iteración
- Pruebas `PV-02` (Microcorte) y `PV-03` (Silenciador `D6`) en [`docs/viabilidad.md`](docs/viabilidad.md#L106-L107) y fotografía `02_protoboard_corte_activo.jpg` en [`docs/evidencias/`](docs/evidencias/README.md).

---

## [`v1.1.0`] — Semana 1–2 (Noviembre 2026): Migración de Polling a Interrupciones por Hardware (`ISR`)

### Actividades y Decisiones Técnicas Implementadas
- `refactor(firmware)`: Sustitución de lectura secuencial en `loop()` por rutina de servicio de interrupción externa `attachInterrupt(digitalPinToInterrupt(PIN_OPTO), isrDetectarEnergia, CHANGE)` en `D2`.
- `feat(firmware)`: Conmutación inmediata (`< 1 ms`) de LEDs `D3`/`D4` dentro de la propia ISR y protección de lectura de marcas de tiempo `volatile` (`tInicioCorte`, `tFinCorte`) mediante secciones críticas `noInterrupts()` / `interrupts()`.

### Dificultades Encontradas y Aprendizajes (`v1.1`)
- **Aprendizaje de concurrencia embebida:** Llamar `Serial.println()` dentro de una ISR provocaba riesgos de bloqueo en interrupciones UART y degradaba el determinismo. Se estableció la regla arquitectónica estricta (documentada en [`AGENTS.md`](AGENTS.md)) de limitar la ISR exclusivamente a lectura/escritura rápida de pines y banderas `volatile`, delegando clasificación, puerto serie y red al `loop()`.

### Evidencias Verificables de la Iteración
- Rutina `isrDetectarEnergia()` y bloque atómico en [`monitor_energia_v2_1.ino`](firmware/monitor_energia_v2_1/monitor_energia_v2_1.ino#L131-L221).

---

## [`v1.0.0`] — Semana 1 (Noviembre 2026): Prototipo Inicial de Sensado Aislado en Protoboard

### Actividades y Decisiones Técnicas Implementadas
- `feat(hardware)`: Montaje del prototipo base con **Arduino UNO R4 WiFi** y **optoacoplador `4N35`** separando galvánicamente el cargador testigo de `5 V` respecto a la alimentación USB del microcontrolador.
- `test(hardware)`: Primeras pruebas de lectura digital de presencia/ausencia de red eléctrica por Monitor Serie (`115200 baud`).

### Dificultades Reales de Laboratorio y Aprendizajes Clave (`v1.0`)
- **Rieles de alimentación partidos en protoboard de `830` puntos:**
  - *Problema observado:* El optoacoplador no encendía su LED interno y `D2` permanecía fijo en `HIGH` (falso corte continuo) pese a que el cargador entregaba `5.04 V` en la esquina de la protoboard.
  - *Diagnóstico con multímetro:* Se descubrió que los buses laterales (`+` rojo y `-` azul) de la protoboard estaban divididos físicamente a la mitad (entre las columnas 30 y 31).
  - *Solución y aprendizaje:* Se colocaron puentes en la sección lógica conservando **estrictamente separadas** las tierras `GND_VIGILADO` (izquierda/primario del `4N35`) y `GND_LOGICO` (derecha/secundario del Arduino), verificando con multímetro ausencia total de continuidad entre ambas para preservar el aislamiento galvánico de `5000 Vrms`.

### Evidencias Verificables de la Iteración
- Prueba `PV-01` (Continuidad `OL` / `∞ Ω` entre tierras) en [`docs/viabilidad.md`](docs/viabilidad.md#L105) y fotografías `01_protoboard_aislamiento_4n35.jpg` y `03_multimetro_verificacion_rieles.jpg` en [`docs/evidencias/`](docs/evidencias/README.md).

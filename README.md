# ⚡ Monitor de Energía Edge 24/7 (`Firmware v2.3` · `Consola UI/UX v3.1`)
### *Porque el apagón que daña tus equipos casi siempre ocurre cuando nadie está mirando — y apaga también el módem que debía avisarte.*

[![Arduino Firmware CI](https://img.shields.io/badge/CI-arduino--cli%20%7C%20unor4wifi-00979D?logo=arduino&logoColor=white)](.github/workflows/arduino-ci.yml)
[![MCU](https://img.shields.io/badge/MCU-Renesas%20RA4M1%20%2B%20ESP32--S3-0284C7)](#4-arquitectura-edge-to-cloud)
[![Isolation](https://img.shields.io/badge/Aislamiento-4N35%20%7C%205000%20Vrms-16A34A)](docs/adr/001-justificacion-sistema-embebido.md)
[![Cloud](https://img.shields.io/badge/Cloud-Supabase%20PostgreSQL%20%2B%20pg__cron-3ECF8E?logo=supabase&logoColor=white)](cloud/supabase_schema.sql)
[![Dashboard](https://img.shields.io/badge/UI%2FUX-Centro%20de%20Decisiones%20OKR%20%26%20KPI-F59E0B)](dashboard/monitor_energia_edge.html)
[![Alerts](https://img.shields.io/badge/Alertas-Telegram%20Anti--Spam-26A5E4?logo=telegram&logoColor=white)](#alertamiento-inteligente-cero-spam)

> **3:14 a. m.** La energía eléctrica cae en una farmacia local o en un cuarto de servidores. En el mismo segundo se apaga el módem de Internet. A las **5:40 a. m.** la luz regresa. Cuando alguien abre a las **8:00 a. m.**, los focos están encendidos y todo *parece* normal… pero nadie sabe si las vacunas pasaron **12 segundos** o **2 horas y media** fuera de rango térmico, ni cuántos microcortes golpearon el compresor o el arreglo RAID durante la madrugada.

**Monitor de Energía Edge 24/7** cierra ese punto ciego. Es un sistema embebido autónomo construido sobre **Arduino UNO R4 WiFi + Optoacoplador `4N35`** que detecta interrupciones eléctricas en **menos de 1 milisegundo por hardware (`ISR`)**, sigue cronometrando con respaldo propio aunque caiga el Wi-Fi (reteniendo hasta **100 eventos en memoria estática RAM** y persistiendo el tiempo sin Internet en **`EEPROM`** a prueba de reinicios del Watchdog), sincroniza telemetría auditable hacia **Supabase (PostgreSQL)**, vigila desde la nube si el sitio quedó incomunicado (`pg_cron > 10 min`) y traduce los datos en **decisiones claras por perfil** en una **Consola Operativa Condensada Multi-Gráfico (`v3.1`)** y alertas críticas sin spam en **Telegram**.

---

## 1. Definición del Problema (Rúbrica 1)

### 1.1 La Realidad en la Red Eléctrica y la Paradoja del IoT Convencional
En redes de distribución de baja tensión (`127 V AC`) urbanas, periurbanas y comerciales en México, las anomalías eléctricas —**microcortes** (`<= 5 s`), **cortes breves** (`5 s – 60 s`) y **apagones prolongados** (`> 60 s`)— ocurren sin previo aviso y sin dejar rastro verificable para el usuario final.

Los enchufes o sensores "inteligentes" domésticos fracasan ante este problema por tres razones estructurales:
1. **Mueren junto con el apagón:** Al alimentarse directamente de la toma que vigilan y depender del router Wi-Fi doméstico, cuando se va la luz el sensor y el módem se apagan al instante. **El evento nunca se transmite y se pierde.**
2. **Ceguera ante microcortes destructivos:** Un parpadeo de `1.8 s` reinicia servidores NAS/NVR y obliga a compresores de refrigeración a arrancar contra alta presión, quemando bobinados. Sin captura por interrupción de hardware, esos transitorios pasan inadvertidos.
3. **Datos sin contexto para decidir:** Incluso cuando se sabe que "se fue la luz", no existe medición al centésimo de segundo, cálculo diario de disponibilidad (**`% Uptime` sobre `86,400 s`**), tiempo medio entre fallas (**`MTBF`**) ni duración máxima para dimensionar un No-Break/UPS o auditar un SLA (`>= 99.500%`).

### 1.2 Delimitación Precisa del Problema (Alcance de Ingeniería)

| Qué **SÍ** resuelve este Sistema Embebido (Dentro del Alcance) | Qué **NO** pretende ser (Fuera del Alcance) |
|---|---|
| Monitoreo continuo `24/7` de presencia/ausencia de red monofásica (`127 V AC`) mediante fuente testigo `5 V DC` con **aislamiento galvánico óptico de `5000 Vrms` (`4N35`)** y red de descarga rápida (`< 150 ms`). | No es un analizador fiscal trifásico de calidad armónica (THD), factor de potencia ($\cos \varphi$) ni facturación de consumo en kWh. |
| Captura determinista de caída y retorno por **interrupción externa en `D2` (`ISR < 1 ms`)**, alarma local inmediata (LEDs `D3`/`D4`, matriz `8x12` y zumbador `D5`) con **botón físico silenciador (`D6`)**. | No es un sistema UPS de potencia para alimentar electrodomésticos o servidores; respalda únicamente su propia lógica de ultra-bajo consumo (`~0.54 W`, `> 60 h` con un PowerBank estándar). |
| **Cola circular estática en SRAM (`100 eventos`, `0` uso de `String`/Heap) + persistencia en `EEPROM`** que sobrevive caídas totales de Wi-Fi/ISP e incluso reinicios por Watchdog (`WDT`), sincronizando en orden FIFO al volver Internet. | No interviene ni secciona líneas de media tensión ni tableros principales sin interfaz aislada. |
| Analítica localizada en **`America/Mexico_City`** (Supabase), **Consola Operativa Condensada `v3.1` (`8 KPIs con sparklines`, `5 gráficos SVG`, filtro `Desde/Hasta`, *cross-filtering* y CSV)** y **alertas Telegram libres de spam** (en cortes eléctricos `[AC]` `>= 0.50 s`, reconexiones tras caída de Internet `[WAN]` `>= 10 s` y nodo fuera de línea `> 10 min`). | |

### 1.3 ¿A Quién Afecta Directamente?
1. **Cadena de Frío, Farmacias, Clínicas y Comercios Alimentarios:**
   - Vacunas, insulina, reactivos y perecederos dependen de saber con exactitud si un corte nocturno duró `45 segundos` o `48 minutos`, y si existen microcortes repetidos que exijan instalar un protector de compresor con retardo de reconexión (`3–5 min`).
2. **Homelabs, PyMEs, Telecomunicaciones y Servidores Locales (NAS / CCTV):**
   - Arreglos de discos (`RAID`/`ZFS`), bases de datos y grabadores NVR sufren corrupción silenciosa ante cortes breves. Conocer el **`MTBF`**, el **`MTTR`** y el **Corte Máximo** permite dimensionar con evidencia los minutos reales de batería UPS y configurar apagado limpio (*graceful shutdown*).
3. **Hogares con Equipos Críticos o Trabajo Remoto:**
   - Familias con equipos médicos domiciliarios (concentradores de oxígeno, CPAP), sistemas automatizados o teletrabajo que requieren alerta audible en casa (silenciable con un botón durante la noche) y aviso remoto inmediato en el celular si toda la vivienda queda sin energía ni Internet.

---

## 2. Requisitos Medibles de la Solución

### 2.1 Requisitos Funcionales (RF)
- **RF-01 (Captura Determinista por Hardware):** Detectar flancos de caída y restauración en `D2` mediante `attachInterrupt(..., CHANGE)` con filtro antirrebote de `25 ms` y suprimir transitorios mecánicos espurios `< 0.50 s`.
- **RF-02 (HMI Local y Silenciamiento en Sitio):** Conmutar LED Verde (`D3`) y LED Rojo (`D4`) desde la ISR, actualizar íconos en matriz LED `8x12`, modular alarma acústica no bloqueante (`500 ms`) en `D5` y silenciarla manualmente vía botón diagonal en `D6` (`INPUT_PULLUP`).
- **RF-03 (Clasificación Automática y Perfiles Operativos):** Clasificar cada falla restaurada en `MICROCORTE`, `CORTE_BREVE` o `APAGON_PROLONGADO`, soportando perfil de laboratorio (`MODO_DIDACTICO = true`, latido `15 s`) y producción `24/7` (`false`, latido `5 min` = `288/día`).
- **RF-04 (Persistencia Cloud y Consola Web Condensada Multi-Gráfico `v3.1`):** Almacenar telemetría vía HTTPS `POST` en `public.telemetria_energia_edge` (aislando cortes eléctricos de eventos `RECONEXION_RED`) y alimentar [`dashboard/monitor_energia_edge.html`](dashboard/monitor_energia_edge.html) (`v3.1`) con seguimiento de **3 OKRs**, **8 KPIs condensados con micro-sparklines y percentiles `P50/P90/P95`**, **5 gráficos SVG interactivos**, filtros contextuales AC/WAN, rango de fechas `Desde/Hasta` en `America/Mexico_City`, exportación `.csv` y asistente de decisiones por perfil.
- **RF-05 (Alertamiento Inteligente Cero-Spam en Telegram con Doble Cliente TLS):** Notificar por Telegram mediante sockets TLS separados (`sslClient` / `tgSslClient`) **únicamente** ante **(a)** cortes eléctricos reales `[AC]` (`>= 0.50 s`, *cooldown* `10 s`), **(b)** reconexión tras caída de Internet `[WAN]` (`RECONEXION_RED >= 10 s`, *cooldown* independiente `30 s`, con tiempo offline respaldado en `EEPROM` ante reinicios `WDT`) y **(c)** caída prolongada del nodo **`> 10 min` sin señal** detectada desde Supabase (`pg_cron` + `pg_net`, *cooldown* `30 min`).

### 2.2 Requisitos No Funcionales (RNF)
- **RNF-01 (Latencia de Tiempo Real):** Respuesta en ISR **`< 1 ms`**; descarga física del capacitor del cargador testigo **`< 150 ms`** mediante red *bleeder* (`LED blanco + 220 Ω`). Detección física total **`< 1 s`**.
- **RNF-02 (Disponibilidad y Autocuración 24/7):** Meta SLA **`>= 99.500%`** (`<= 432 s/día` de tolerancia), protegida con **Hardware Watchdog Timer (`WDT` `5.5 s`)**, `sslClient.setTimeout(2500)` y reinicio automático del módulo Wi-Fi tras **`3` fallos HTTPS consecutivos**.
- **RNF-03 (Determinismo de Memoria y Resiliencia Offline):** Cola circular fija de **`100` eventos en SRAM** (`~34.2%` de RAM total usada) con **`0` asignaciones dinámicas (`String` / `malloc` prohibidos)**.
- **RNF-04 (Seguridad Eléctrica y de Datos):** Aislamiento óptico **`5000 Vrms`**, cifrado **TLS 1.2/1.3 (`443`)**, vistas SQL con `WITH (security_invoker = true)` y **cero credenciales reales** en Git (`.gitignore` + plantillas `*.example.*`).

---

## 3. Matriz de OKRs y KPIs para Toma de Decisiones

| Objetivo Estratégico (OKR) | Resultados Clave (Key Results) | KPI Verificable en Sistema / Dashboard | Fuente Auditable | Meta Nivel Excelente |
|---|---|---|---|---|
| **O1.** Detectar fallas eléctricas al instante sin exponer al usuario ni al MCU. | **KR1.1:** Captura por interrupción de hardware y extinción rápida de fuente testigo.<br>**KR1.2:** Aislamiento galvánico total entre red AC y lógica digital. | - Tiempo de respuesta ISR (`t_ISR`)<br>- Tiempo de caída física riel `5 V` (`t_det`)<br>- Rigidez dieléctrica entre tierras | `isrDetectarEnergia()` (`D2`) + Multímetro (`PV-01`, `PV-02`) | `t_ISR < 1 ms`<br>`t_det < 150 ms` (`< 1 s`)<br>`5000 Vrms` (`∞ Ω` entre GNDs) |
| **O2.** Garantizar cero pérdida de evidencia aunque el apagón tumbe el Internet. | **KR2.1:** Encolar cortes en SRAM estática sin fragmentar memoria.<br>**KR2.2:** Vigilar externamente caídas prolongadas del nodo. | - Capacidad FIFO offline en borde<br>- Uso dinámico de Heap<br>- Ventana de detección *dead-man switch* | `colaEventos[100]` + `verificar_arduino_offline()` (`pg_cron`) | `100 eventos` (`100%` entrega)<br>`0 bytes` Heap (`0 String`)<br>Alerta offline `> 10 min` |
| **O3.** Transformar la telemetría bruta en decisiones operativas claras `24/7`. | **KR3.1:** Auditar disponibilidad diaria frente al estándar SLA.<br>**KR3.2:** Guiar dimensionamiento de respaldo y protecciones por usuario. | - `% Uptime` (`24h` y diario en CDMX)<br>- *Error Budget* diario (`432 s`)<br>- `MTBF` (horas) y `MTTR` / Corte Máx (`s`) | `v_resumen_energia_diario`, `v_kpis_energia_24h` y Dashboard `v2.2` | SLA `>= 99.500%`<br>Resolución `0.01 s`<br>3 perfiles de decisión + CSV |

---

## 4. Arquitectura Edge-to-Cloud

```mermaid
flowchart LR
    AC["Red 127V AC + Cargador Testigo 5V"] --> BLEED["Red Bleeder Descarga Rápida (LED Blanco + 220 Ω)"]
    BLEED --> OPTO["Optoacoplador 4N35 (Barrera 5000 Vrms)"]
    OPTO -->|"Pin D2 (ISR < 1 ms + Cap 104)"| MCU["Arduino UNO R4 WiFi (Renesas RA4M1 + WDT 5.5s)"]
    UPS["Respaldo 5V USB / PowerBank (> 60 h)"] --> MCU
    BTN["Push Button D6 (Silenciador Diagonal)"] --> MCU
    MCU --> HMI["HMI Local: LEDs D3/D4 + Zumbador D5 + Matriz 8x12"]
    MCU -->|"sslClient -> Cola SRAM (100 slots) + EEPROM WAN"| SUPA["Supabase PostgreSQL (telemetria_energia_edge)"]
    MCU -->|"tgSslClient -> Cortes [AC] (>=0.5s) y Reconexión [WAN] (>=10s)"| TG["Telegram Bot API (Cero Spam)"]
    SUPA --> VIEWS["Vistas Analíticas CDMX (Diario, 24h, Conectividad)"]
    SUPA -->|"pg_cron (5 min) -> Solo Fuera de Línea (> 10 min)"| TG
    VIEWS --> DASH["Consola Operativa Condensada v3.1 (8 KPIs, 5 Gráficos SVG, CSV)"]
```

---

## 5. Trazabilidad Directa con las 5 Rúbricas de Evaluación (100/100)

Cada criterio de evaluación de **Sistemas Embebidos (20% c/u)** cuenta con evidencia documental y código verificable dedicado:

| # | Criterio de Rúbrica | Peso | Documento / Evidencia Principal | Resumen de Cobertura Nivel Excelente (4/4) |
|---|---|---|---|---|
| **1** | **Definición clara del problema** | **20%** | **[`README.md`](README.md)** *(este documento)* | Necesidad real contextualizada, tabla de alcance/exclusiones, 3 sectores afectados y requisitos medibles con matriz OKR/KPI. |
| **2** | **Justificación del sistema embebido** | **20%** | **[`docs/adr/001-justificacion-sistema-embebido.md`](docs/adr/001-justificacion-sistema-embebido.md)** | Comparativa cuantitativa vs. PC/SO y monitores comerciales; dedicación 24/7 (`WDT`), `32 KB` SRAM sin Heap, mapeo GPIO sensores/actuadores y tiempo real `ISR < 1 ms`. |
| **3** | **Metodología de diseño** | **20%** | **[`docs/metodologia.md`](docs/metodologia.md)** | Secuencia completa de 8 fases: matriz ponderada de 3 ideas, requisitos, arquitectura, cálculos del `4N35`/bleeder, diagramas **Mermaid** de hardware y flujo `v2.1`, pruebas, ajustes y CI. |
| **4** | **Viabilidad de la solución** | **20%** | **[`docs/viabilidad.md`](docs/viabilidad.md)** | Huella Flash (`32.2%`) / SRAM (`34.2%`), balance en `mA`/`W` (`108.8 mA` normal, `~60.6 h` autonomía), BOM en México (`$889.00 MXN`), OPEX `$0`, cronograma, riesgos y pruebas `PV-01..PV-07`. |
| **5** | **Registro de avances** | **20%** | **[`CHANGELOG.md`](CHANGELOG.md)** y **[`MEMORY.md`](MEMORY.md)** | Bitácora cronológica (`Semana 1` a `Semana 4`, `v1.0.0` $\rightarrow$ `v3.1.0`), dificultades reales de protoboard/sockets TLS/EEPROM WDT, aprendizajes, ajustes y vínculo a [`docs/evidencias/`](docs/evidencias/README.md). |

---

## 6. Estructura del Repositorio

```text
IoT/
├── .agent/skills/                                  # Skills de ingeniería (Embebidos, Arduino CLI, Supabase, ADRs, UI/UX, Storytelling)
├── .github/workflows/arduino-ci.yml                # CI en GitHub Actions: compilación automática con arduino-cli (unor4wifi)
├── AGENTS.md                                       # Reglas operativas, convenciones C++ determinista / SQL y política cero secretos
├── MEMORY.md                                       # Memoria viva de hardware, firmware v2.3, Consola v3.1 y aprendizajes
├── README.md                                       # [Rúbrica 1] Narrativa del problema, alcance, requisitos, OKRs/KPIs y despliegue
├── CHANGELOG.md                                    # [Rúbrica 5] Historial cronológico v1.0.0 -> v3.1.0, fallas reales y evidencias
├── firmware/
│   └── monitor_energia_v2_1/
│       ├── monitor_energia_v2_1.ino                # Firmware v2.3 (ISR < 1 ms, WDT 5.5s, EEPROM WAN, Doble TLS, Cola 100)
│       ├── secrets.example.h                       # Plantilla pública de credenciales (copiar a secrets.h local)
│       └── sketch.json                             # Metadatos FQBN (arduino:renesas_uno:unor4wifi) para Arduino IDE / CLI
├── cloud/
│   └── supabase_schema.sql                         # DDL idempotente, vistas America/Mexico_City (AC + WAN) y watchdog pg_cron
├── dashboard/
│   ├── monitor_energia_edge.html                   # Consola Operativa Condensada v3.1 (8 KPIs, 5 Gráficos SVG, Cross-Filter, CSV)
│   ├── supabase_config.example.js                  # Plantilla de conexión local para el navegador (copiar a *.local.js)
│   └── README.md                                   # Guía de arquitectura UX, accesibilidad WCAG AA y uso seguro
└── docs/
    ├── adr/
    │   └── 001-justificacion-sistema-embebido.md   # [Rúbrica 2] ADR formal justificando el sistema embebido + 4N35
    ├── metodologia.md                              # [Rúbrica 3] Metodología de diseño de 8 fases + Diagramas Mermaid
    ├── viabilidad.md                               # [Rúbrica 4] Viabilidad técnica, económica ($889 MXN) y protocolo PV-01..PV-07
    └── evidencias/
        └── README.md                               # Inventario y guía de evidencias fotográficas y capturas del sistema
```

---

## 7. Guía Rápida de Puesta en Marcha

### Paso 1 · Desplegar Base de Datos y Watchdog en Supabase
1. Crea un proyecto en **Supabase** y abre el **SQL Editor**.
2. Pega el contenido de [`cloud/supabase_schema.sql`](cloud/supabase_schema.sql).
3. En `public.verificar_arduino_offline()`, reemplaza únicamente en tu editor privado `TU_BOT_TOKEN` y `TU_CHAT_ID` por los de tu Bot de Telegram y ejecuta el script.

### Paso 2 · Configurar y Subir el Firmware al Arduino UNO R4 WiFi
1. Crea tu archivo local de credenciales (protegido automáticamente por [`.gitignore`](.gitignore)):
   ```bash
   cp firmware/monitor_energia_v2_1/secrets.example.h firmware/monitor_energia_v2_1/secrets.h
   ```
2. Completa en `secrets.h` tu red Wi-Fi `2.4 GHz`, host/`anon key` de Supabase y credenciales de Telegram.
3. En [`monitor_energia_v2_1.ino`](firmware/monitor_energia_v2_1/monitor_energia_v2_1.ino#L27), elige `#define MODO_DIDACTICO true` (`15 s` para pruebas) o `false` (`5 min` para operación `24/7`).
4. Abre `monitor_energia_v2_1.ino` en **Arduino IDE 2.x** (seleccionando la placa **Arduino UNO R4 WiFi**) o compila/sube por CLI:
   ```bash
   arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi firmware/monitor_energia_v2_1
   arduino-cli upload -p COM3 --fqbn arduino:renesas_uno:unor4wifi firmware/monitor_energia_v2_1
   ```

### Paso 3 · Abrir la Consola Operativa Condensada (`v3.1`)
1. Copia la plantilla local del Dashboard (ignorada por Git) o usa el botón **«Conexión»** en pantalla:
   ```bash
   cp dashboard/supabase_config.example.js dashboard/supabase_config.local.js
   ```
2. Abre [`dashboard/monitor_energia_edge.html`](dashboard/monitor_energia_edge.html) en tu navegador, elige tu perfil (**Cadena de Frío**, **Homelab / IT** u **Hogar Crítico**) y consulta en tiempo real tus OKRs, KPIs y recomendaciones operativas.

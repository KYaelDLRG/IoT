# Metodología de Diseño e Ingeniería del Sistema (`docs/metodologia.md`)

> **Proyecto:** Monitor de Energía Edge 24/7 (`v2.1`)  
> **Rúbrica Asociada:** Rúbrica 3 — Metodología de Diseño del Sistema Embebido (20%)

Este documento detalla el proceso sistemático e iterativo seguido desde la concepción y selección del problema hasta la validación experimental en hardware, nube y mensajería instantánea.

---

## Fase 1: Generación y Selección de Ideas (Matriz Multicriterio)

Se plantearon inicialmente **tres propuestas de sistemas embebidos IoT** orientadas a resolver problemáticas reales del entorno doméstico, académico y productivo:

1. **Idea A — Monitor de Energía Eléctrica Edge 24/7 con Aislamiento Galvánico y Alertas Resilientes:** Nodo vigilante de microcortes y apagones con respuesta en tiempo real por ISR, cola offline en RAM, analítica de Uptime en Supabase y alertas duales en Telegram.
2. **Idea B — Sistema Automatizado de Riego Urbano por Humedad Capacitiva:** Control de electroválvula según humedad de sustrato con reporte horario a la nube.
3. **Idea C — Monitor Ambiental de Aula/Oficina (`CO2`, Temperatura y Humedad):** Estación informativa en escritorio con pantalla OLED y registro histórico en base de datos.

### Matriz Ponderada de Selección (Escala 1 a 5)

| Criterio de Evaluación | Peso | Idea A: Monitor Energía Edge 24/7 | Idea B: Riego Automatizado | Idea C: Monitor Ambiental Aula |
|---|---|---|---|---|
| **Impacto y urgencia del problema real** | 25% | **5** (`1.25`) | 3 (`0.75`) | 3 (`0.75`) |
| **Exigencia de Tiempo Real / ISR determinista** | 25% | **5** (`1.25`) | 2 (`0.50`) | 1 (`0.25`) |
| **Rigor electrónico (aislamiento, protección, WDT)** | 20% | **5** (`1.00`) | 4 (`0.80`) | 2 (`0.40`) |
| **Viabilidad económica y de pruebas reproducibles** | 15% | **5** (`0.75`) | 3 (`0.45`) | 4 (`0.60`) |
| **Integración Cloud + Resiliencia Offline** | 15% | **5** (`0.75`) | 3 (`0.45`) | 4 (`0.60`) |
| **Calificación Total Ponderada** | **100%** | **5.00 / 5.00 (Seleccionada)** | **2.95 / 5.00** | **2.60 / 5.00** |

**Justificación de la selección:** La **Idea A** aprovecha al máximo las capacidades específicas de un sistema embebido (interrupciones externas sub-milisegundo, Hardware Watchdog, aislamiento galvánico `4N35` y gestión determinista de memoria durante caídas simultáneas de energía e Internet), además de permitir pruebas destructivas/funcionales 100% reproducibles en laboratorio simulando microcortes reales.

---

## Fase 2: Especificación de Requisitos y Parámetros de Diseño

Se tradujo la necesidad del usuario en especificaciones cuantificables verificadas en firmware y SQL:
- **Latencia de captura:** `< 1 ms` en rutina ISR (`D2`) con filtro antirrebote por software de `25 ms` + filtro pasivo RC/cerámico `100 nF` (`104`).
- **Extinción física del riel vigilado:** `< 150 ms` al desconectar `127 V AC` (eliminando el retardo residual del cargador testigo).
- **Perfiles temporales compilables (`MODO_DIDACTICO`):**
  - *Didáctico (`true`):* Heartbeat `15 s`, Microcorte `<= 3.0 s`, Apagón prolongado `>= 10.0 s`.
  - *Producción 24/7 (`false`):* Heartbeat `300 s` (`5 min`), Microcorte `<= 5.0 s`, Apagón prolongado `>= 60.0 s`.
- **Tolerancia a fallos:** Cola circular estática `CAPACIDAD_COLA = 100`, reconexión Wi-Fi cada `15 s`, reinicio de interfaz de red tras `MAX_FALLOS_RED = 3` y `WDT` a `5,500 ms`.
- **Vigilancia externa:** Alerta serverless en Supabase si `NOW() - MAX(created_at) > 10 minutos`.

---

## Fase 3: Diseño de Arquitectura Hardware y Cloud

### 3.1 Diagrama de Bloques de Hardware (Aislamiento Galvánico y Dominios de Energía)

```mermaid
flowchart LR
    subgraph DOM_AC["Dominio Vigilado (Sin Respaldo - Red Eléctrica)"]
        TOMA["Toma 127V AC"] --> CARG["Cargador Testigo 5V DC"]
        CARG --> BLEED["Circuito Descarga Rápida (LED Blanco + R 220 Ω)"]
        BLEED --> R_OPTO["Resistencia Limitadora 330 Ω"]
        R_OPTO --> LED_IR["Ánodo/Cátodo LED IR (Pines 1-2 Opto 4N35)"]
        LED_IR --> GND_V["GND_VIGILADO (Aislado)"]
    end

    LED_IR -. "Aislamiento Óptico 5000 Vrms" .-> FOTO_TR

    subgraph DOM_MCU["Dominio Lógico Respaldado (Arduino UNO R4 WiFi)"]
        UPS["Fuente 5V USB con Respaldo / PowerBank"] --> RA4M1["MCU Renesas RA4M1 + Coprocesador ESP32-S3"]
        FOTO_TR["Colector/Emisor Fototransistor (Pines 5-4 Opto 4N35)"] -->|"Pin D2 (INPUT_PULLUP)"| RA4M1
        CAP104["Capacitor Cerámico 104 (100 nF a GND_LOGICO)"] --- FOTO_TR
        BTN["Push Button Silenciador (Conexión Diagonal)"] -->|"Pin D6 (INPUT_PULLUP)"| RA4M1
        RA4M1 -->|"Pin D3 + R 220 Ω"| LED_G["LED Verde (Red Estable)"]
        RA4M1 -->|"Pin D4 + R 220 Ω"| LED_R["LED Rojo (Corte Activo)"]
        RA4M1 -->|"Pin D5"| BUZZ["Zumbador Activo 5V"]
        RA4M1 --> MAT["Matriz LED Integrada 8x12"]
        RA4M1 --- GND_L["GND_LOGICO (Separado de GND_VIGILADO)"]
    end

    subgraph DOM_CLOUD["Dominio Cloud, Mensajería & Centro de Decisiones (HTTPS / TLS 443)"]
        RA4M1 ==>|"POST /rest/v1/telemetria_energia_edge"| SUPA["Supabase PostgreSQL + pg_cron + pg_net"]
        RA4M1 ==>|"POST /botTOKEN/sendMessage"| TG["Telegram Bot API"]
        SUPA ==>|"Alerta Offline > 10 min"| TG
        SUPA ==>|"REST SELECT (security_invoker)"| DASH["Dashboard UI/UX v2.2 (OKRs, KPIs y Decisiones)"]
    end
```

### 3.2 Mapa de Pines del Microcontrolador (`Arduino UNO R4 WiFi`)

| Pin MCU | Componente Conectado | Modo GPIO | Nivel Activo | Función en el Sistema |
|---|---|---|---|---|
| `D2` | Colector `4N35` (Pin 5) + Cap `104` a `GND_LOGICO` | `INPUT_PULLUP` (`ISR CHANGE`) | `LOW` = Con luz<br>`HIGH` = Corte | Entrada crítica de interrupción externa por hardware. |
| `D3` | Ánodo LED Verde + `R 220 Ω` a `GND_LOGICO` | `OUTPUT` | `HIGH` | Indicador visual permanente de suministro eléctrico normal. |
| `D4` | Ánodo LED Rojo + `R 220 Ω` a `GND_LOGICO` | `OUTPUT` | `HIGH` | Indicador visual inmediato de corte eléctrico activo (conmutado en ISR). |
| `D5` | Positivo (`+`) Zumbador Activo `5 V` | `OUTPUT` | `HIGH` (`500 ms` toggle) | Alarma sonora intermitente no bloqueante durante el corte. |
| `D6` | Push Button de 4 pines (cableado en diagonal a `GND_LOGICO`) | `INPUT_PULLUP` | `LOW` (presionado) | Silenciador manual local de alarma acústica durante un apagón. |

---

## Fase 4: Selección y Dimensionamiento de Componentes

1. **Microcontrolador (`Arduino UNO R4 WiFi`):** Elegido por integrar en una sola placa el MCU determinista **Renesas RA4M1** (con `WDT` por hardware e interrupciones en `D2`), el módulo **ESP32-S3** con soporte nativo **TLS (`WiFiSSLClient`)** para conectar directamente a Supabase/Telegram sin gateway intermedio, y la **matriz LED `8x12`** para diagnóstico visual instantáneo (`OK`, `!`, `X`).
2. **Optoacoplador `4N35` (DIP-6):** Relación de transferencia de corriente (`CTR >= 100%`) y aislamiento `5000 Vrms`. Con `5 V` en el primario y `R = 330 Ω`, la corriente del LED infrarrojo es:
   $$I_F = \frac{5.0\text{ V} - 1.2\text{ V}}{330\ \Omega} \approx 11.5\text{ mA}$$
   Esto satura sólidamente el fototransistor (`V_CE(sat) < 0.3 V`, leído como `LOW` lógico en `D2`), manteniéndose muy por debajo del máximo absoluto (`60 mA`) para garantizar vida útil continua `24/7`.
3. **Red de Descarga Rápida (`LED Blanco + R 220 Ω`):** Drena `I_bleed = (5.0 V - 3.0 V) / 220 Ω ≈ 9.1 mA` adicionales del capacitor de salida del cargador testigo, forzando el colapso del riel en `< 150 ms` al cortarse la corriente alterna y sirviendo a la vez como testigo luminoso primario.
4. **Capacitor Cerámico `104` (`100 nF`):** Actúa junto con la resistencia `INPUT_PULLUP` interna (`~20 kΩ – 50 kΩ`, $\tau \approx 2\text{ a }5\text{ ms}$) filtrando picos de alta frecuencia inducidos en los cables de protoboard antes de disparar la ISR.

---

## Fase 5: Diseño y Programación del Firmware (`v2.1`)

El firmware se diseñó bajo el patrón **Foreground/Background (ISR + Superloop cooperativo no bloqueante)** con cola circular productora-consumidora.

### Diagrama de Flujo del Firmware `v2.1`

```mermaid
flowchart TD
    BOOT(["Encendido / Reset MCU"]) --> SETUP["setup(): Configurar GPIOs, Matriz 8x12, Estado inicial D2"]
    SETUP --> ATTACH["Habilitar attachInterrupt(D2, isrDetectarEnergia, CHANGE)"]
    ATTACH --> WIFI_INIT["Conectar Wi-Fi (timeout 10s con WDT.refresh) + Sincronizar NTP"]
    WIFI_INIT --> WDT_ON["Activar Hardware Watchdog WDT.begin(5500 ms)"]
    WDT_ON --> LOOP["loop(): WDT.refresh()"]

    subgraph ISR_CTX["Contexto Asíncrono de Interrupción (Pin D2 - < 1 ms)"]
        INT_PIN(["Cambio de flanco en D2"]) --> DEBOUNCE{"¿ahora - tUltimoISR >= 25 ms?"}
        DEBOUNCE -- "No" --> ISR_RET(["Ignorar rebote"])
        DEBOUNCE -- "Sí" --> READ_D2{"¿D2 == HIGH (Sin Luz)?"}
        READ_D2 -- "Sí y !corteActivoISR" --> SET_CUT["corteActivoISR = true\ntInicioCorte = ahora\nLED Verde OFF / LED Rojo ON"]
        READ_D2 -- "No y corteActivoISR" --> SET_REST["corteActivoISR = false\ntFinCorte = ahora\neventoRestauradoISR = true\nLED Rojo OFF / LED Verde ON"]
    end

    LOOP --> CHK_BTN{"¿corteActivoISR y Botón D6 == LOW?"}
    CHK_BTN -- "Sí" --> MUTE["alarmaSilenciada = true\nZumbador LOW"]
    CHK_BTN -- "No" --> ALARM
    MUTE --> ALARM["manejarAlarmaLocal(): Matriz ICONO_CORTE y Beep 500ms si no silenciada"]

    ALARM --> CHK_REST{"¿eventoRestauradoISR == true?"}
    CHK_REST -- "Sí" --> CALC["Sección crítica noInterrupts():\nduracionSeg = (tFinCorte - tInicioCorte) / 1000.0\nClasificar: MICROCORTE / CORTE_BREVE / APAGON_PROLONGADO"]
    CALC --> ENQ_CUT["encolarEvento(tipo, RED_ESTABLE, duracionSeg, enviar_telegram=true)"]
    ENQ_CUT --> CHK_HB
    CHK_REST -- "No" --> CHK_HB{"¿!corteActivoISR y tiempo >= INTERVALO_LATIDO?"}

    CHK_HB -- "Sí" --> ENQ_HB["encolarEvento(MUESTREO_OK, RED_ESTABLE, 0.0, enviar_telegram=false)"]
    ENQ_HB --> QUEUE
    CHK_HB -- "No" --> QUEUE{"procesarColaOffline(): ¿colaCount > 0?"}

    QUEUE -- "No" --> LOOP
    QUEUE -- "Sí" --> WIFI_OK{"¿Wi-Fi Conectado?"}
    WIFI_OK -- "No" --> RETRY_W["Reintentar Wi-Fi + NTP cada 15s (no bloqueante)"] --> LOOP
    WIFI_OK -- "Sí" --> POST_SUPA{"enviarSupabase(ev) HTTPS 201?"}
    POST_SUPA -- "Sí" --> CHK_TG{"¿ev.enviar_telegram?"}
    CHK_TG -- "Sí" --> POST_TG["enviarTelegram(ev) HTTPS"] --> POP["Avanzar colaInicio (FIFO), colaCount--, fallos=0"] --> LOOP
    CHK_TG -- "No" --> POP
    POST_SUPA -- "No" --> FAIL_INC["fallosConsecutivosRed++"] --> CHK_3{"¿fallos >= 3?"}
    CHK_3 -- "Sí" --> RST_WIFI["Reiniciar módulo Wi-Fi (conectarWiFi)"] --> LOOP
    CHK_3 -- "No" --> LOOP
```

---

## Fase 6: Integración Cloud, Seguridad, Vigilancia Serverless y Dashboard UI/UX

Se diseñó el esquema SQL idempotente en [`cloud/supabase_schema.sql`](../cloud/supabase_schema.sql) junto con la capa de presentación prescriptiva en [`dashboard/monitor_energia_edge.html`](../dashboard/monitor_energia_edge.html) articulando cinco componentes:
1. **Ingesta indexada:** Tabla `public.telemetria_energia_edge` con índice B-Tree compuesto `(created_at DESC, tipo_evento)` para acelerar consultas de ventana temporal (`24 h` y agrupaciones diarias).
2. **Analítica localizada (`America/Mexico_City`):** Vistas `v_resumen_energia_diario`, `v_kpis_energia_24h` y `v_incidentes_conectividad` configuradas con `WITH (security_invoker = true)` para aislar cortes eléctricos frente a caídas de Internet WAN sin exponer privilegios de propietario.
3. **Control de estado Anti-Spam:** Tabla singleton `public.monitor_estado_alerta` (`CHECK (id = 1)`) que almacena si ya se notificó una caída prolongada del nodo.
4. **Watchdog en la Nube (`pg_cron` + `pg_net`) y Persistencia `EEPROM` en el Borde (`Firmware v2.3`):** Tarea programada `vigilar-arduino-offline` (`*/5 * * * *`) que alerta si el nodo supera `> 10 min` sin señal, complementada en el Arduino con respaldo en `EEPROM` cada `5 s` y doble cliente TLS (`sslClient` / `tgSslClient`) que reporta `[WAN] DESCONEXION A INTERNET DETECTADA` al reconectarse tras caídas `>= 10 s` incluso si ocurrió un reinicio por `WDT`.
5. **Consola Operativa Condensada Multi-Gráfico (`v3.1`):** Interfaz web responsiva sin dependencias externas que traduce las vistas SQL en **cumplimiento de OKRs (`O1..O3`)**, **8 KPIs con micro-sparklines y percentiles (`P50/P90/P95`)**, **5 gráficos SVG interactivos** (curva dual AC/WAN, columnas apiladas, mapa de calor `7×24 CDMX`, histograma UPS y carril dual swimlane), filtros contextuales AC/WAN, *cross-filtering*, tablas ordenables (`aria-sort`) y exportación `.csv`.

---

## Fase 7: Pruebas de Integración, Depuración y Ajustes en Laboratorio

Durante la integración física en protoboard se ejecutaron ciclos de prueba-diagnóstico-ajuste que elevaron el sistema hasta la versión `v2.1`:
1. **Ajuste de descarga del riel primario:** Se detectó con multímetro que el cargador testigo retenía voltaje por varios segundos tras desconectarlo de `127 V AC`. Se diseñó e integró la etapa *bleeder* (`LED blanco + 220 Ω`), logrando detección instantánea y precisa de microcortes de hasta `1 s`.
2. **Corrección topológica en protoboard:** Se diagnosticaron rieles horizontales seccionados a mitad de la protoboard y se cablearon puentes explícitos verificando aislamiento total (`∞ Ω`) entre `GND_VIGILADO` y `GND_LOGICO`.
3. **Corrección mecánica del botón silenciador (`D6`):** Se adoptó conexión en **diagonal** del push button táctil de 4 terminales para evitar falsos contactos permanentes.
4. **Endurecimiento de memoria, EEPROM y doble TLS (`v2.1` $\rightarrow$ `v2.3`):** Se migró de concatenación dinámica de cadenas a buffers `char[]` fijos con `snprintf()`, añadiendo la cola circular de `100` eventos, el `WDT` de `5.5 s`, persistencia en `EEPROM` del tiempo sin Internet ante reinicios del Watchdog y clientes TLS dedicados (`sslClient` / `tgSslClient`).

---

## Fase 8: Documentación, Control de Versiones y CI/CD

- Separación estricta entre código fuente y credenciales mediante [`secrets.example.h`](../firmware/monitor_energia_v2_1/secrets.example.h) y [`.gitignore`](../.gitignore).
- Automatización de compilación limpia en cada `push` / `pull_request` mediante GitHub Actions ([`.github/workflows/arduino-ci.yml`](../.github/workflows/arduino-ci.yml)) usando `arduino-cli` sobre el core oficial `arduino:renesas_uno:unor4wifi`.
- Registro trazable de decisiones en [ADR-001](adr/001-justificacion-sistema-embebido.md), análisis cuantitativo en [`docs/viabilidad.md`](viabilidad.md) y bitácora histórica en [`CHANGELOG.md`](../CHANGELOG.md).

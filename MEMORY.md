# Memoria Técnica y Estado del Proyecto (`MEMORY.md`)

> **Proyecto:** Monitor de Energía Edge 24/7  
> **Versión actual de Firmware:** `v2.1` | **Versión de Dashboard UI/UX:** `v2.4`  
> **Estado:** Operativo en vivo con Supabase, validado en hardware y preparado para despliegue continuo / CI.

---

## 1. Arquitectura de Hardware Implementada
- **Unidad de Procesamiento (MCU):** **Arduino UNO R4 WiFi** basado en **Renesas RA4M1** (ARM Cortex-M4 @ 48 MHz, 256 KB Flash, 32 KB SRAM) + coprocesador **ESP32-S3** para conectividad Wi-Fi TLS/SSL y matriz LED integrada de `8x12`.
- **Etapa de Sensado con Aislamiento Galvánico:**
  - **Optoacoplador `4N35`** (aislamiento de hasta `5000 Vrms`) que separa físicamente la fuente testigo conectada a la red eléctrica AC (mediante eliminador DC de `5 V`) de la lógica del microcontrolador (alimentada con respaldo USB/PowerBank/UPS).
  - **Circuito de descarga rápida ("bleeder"):** **LED blanco + resistencia de `220 Ω`** conectados en paralelo sobre el riel de `5 V` vigilado (lado primario del optoacoplador) para drenar instantáneamente la carga remanente del capacitor interno del cargador testigo al ocurrir un corte.
  - **Filtrado y antirrebote en recepción (`D2`):** Colector del `4N35` conectado al pin `D2` con `INPUT_PULLUP` interno (`LOW` = red presente, `HIGH` = corte de energía) y **capacitor cerámico `104` (`100 nF`)** entre `D2` y `GND` para suprimir ruido electromagnético transitorio.
- **Interfaz Local Hombre-Máquina (HMI):**
  - **LED Verde (`D3`):** Indicador de red eléctrica estable (`RED_ESTABLE`).
  - **LED Rojo (`D4`):** Indicador físico inmediato de corte activo (conmutado directamente desde la ISR).
  - **Zumbador Activo (`D5`):** Alarma acústica intermitente (`500 ms` ON / `500 ms` OFF) durante la ausencia de suministro.
  - **Push Button Silenciador (`D6`):** Conectado en **configuración diagonal** con `INPUT_PULLUP` interno (activo en `LOW`) para silenciar manualmente el zumbador sin cancelar el registro ni el estado de alerta visual.
  - **Matriz LED `8x12` integrada:** Renderiza íconos de estado en tiempo real (`ICONO_OK`, `ICONO_CORTE`, `ICONO_OFFLINE`).

---

## 2. Estado del Firmware (`v2.1`)
- **Detección en Tiempo Real:** Rutina de interrupción externa `isrDetectarEnergia()` en `D2` (`CHANGE`) con antirrebote por software de `25 ms` y conmutación física de LEDs en **`< 1 ms`**, registrando marcas de tiempo exactas (`tInicioCorte`, `tFinCorte`).
- **Clasificación Automática de Eventos:**
  - `MUESTREO_OK`: Latido periódico de salud (`duracion_seg = 0`).
  - `MICROCORTE`: Interrupciones breves `<= UMBRAL_MICROCORTE_SEG`.
  - `CORTE_BREVE`: Interrupciones intermedias entre microcorte y apagón prolongado.
  - `APAGON_PROLONGADO`: Cortes `>= UMBRAL_APAGON_PROLONGADO_SEG`.
  - `RECONEXION_RED`: Evento silencioso de auditoría WAN (`estado_red = "ONLINE_RESTAURADO"`, `enviar_telegram = false`) encolado automáticamente cuando el Arduino recupera Internet tras haber permanecido desconectado `>= 10 s`, registrando el tiempo exacto offline sin mezclarlo con cortes eléctricos.
- **Doble Perfil Operativo (`MODO_DIDACTICO`):**
  - `MODO_DIDACTICO = true` (Laboratorio/Demostración): Latido cada **`15 s`**, microcorte `<= 3.0 s`, apagón prolongado `>= 10.0 s`.
  - `MODO_DIDACTICO = false` (Producción 24/7): Latido cada **`5 min` (`300,000 ms`, 288 latidos/día)**, microcorte `<= 5.0 s`, apagón prolongado `>= 60.0 s`.
- **Resiliencia y Tolerancia a Fallos:**
  - **Hardware Watchdog Timer (`WDT`):** Configurado a **`5.5 s` (`5500 ms`)** sobre el periférico nativo del Renesas RA4M1 para auto-recuperación ante bloqueos del stack TLS/Wi-Fi.
  - **Cola Circular Offline en RAM:** Arreglo estático `EventoEnergia colaEventos[100]` (`~4.5 KB` de SRAM, cero uso de `String` dinámico) que preserva hasta **100 eventos** cuando cae el router o Internet y los drena en orden FIFO al recuperar enlace.
  - **Autocuración de Red:** Reintentos no bloqueantes cada `15 s` en estado desconectado, resincronización **NTP** (`WiFi.getTime()`) al reconectar y reinicio forzado del módulo Wi-Fi tras **`3` fallos consecutivos** de envío HTTPS (`MAX_FALLOS_RED = 3`).

---

## 3. Infraestructura Cloud y Alertamiento
- **Base de Datos (Supabase / PostgreSQL):**
  - **Tabla `public.telemetria_energia_edge`:** Almacena `id`, `created_at` (`timestamptz`), `tipo_evento`, `estado_red` y `duracion_seg` (`numeric(10,2)`), optimizada con el índice compuesto `idx_telemetria_created_tipo (created_at DESC, tipo_evento)`.
  - **Tabla `public.monitor_estado_alerta`:** Registro singleton (`CHECK (id = 1)`) con bandera `offline_notificado` para control anti-spam de alertas de desconexión.
  - **Vista `public.v_resumen_energia_diario`:** Agrega métricas por día en zona horaria `America/Mexico_City`, aislando explícitamente los cortes eléctricos (`MICROCORTE`, `CORTE_BREVE`, `APAGON_PROLONGADO`) para el cálculo de `tiempo_sin_luz_seg` y `uptime_diario_pct` (base `86,400 s`), y contabilizando por separado `reconexiones_red` y `tiempo_sin_internet_edge_seg` (`security_invoker = true`).
  - **Vista `public.v_kpis_energia_24h`:** Expone estado en vivo (`EN_LINEA` vs `SIN_SENAL` si supera `600 s`), cortes eléctricos acumulados, duración promedio y Uptime eléctrico porcentual de las últimas 24 horas (`security_invoker = true`).
  - **Vista `public.v_incidentes_conectividad`:** Unifica reconexiones cronometradas en el borde (`EDGE_COLA_RAM` vía `RECONEXION_RED`) y silencios en la nube `> 600 s` (`BRECHA_CLOUD` vía función ventana `LAG(created_at)`) con marcas `inicio_offline_local`, `fin_online_local` y `duracion_offline_seg` en `America/Mexico_City` (`security_invoker = true`).
- **Vigilancia Activa Serverless (`pg_cron` + `pg_net`):**
  - Job `vigilar-arduino-offline` ejecutado cada `5 minutos` (`*/5 * * * *`) que invoca `public.verificar_arduino_offline()`.
  - Si transcurren **`> 10 minutos`** sin recibir latidos del Arduino, dispara automáticamente un `net.http_post` a **Telegram** advirtiendo que el nodo quedó **fuera de línea** (con *cooldown* anti-spam de `30 min`), y al volver a estar `EN_LINEA` rearma silenciosamente `offline_notificado = false` sin generar spam adicional.
- **Política Estricta Anti-Spam desde el Borde:** El firmware no envía ningún mensaje en `setup()` ni en `MUESTREO_OK`; notifica a **Telegram** única y exclusivamente cuando ocurre un **corte eléctrico real (`>= 0.50 s`)** respetando un enfriamiento (*cooldown*) de `10 s`.
- **Centro Web de Decisiones UI/UX (`dashboard/monitor_energia_edge.html` `v2.4`):**
  - Diseñado con revelación progresiva (*Resumen Operativo*, *OKRs y Confiabilidad*, *Conectividad e Internet*, *Bitácora SLA* y *Vista Completa*), filtro por rango de fechas `Desde` / `Hasta` en zona `America/Mexico_City`, franja en vivo de estado WAN tri-estado con cronómetro segundo a segundo, iconografía 100% SVG, tipografía `Fira Sans` + `Fira Code` (`tabular-nums`), soporte Claro/Oscuro OLED WCAG AA y auto-actualización sin caché (`cache: "no-store"`).
  - Calcula en tiempo real cumplimiento de **`OKR 1..3`**, **`Uptime Eléctrico 24h`**, **`Disponibilidad Internet (WAN)` + tiempos desconectado/reconexiones** (con respaldo automático en cliente si aún no se despliega `v_incidentes_conectividad`), **Colchón SLA (*Error Budget* `432 s/día`)**, **`MTBF`**, **`MTTR` + Corte Máximo**, distribución por severidad, **Bullet Charts con línea meta `99.5%`**, exportación `.csv` y recomendaciones paso a paso según perfil (*Cadena de Frío*, *Homelab / IT*, *Hogar Crítico*).
  - Credenciales locales aisladas mediante `dashboard/supabase_config.local.js` (protegido en `.gitignore`) y plantilla pública `dashboard/supabase_config.example.js`.

---

## 4. Aprendizajes Clave de Depuración en Laboratorio
1. **Latencia falsa por capacitor interno del cargador testigo:**
   - *Síntoma:* Al desconectar el cargador de `5 V` de la toma AC, el optoacoplador tardaba entre `4 s` y `12 s` en conmutar porque el capacitor electrolítico interno del cargador permanecía cargado sin carga significativa.
   - *Solución:* Se incorporó una **red de descarga rápida (LED blanco + resistencia de `220 Ω`)** en el riel vigilado de `5 V`, logrando una caída de tensión abrupta y reduciendo el tiempo total de detección a **`< 150 ms`** (con respuesta de ISR `< 1 ms` una vez cruzado el umbral).
2. **Rieles de alimentación partidos en protoboard:**
   - *Síntoma:* Lecturas erráticas (`HIGH` permanente) y ausencia de referencia común en secciones extremas del circuito.
   - *Solución:* Diagnóstico con multímetro de continuidad identificó interrupción a mitad de las líneas azul/roja (`+`/`-`) en protoboards de 830 puntos; se instalaron puentes físicos y se separaron estrictamente las tierras (`GND_VIGILADO` vs `GND_LOGICO`) para preservar el aislamiento galvánico del `4N35`.
3. **Orientación de terminales en Push Button de 4 pines (`D6`):**
   - *Síntoma:* La alarma quedaba silenciada permanentemente (`LOW` fijo) al conectar dos pines del mismo lado internamente puenteados del botón táctil.
   - *Solución:* Cableado en **diagonal (esquinas opuestas)** entre `D6` (`INPUT_PULLUP`) y `GND_LOGICO`, garantizando circuito abierto en reposo y cierre limpio al presionar.

# ADR-001: Justificación de Arquitectura Basada en Sistema Embebido (`Arduino UNO R4 WiFi + Optoacoplador 4N35`)

- **Estado:** Aceptado e Implementado (`v2.1`)
- **Fecha:** Diciembre 2026
- **Autores:** Equipo de Ingeniería de Sistemas Embebidos & Arquitectura IoT
- **Rúbrica Asociada:** Rúbrica 2 — Justificación del Uso de un Sistema Embebido (20%)

---

## 1. Contexto y Problema de Decisión
El proyecto requiere vigilar de forma ininterrumpida (`24/7/365`) la continuidad del suministro eléctrico monofásico (`127 V AC`), medir con precisión de centésimas de segundo la duración de microcortes y apagones, emitir alarmas locales inmediatas (ópticas y acústicas), sobrevivir a caídas simultáneas del router Wi-Fi almacenando eventos localmente y reportar telemetría cifrada (HTTPS/TLS) hacia **Supabase** y **Telegram**.

Para resolver esta necesidad existen tres familias tecnológicas posibles:
1. **Computadora de propósito general o Mini-PC / Servidor local** (x86 o SBC con sistema operativo completo Linux/Windows ejecutando scripts de monitoreo).
2. **Solución comercial cerrada** (enchufe inteligente Wi-Fi de consumo tipo Tuya/SmartLife o analizador industrial GSM/SNMP propietario).
3. **Sistema Embebido dedicado en el borde** basado en el microcontrolador **Arduino UNO R4 WiFi** (Renesas RA4M1 ARM Cortex-M4 + ESP32-S3) acoplado a una etapa de aislamiento galvánico con **optoacoplador `4N35`**.

Se debe demostrar con rigor ingenieril por qué la naturaleza del problema exige un **sistema embebido dedicado** y por qué la combinación `Arduino UNO R4 WiFi + 4N35` supera técnica, operativa y económicamente a las demás alternativas.

---

## 2. Evaluación Comparativa de Alternativas

| Criterio de Ingeniería | Opción A: PC / Mini-PC / SBC con SO (Linux/Windows) | Opción B: Enchufe Smart Comercial / Monitor Industrial | Opción C (Seleccionada): Sistema Embebido (`UNO R4 WiFi + 4N35`) |
|---|---|---|---|
| **Dedicación Operativa 24/7** | Baja confiabilidad ante cortes: actualizaciones de SO, procesos en segundo plano y riesgo de corrupción de disco/SD ante apagado abrupto. | Enchufe doméstico: se apaga al irse la luz (cero reporte del corte). Industrial: dedicado pero cerrado. | **Dedicación exclusiva 100%** sobre *bare-metal* sin sistema operativo que se corrompa; arranque frío en `< 2 s`. |
| **Determinismo y Tiempo Real** | No determinista (`10 ms – 200 ms` de *jitter* por *scheduler* del SO). No apto para capturar microcortes limpios por GPIO. | Sin medición sub-segundo accesible ni clasificación personalizable de microcortes. | **Tiempo real duro por hardware (`ISR < 1 ms`)** en pin `D2` (`attachInterrupt`), independiente de la carga de red. |
| **Consumo Energético y Respaldo** | Alto: `15 W – 65 W` (`~3,000 – 13,000 mA @ 5V eq.`). Requiere un UPS voluminoso y costoso para durar apenas `20–40 min`. | Enchufe Wi-Fi: sin batería interna (`0 min` de autonomía en apagón). Monitor industrial GSM: `3 W – 8 W`. | **Ultra bajo consumo: `~108.8 – 123.7 mA @ 5 V` (`0.54 W – 0.62 W`)**. Un simple PowerBank USB de `10,000 mAh` brinda **`~60.6 horas`** de autonomía continua. |
| **Aislamiento Galvánico y Seguridad** | Carece de entradas GPIO aisladas nativas; conectar tensión de red mediante adaptadores improvisados arriesga la placa madre. | Aislado internamente, pero sin interfaz abierta de hardware ni control de descarga capacitiva. | **Barrera óptica `4N35` de `5000 Vrms`** + red bleeder (`220 Ω + LED`), separando totalmente `GND_VIGILADO` de `GND_LOGICO`. |
| **Resiliencia Offline (Caída de Router)** | Alta capacidad en disco, pero alta probabilidad de agotamiento rápido de batería antes de que regrese el Internet. | Enchufes comerciales pierden el evento si el router Wi-Fi cae simultáneamente con la energía. | **Cola circular estática en SRAM (`100 eventos`)** que retiene toda la cronología y sincroniza en FIFO al volver el Wi-Fi. |
| **Autocuración ante Bloqueos** | Si el proceso o kernel se cuelga, requiere intervención humana presencial. | Caja negra sin control sobre políticas de reconexión o watchdog. | **Hardware Watchdog Timer (`WDT` nativo `5.5 s`)** + reinicio automático de radio Wi-Fi tras `3` fallos HTTPS. |
| **Costo Total (CAPEX + OPEX)** | `$2,500 – $8,500 MXN` + UPS obligatorio (`$1,500+ MXN`). | Smart Plug (`$250 MXN`, **no funciona en apagón**) / Monitor Industrial GSM (`$4,500 – $12,000 MXN` + SIM mensual). | **`$889.00 MXN` BOM completo** + `$0.00 MXN/mes` de licencia usando capa gratuita de Supabase y Telegram. |

---

## 3. Decisión Arquitectónica
Se adopta una **arquitectura de Sistema Embebido Dedicado en el Borde (Edge Computing)** construida sobre **Arduino UNO R4 WiFi** como unidad central y **optoacoplador `4N35`** como interfaz de sensado aislado.

---

## 4. Justificación Técnica Profunda de los Pilares Embebidos

### 4.1 Operación Dedicada 24/7 y Autocuración por Silicio (`WDT`)
Un monitor de calidad eléctrica es un **sistema crítico de misión continua**: su valor reside precisamente en seguir funcionando cuando el resto de la infraestructura falla. A diferencia de una PC con sistema operativo multitarea (sujeta a *kernel panics*, actualizaciones automáticas, fugas de memoria en demonios o corrupción de sistemas de archivos EXT4/NTFS al agotarse la batería), el firmware `v2.1` corre directamente sobre el microcontrolador **Renesas RA4M1** en un lazo determinista infinito.
- Si una negociación TLS (`WiFiSSLClient`) queda bloqueada por pérdida abrupta de paquetes durante una tormenta eléctrica, el **periférico Hardware Watchdog Timer (`WDT.begin(5500)`)** reinicia el microcontrolador por hardware en `5.5 segundos` y restablece la vigilancia sin intervención humana.

### 4.2 Gestión Estricta de Recursos Limitados (`32 KB SRAM` / `256 KB Flash`)
El uso de un microcontrolador con recursos acotados (`48 MHz`, `32 KB SRAM`, `256 KB Flash`) evita el desperdicio energético y económico de gigabytes de RAM innecesarios, obligando a aplicar ingeniería de software embebido de alta confiabilidad:
- **Cero memoria dinámica (`Heap-Free Design`):** Se eliminó por completo la clase `String` y `malloc()`. Todas las tramas JSON y cabeceras HTTP se ensamblan en buffers estáticos en pila (`char payload[160]`, `char request[512]`) mediante `snprintf()`, garantizando que la huella de RAM sea constante del día 1 al día 365.
- **Cola circular dimensionada a medida:** Cada registro `struct EventoEnergia` ocupa exactamente `48 bytes` alineados (`char[24] + char[16] + float + bool + padding`). Reservar `100 eventos` consume apenas **`~4.8 KB` (`14.6%` de la SRAM total)**, suficiente para cubrir días enteros de microcortes sin conectividad WAN dejando amplio margen para el stack TLS y la pila de ejecución.

### 4.3 Respuesta en Tiempo Real mediante Interrupciones por Hardware (`ISR < 1 ms`)
La detección de microcortes exige independencia total respecto a la latencia de red. Una transacción HTTPS hacia Supabase o Telegram puede tardar entre `600 ms` y `3,500 ms`. Si el sistema usara muestreo secuencial (*polling*) en una PC o script interpretado, un microcorte de `400 ms` ocurrido en medio de un `POST` HTTP pasaría completamente desapercibido.
- En el **Renesas RA4M1**, el controlador de interrupciones anidadas (**NVIC** del ARM Cortex-M4) suspende en microsegundos cualquier tarea de red en `loop()` en cuanto el colector del `4N35` cambia de nivel en `D2`.
- La rutina `isrDetectarEnergia()` ejecuta el filtro antirrebote (`25 ms`), captura `millis()` en variables `volatile` y conmuta físicamente los LEDs `D3`/`D4` en **`< 1 ms`**.

### 4.4 Interacción Directa a Nivel Hardware con Sensores y Actuadores (GPIO) y Aislamiento Galvánico (`4N35`)
Una característica definitoria de los sistemas embebidos frente a equipos de cómputo general es su **acoplamiento eléctrico directo y determinista con sensores y actuadores físicos** a través de periféricos GPIO controlados por registros:

| Rol Físico | Periférico / Componente | Pin RA4M1 | Interacción Embebida con el Problema |
|---|---|---|---|
| **Sensor Primario Aislado** | Optoacoplador `4N35` + Red *bleeder* (`LED Blanco + 220 Ω`) + Filtro `104` (`100 nF`) | `D2` (`INPUT_PULLUP` + `ISR CHANGE`) | Convierte la presencia/ausencia de `127 V AC` (vía testigo `5 V DC`) en una señal digital limpia con **`5000 Vrms` de aislamiento dieléctrico** y caída física `< 150 ms`. |
| **Sensor de Intervención Humana** | Push Button táctil (conexión diagonal) | `D6` (`INPUT_PULLUP`) | Captura el reconocimiento local del operador en sitio (`LOW`) para silenciar el zumbador durante apagones nocturnos sin detener el cronometraje. |
| **Actuadores Ópticos Críticos** | LED Verde (`RED_ESTABLE`) y LED Rojo (`CORTE_ACTIVO`) con `R = 220 Ω` | `D3`, `D4` (`OUTPUT`) | Conmutados directamente dentro de `isrDetectarEnergia()` en **`< 1 ms`** para retroalimentación visual inmediata ante fallos de red. |
| **Actuador Acústico No Bloqueante** | Zumbador piezoeléctrico activo `5 V` | `D5` (`OUTPUT`) | Modulado por temporización no bloqueante (`millis()`, `500 ms` ON/OFF) para alertar audiblemente al personal cercano. |
| **Actuador Matricial de Diagnóstico** | Matriz LED integrada `8x12` (`Arduino_LED_Matrix`) | Bus interno RA4M1 | Despliega estados del nodo sin requerir monitor externo: `ICONO_OK` (`✓`), `ICONO_CORTE` (`!`) e `ICONO_OFFLINE` (`✕`). |

Conectar un sistema digital directamente a una línea derivada de la red eléctrica sin este acondicionamiento expondría al procesador y al usuario a transitorios y bucles de tierra (*ground loops*). La combinación `4N35 + red bleeder 220 Ω` resuelve simultáneamente la seguridad eléctrica (`5000 Vrms`) y la inercia capacitiva del cargador testigo.

### 4.5 Eficiencia Energética y Autonomía Extendida
Con un consumo medio calculado y verificado de **`~108.8 mA @ 5 V` (`0.54 W`)** en régimen estable (`~123.7 mA` / `0.62 W` durante corte con alarma activa, y picos breves de `~171.8 mA` / `0.86 W` en ráfagas Wi-Fi TX), el sistema embebido consume **entre 30 y 100 veces menos energía que una PC/servidor**. Esto permite respaldar el nodo durante **`~60.6 horas` (`> 2.5 días`)** con un PowerBank estándar de `10,000 mAh`, mientras que en la nube `pg_cron` actúa como *dead-man switch* independiente si el apagón supera incluso la autonomía del respaldo.

---

## 5. Consecuencias y Compromisos Asumidos (Trade-offs)

### Ventajas Obtenidas
- **Inmunidad a fallos de infraestructura local:** Continúa cronometrando cortes y sonando la alarma local aunque caigan simultáneamente la red AC y el módem de Internet.
- **Trazabilidad híbrida Edge + Cloud:** Ninguna solución comercial económica ofrece simultáneamente alarma física con silenciamiento en sitio, cola circular de 100 eventos, vistas SQL auditables por segundo y doble canal de alerta en Telegram.
- **Mantenibilidad y Verificabilidad:** Código C++17 limpio validado automáticamente con `arduino-cli` en GitHub Actions.

### Limitaciones Conocidas y Mitigaciones
1. **Sensado binario de presencia/ausencia (no RMS continuo de voltaje AC):**
   - *Mitigación:* El umbral del optoacoplador junto con la red bleeder detecta caídas severas y cortes totales con alta fidelidad y máxima seguridad eléctrica para laboratorio y despliegue real. Para subtensiones leves (*brownouts* del `10%`), la arquitectura permite escalar en `v3.0` añadiendo un sensor aislado `ZMPT101B` en el ADC de 14 bits (`A0`) del RA4M1 sin modificar el pipeline Cloud.
2. **Dependencia de que el respaldo USB (`PowerBank`) no entre en auto-apagado por bajo consumo:**
   - *Mitigación:* Muchos PowerBanks comerciales apagan su salida si la carga drena `< 50 mA`; el consumo base del UNO R4 WiFi con ESP32-S3 activo y LED indicador (`~108.8 mA`) se mantiene por encima de dicho umbral, o bien se alimenta desde la salida USB de un mini-UPS DC `5 V` *always-on*.

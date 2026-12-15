# Análisis de Viabilidad Técnica, Económica y Operativa (`docs/viabilidad.md`)

> **Proyecto:** Monitor de Energía Edge 24/7 (`v2.1`)  
> **Rúbrica Asociada:** Rúbrica 4 — Viabilidad del Proyecto (20%)

Este documento evalúa de forma cuantitativa la factibilidad del sistema embebido en sus tres dimensiones críticas: **técnica** (memoria, cómputo, presupuesto energético y aislamiento), **económica** (BOM detallado en pesos mexicanos MXN y costos recurrentes Cloud) y **operativa** (cronograma, gestión de riesgos y protocolo formal de validación).

---

## 1. Viabilidad Técnica

### 1.1 Presupuesto de Memoria (Flash y SRAM en Renesas RA4M1)
El microcontrolador **Renesas RA4M1** del Arduino UNO R4 WiFi dispone de **`256 KB` (`262,144 bytes`) de memoria Flash** y **`32 KB` (`32,768 bytes`) de SRAM**. Al prohibir asignaciones dinámicas (`String`, `malloc`) en el firmware `v2.1`, toda la huella de memoria es determinista y verificable en tiempo de compilación:

| Recurso de Memoria | Capacidad Total (`UNO R4 WiFi`) | Uso del Firmware `v2.1` (Aprox.) | Porcentaje Utilizado | Margen Libre Disponible | Desglose Principal |
|---|---|---|---|---|---|
| **Memoria de Programa (Flash)** | `262,144 bytes` (`256 KB`) | `~84,500 bytes` (`~82.5 KB`) | **`~32.2%`** | `~177.6 KB` (`67.8%`) | Core Renesas, stack `WiFiS3` / `WiFiSSLClient`, `WDT`, `Arduino_LED_Matrix` y lógica `v2.1` con literales `F("...")`. |
| **Memoria de Datos Estática + Stack (SRAM)** | `32,768 bytes` (`32 KB`) | `~11,200 bytes` (`~10.9 KB`) | **`~34.2%`** | `~21.1 KB` (`65.8%`) | `colaEventos[100]` (`4,800 bytes`), buffers `WiFiS3`/Serial (`~4.2 KB`), bitmaps `8x12` y buffers locales en pila (`request[512]`, `payload[256]`). |

> **Conclusión de memoria:** Con más del **`65%` de SRAM y `67%` de Flash libres** y **cero uso del Heap**, el sistema es inmune a desbordamientos de memoria o fragmentación tras meses de operación continua `24/7`.

### 1.2 Presupuesto Energético (Consumo en `mA` y Autonomía con Respaldo)

#### A) Dominio Primario Vigilado (Conectado a `127 V AC` vía Cargador Testigo `5 V DC`)
| Subcircuito | Cálculo Eléctrico | Corriente (`mA`) | Potencia (`W` @ `5 V`) |
|---|---|---|---|
| LED IR interno del optoacoplador `4N35` (`R = 330 Ω`) | $(5.0\text{ V} - 1.2\text{ V}) / 330\ \Omega$ | `11.5 mA` | `0.058 W` |
| Red de descarga rápida *bleeder* (`LED Blanco + R = 220 Ω`) | $(5.0\text{ V} - 3.0\text{ V}) / 220\ \Omega$ | `9.1 mA` | `0.046 W` |
| **Total Riel Testigo (solo cuando hay red AC)** | | **`20.6 mA`** | **`~0.103 W`** |

#### B) Dominio Lógico Respaldado (`Arduino UNO R4 WiFi` @ `5.0 V` USB/PowerBank)
| Componente / Estado Operativo | Régimen Normal (`RED_ESTABLE`) | Régimen de Corte Activo + Alarma (`CORTE`) | Pico de Transmisión HTTPS/TLS (`< 2 s`) |
|---|---|---|---|
| MCU Renesas RA4M1 (`48 MHz`) + Lógica base | `32.0 mA` | `32.0 mA` | `35.0 mA` |
| Coprocesador ESP32-S3 (Wi-Fi asociado / TX) | `55.0 mA` (idle asociado) | `55.0 mA` | `115.0 mA` (ráfaga RF TX) |
| Matriz LED `8x12` (ícono activo multiplexado) | `8.0 mA` (`ICONO_OK`) | `10.0 mA` (`ICONO_CORTE`) | `8.0 mA` |
| LEDs Indicadores (`D3` Verde / `D4` Rojo con `220 Ω`) | `13.6 mA` (LED Verde ON) | `14.1 mA` (LED Rojo ON) | `13.6 mA` |
| Zumbador Activo `5 V` (`D5`, ciclo útil `50%` si no silenciado) | `0.0 mA` | `12.5 mA` prom. (`25 mA` pico) | `0.0 mA` |
| Pull-ups internos (`D2`, `D6`) | `0.2 mA` | `0.1 mA` | `0.2 mA` |
| **Corriente Total del Nodo Respaldado** | **`~108.8 mA`** | **`~123.7 mA`** (`111.2 mA` silenciado) | **`~171.8 mA`** |
| **Potencia Eléctrica Total (`@ 5.0 V`)** | **`0.54 W`** | **`0.62 W`** | **`0.86 W`** |

- **Autonomía Real con Respaldo USB Estándar:** Con un PowerBank o Mini-UPS DC de `10,000 mAh` (`37 Wh`, eficiencia útil real del convertidor `5 V` estimada al `75%` $\rightarrow$ `7,500 mAh` efectivos a `5 V`):
  $$\text{Autonomía en apagón} = \frac{7,500\text{ mAh}}{123.7\text{ mA}} \approx \mathbf{60.6\text{ horas}} \quad (> 2.5\text{ días continuos})$$
- **Consumo energético anual en operación 24/7:** `0.65 W` totales $\times 8,760\text{ h/año} \approx \mathbf{5.69\text{ kWh/año}}$ (menos de **`$12.00 MXN al año`** en tarifa doméstica/comercial CFE).

---

## 2. Viabilidad Económica

### 2.1 Lista Completa de Materiales — BOM (Precios de Referencia en México, MXN)

| # | Componente | Especificación Técnica | Cant. | Precio Unitario (MXN) | Subtotal (MXN) |
|---|---|---|---|---|---|
| 1 | **Arduino UNO R4 WiFi** | MCU Renesas RA4M1 + ESP32-S3 + Matriz LED `8x12` (Original / OEM compatible) | 1 | `$580.00` | `$580.00` |
| 2 | **Optoacoplador `4N35`** | Encapsulado DIP-6, aislamiento galvánico `5000 Vrms` | 1 | `$12.00` | `$12.00` |
| 3 | **Zumbador Activo `5 V`** | Buzzer piezoeléctrico activo con oscilador interno (`D5`) | 1 | `$15.00` | `$15.00` |
| 4 | **LEDs Difusos / Ultrabrillantes `5 mm`** | 1x Blanco (bleeder `5V`), 1x Verde (`D3`), 1x Rojo (`D4`) | 3 | `$3.00` | `$9.00` |
| 5 | **Resistencias de Película de Carbón `1/4 W`** | 3x `220 Ω` (bleeder + LEDs D3/D4) y 1x `330 Ω` (ánodo `4N35`) | 4 | `$1.50` | `$6.00` |
| 6 | **Capacitor Cerámico `104`** | `100 nF` (`0.1 µF`), `50 V`, filtro antirruido en `D2` | 1 | `$3.00` | `$3.00` |
| 7 | **Push Button Táctil** | `6x6x5 mm` de 4 terminales (conexión diagonal en `D6`) | 1 | `$4.00` | `$4.00` |
| 8 | **Protoboard de `830` puntos** | Con rieles laterales de alimentación puenteados | 1 | `$75.00` | `$75.00` |
| 9 | **Juego de Cables Dupont / Puentes** | Macho-Macho `AWG 24` para interconexión y separación de tierras | 1 kit | `$45.00` | `$45.00` |
| 10 | **Cargador Testigo `5 V DC`** | Eliminador USB `100–240 V AC` a `5 V DC / 1 A` + cable pelado a riel vigilado | 1 | `$85.00` | `$85.00` |
| 11 | **Cable USB-C de Datos/Alimentación** | Para programar y alimentar el Arduino UNO R4 WiFi desde respaldo | 1 | `$55.00` | `$55.00` |
| | **COSTO TOTAL DEL PROTOTIPO (BOM)** | *(Excluyendo PowerBank/UPS ya existente del usuario)* | | | **`$889.00 MXN`** |

*(Nota: Si se incluye un PowerBank dedicado de `10,000 mAh` con paso de carga / Mini-UPS DC `5 V`, la inversión adicional es de `~$250 – $380 MXN`, manteniendo la solución completa por debajo de **`$1,300 MXN`**, frente a **`$4,500 – $12,000 MXN`** de un monitor industrial equivalente).*

### 2.2 Costo Operativo Cloud (OPEX Mensual = `$0.00 MXN`)
- **Supabase Free Tier:** En modo producción `24/7` (`1 latido / 5 min` = `288 registros/día` $\approx$ `8,640 registros/mes` $\approx$ **`~1.2 MB/mes`** incluyendo índices), el proyecto utiliza menos del **`0.25%`** de los `500 MB` gratuitos de PostgreSQL.
- **Telegram Bot API:** `100%` gratuita y sin límite práctico para alertas operativas.
- **GitHub Actions CI:** Gratuito para repositorios públicos (`arduino-cli compile`).

---

## 3. Viabilidad Operativa

### 3.1 Cronograma de Ejecución por Etapas

| Etapa | Actividades Clave | Duración | Entregable Verificable |
|---|---|---|---|
| **Semana 1** | Definición del problema, matriz de selección de ideas, cálculo electrónico del `4N35` y armado inicial en protoboard. | 5 días | Circuito base aislado validado con multímetro. |
| **Semana 2** | Desarrollo de firmware `v1.0 – v1.2` (ISR en `D2`, HMI local `D3–D6`, matriz `8x12`), diagnóstico y solución del capacitor del cargador (red bleeder `220 Ω + LED`). | 5 días | Captura física `< 150 ms` y alarma local silenciable. |
| **Semana 3** | Desarrollo de firmware `v2.0 – v2.1` (cero `String`, cola circular `100` eventos, `WDT 5.5 s`, HTTPS TLS) y despliegue de `supabase_schema.sql` (`pg_cron` + `pg_net` + vistas `America/Mexico_City`). | 6 días | Pipeline Edge-to-Cloud + Alertas Telegram operativas. |
| **Semana 4** | Pruebas de estrés offline/online, persistencia `EEPROM` y doble socket TLS en Firmware `v2.3`, Consola Operativa Condensada Multi-Gráfico (`monitor_energia_edge.html` `v3.1` con 8 KPIs, 5 gráficos SVG y filtros contextuales AC/WAN), aislamiento de secretos (`secrets.example.h`, `supabase_config.example.js`), CI con `arduino-cli` y documentación técnica completa (5 rúbricas). | 4 días | Repositorio profesional y Consola `v3.1` en vivo validados. |

### 3.2 Matriz de Riesgos y Estrategias de Mitigación

| ID | Riesgo Identificado | Prob. | Impacto | Estrategia de Mitigación Implementada |
|---|---|---|---|---|
| **R-01** | **Retardo falso de detección** por carga remanente en capacitor interno del cargador testigo `5 V`. | Alta | Alto | Red *bleeder* permanente (`LED blanco + 220 Ω`) en el riel vigilado que descarga el capacitor en `< 150 ms`. |
| **R-02** | **Caída simultánea del router Wi-Fi** durante un apagón eléctrico real. | Muy Alta | Crítico | Alimentación respaldada en el Arduino + **cola circular estática de `100` eventos en SRAM** que retiene los cortes y los envía al regresar el enlace WAN. |
| **R-03** | **Bloqueo o colisión del socket SSL/TLS** por pérdida de paquetes, reinicio `WDT` o corte de fibra del ISP. | Media | Alto | Doble cliente TLS dedicado (`sslClient` + `tgSslClient`, timeouts `2.5 s`), refresco de **Hardware Watchdog (`WDT 5.5 s`)**, respaldo cada `5 s` del cronómetro offline en **`EEPROM`** para sobrevivir resets y reinicio Wi-Fi tras `3` fallos consecutivos. |
| **R-04** | **Apagón prolongado que agota incluso la batería de respaldo** del Arduino. | Baja | Crítico | Vigilancia externa serverless en Supabase (`pg_cron` cada `5 min`): al cumplirse `> 10 min` sin latidos, la nube dispara alerta `⚠️ ALERTA MONITOR EDGE` a Telegram sin depender del sitio afectado. |
| **R-05** | **Fragmentación de RAM** tras semanas de concatenar cadenas JSON/HTTP. | Media | Crítico | Prohibición total de `String` y `malloc`; uso exclusivo de `char[]` de tamaño fijo con `snprintf()` y `strncpy()`. |
| **R-06** | **Exposición accidental de credenciales** (API Keys / Tokens) al publicar en GitHub. | Media | Alto | Separación estricta en `secrets.h` y `supabase_config.local.js` bloqueados por `.gitignore`, plantillas limpias (`*.example.*`) y auditoría regex pre-commit. |

---

## 4. Protocolo Formal de Pruebas de Validación

| ID Prueba | Escenario de Prueba | Procedimiento Experimental | Resultado Esperado (Criterio de Éxito) | Estado |
|---|---|---|---|---|
| **PV-01** | **Aislamiento Galvánico** | Con el sistema apagado, medir continuidad/resistencia con multímetro entre `GND_VIGILADO` (lado cargador) y `GND_LOGICO` (Arduino). | Lectura abierta (`OL` / `∞ Ω`). Cero continuidad eléctrica entre ambos dominios. | ✅ Validado (`03_multimetro_verificacion_rieles.jpg`) |
| **PV-02** | **Microcorte (`<= 3 s` / `5 s`)** | Desconectar el cargador testigo de `127 V AC` durante `2.0 s` y reconectar. | LED Rojo `D4` y `ICONO_CORTE` encendidos al instante (`< 0.2 s`); al reconectar se clasifica `MICROCORTE`, se inserta en Supabase (`201`) y llega alerta a Telegram con duración `~2.00 s`. | ✅ Validado (`02_protoboard_corte_activo.jpg`, `04_telegram_alertas_tiempo_real.png`) |
| **PV-03** | **Corte Breve y Botón Silenciador (`D6`)** | Desconectar el cargador testigo por `6.0 s` (`MODO_DIDACTICO`); al segundo `2`, presionar el botón `D6`. | El zumbador `D5` se silencia inmediatamente mientras LED Rojo `D4` sigue activo; al reconectar la luz, `alarmaSilenciada` se restablece sola a `false` para futuros cortes y se reporta `CORTE_BREVE`. | ✅ Validado (`01_protoboard_aislamiento_4n35.jpg`) |
| **PV-04** | **Apagón Prolongado sin Internet (Cola Offline)** | Apagar el router Wi-Fi (o hotspot), provocar **3 cortes consecutivos** de distinta duración (`2 s`, `6 s`, `12 s`) y encender nuevamente el Wi-Fi tras `1 min`. | La matriz muestra `ICONO_OFFLINE`; ningún evento se pierde: al reconectar Wi-Fi, los 3 eventos se vacían en orden FIFO hacia `telemetria_energia_edge` y Telegram. | ✅ Validado (`06_serial_monitor_cola_wdt.png`) |
| **PV-05** | **Recuperación por Watchdog (`WDT 5.5 s`)** | Simular bloqueo de red / latencia extrema desconectando WAN con tráfico activo. | El sistema refresca `WDT` dentro de ventanas seguras (`4 s`) y tras `3` fallos HTTPS reinicia el radio Wi-Fi; si un bloqueo excede `5.5 s`, el RA4M1 se auto-reinicia limpiamente. | ✅ Validado (`06_serial_monitor_cola_wdt.png`) |
| **PV-06** | **Alerta Serverless Nodo Caído (`pg_cron`)** | Desconectar por completo la alimentación del Arduino durante `> 12 minutos` con `supabase_schema.sql` desplegado. | El job `vigilar-arduino-offline` detecta `> 10 min` sin señal y envía una sola alerta `⚠️ ALERTA MONITOR EDGE (FUERA DE LÍNEA)` a Telegram (gracias a `monitor_estado_alerta` + *cooldown* de `30 min`), rearmándose silenciosamente al reconectar el Arduino. | ✅ Validado (`04_telegram_alertas_tiempo_real.png`, `05_supabase_telemetria_y_vistas.png`) |
| **PV-07** | **Consola Operativa Condensada Multi-Gráfico en Vivo (`v3.1`) y Alerta WAN (`FW v2.3`)** | Abrir `dashboard/monitor_energia_edge.html` conectado a Supabase, provocar una caída de Wi-Fi `>= 15 s`, filtrar por rango `Desde/Hasta`, hacer *cross-filtering* en los 5 gráficos SVG y exportar `.csv`. | Semáforo dual `AC + WAN` actualizado en vivo, recepción de alerta `[WAN]` en Telegram con tiempo offline persistido en `EEPROM`, cálculo exacto de `OKR 1..3`, `MTBF`, `MTTR/P95`, filtros contextuales AC/WAN funcionales y descarga CSV válida. | ✅ Validado (`07_dashboard_okr_decisiones.png`) |

> **Repositorio de evidencias gráficas:** Consultar la guía e inventario de archivos en [`docs/evidencias/README.md`](evidencias/README.md).

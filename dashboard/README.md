# Dashboard Web UI/UX — Consola Operativa Condensada (`dashboard/` · `v3.1`)

Esta carpeta aloja **[`monitor_energia_edge.html`](monitor_energia_edge.html)** (`v3.1`), rediseñado como una **Consola Operativa SCADA / IoT de Alta Densidad** aplicando las skills líderes del ecosistema instaladas en [`.agent/skills/`](../.agent/skills/):
- **[`frontend-design`](../.agent/skills/frontend-design/SKILL.md)** (`anthropics/skills`) — Identidad visual industrial intencional, jerarquía tipográfica limpia y eliminación de espacio desperdiciado.
- **[`kpi-dashboard-design`](../.agent/skills/kpi-dashboard-design/SKILL.md)** (`wshobson/agents`) — Patrón *Real-Time Operations Center* con métricas condensadas, deltas contra SLA y *drill-down* interactivo.
- **[`data-visualization`](../.agent/skills/data-visualization/SKILL.md)** (`anthropics/knowledge-work-plugins`) y **[`ui-ux-pro-max`](../.agent/skills/ui-ux-pro-max/SKILL.md)** (`--density 9`) — Selección rigurosa de gráficos, escalas honestas desde cero y codificación accesible más allá del color.

---

## 1. Arquitectura Visual Condensada y Catálogo Multi-Gráfico (`v3.1`)

- **Cockpit Unificado Compacto (`< 11%` del alto de ventana):**
  - Integra en dos filas densas el **Semáforo Dual en Vivo (Energía AC 127V + Internet WAN con cronómetro segundo a segundo)**, selector de fuente (`Supabase en vivo` o 4 simulaciones enriquecidas), filtro temporal `Desde`–`Hasta` alineado a **`America/Mexico_City` (`-06:00`)**, perfil protegido (*Cadena de Frío*, *Servidores IT*, *Hogar Crítico*) y conmutador de densidad (**`Condensada`** / **`Cómoda`**).
- **Cinta de 8 KPIs Ejecutivos con Micro-Sparklines SVG (`Small Multiples`):**
  1. `Continuidad eléctrica (Uptime AC %)` + delta frente a `99.500%` + sparkline diario.
  2. `Colchón SLA hoy (432 s)` + barra proporcional de consumo (*burn rate*).
  3. `Disponibilidad Internet (WAN %)` + estado vivo (`ONLINE` / `RETRY` / `OFFLINE`) y caídas acumuladas.
  4. `Tiempo entre fallas (MTBF)` en horas + tasa diaria de cortes.
  5. `Duración media (MTTR)` + **Mediana `P50`, `P90` y Percentil `P95`**.
  6. `Pico máximo` + autonomía mínima sugerida de batería **UPS (`1.5×`)** y caída WAN máxima.
  7. `Severidad de cortes (M / B / P)` con barra apilada proporcional inline.
  8. `Salud del nodo Edge` (latidos `MUESTREO_OK`, cola RAM de `100` slots y `WDT 5.5 s`).
- **Matriz Bento de 5 Gráficos Interactivos (100% SVG Nativo, Cero Dependencias Externas):**
  1. **Curva Dual Diaria `Uptime AC` (trazo continuo) vs. `Disponibilidad WAN` (trazo punteado)** con banda sombreada de umbral SLA `99.500%`.
  2. **Columnas Apiladas Diarias por Severidad (`Microcorte`, `Corte Breve`, `Apagón Prolongado`)** desde base cero con conteo directo.
  3. **Mapa de Calor Horario `7 Días × 24 Horas CDMX` (`168` celdas)** con etiquetas numéricas impresas para detectar ventanas horarias críticas de inestabilidad.
  4. **Histograma Operativo de Duraciones (`<1s` a `>60s`)** con cálculo estadístico en tiempo real de `P50`, `P90`, `P95` y `Máximo`.
  5. **Carril Dual de Continuidad (*Swimlane AC 127V vs. Internet WAN*)** + medidores compactos de cumplimiento **`OKR 1`, `OKR 2` y `OKR 3`**.
- **Filtros Contextuales Dinámicos, Cross-Filtering Clicable y Tablas Ordenables (`aria-sort`):**
  - Cambiar entre las pestañas **Analítica Eléctrica**, **Conectividad e Internet** y **OKRs y Auditoría SLA** oculta de forma efectiva los paneles inactivos (`[hidden] { display: none !important; }`) y conmuta automáticamente la barra de filtros del dock entre severidad eléctrica (`Todos / Micro / Breves / Apagones`) y origen de desconexión WAN (`Todas WAN / Edge RAM / Brecha Cloud / En curso`).
  - Hacer clic (o pulsar `Enter`/`Espacio`) sobre cualquier día o celda horaria de los gráficos filtra instantáneamente las **3 tablas inferiores** (*Anomalías Eléctricas*, *Caídas/Reconexiones de Internet* y *Auditoría Diaria SLA*).

---

## 2. Conexión Segura a Supabase (Cero Credenciales en Git)

1. Copia la plantilla local ignorada por Git:
   ```bash
   cp dashboard/supabase_config.example.js dashboard/supabase_config.local.js
   ```
2. Coloca tu `SUPABASE_URL` y `SUPABASE_ANON_KEY` en `supabase_config.local.js` (protegido en [`.gitignore`](../.gitignore)), o bien usa el botón **«Conexión»** dentro de la consola para guardarlas únicamente en el `localStorage` de tu navegador.
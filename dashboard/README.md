# Dashboard Web UI/UX — Centro de Decisiones OKR & KPI (`dashboard/`)

Esta carpeta aloja **[`monitor_energia_edge.html`](monitor_energia_edge.html)** (`v2.3`), diseñado bajo los lineamientos expertos de **`ui-ux-pro-max`** y **`web-design-guidelines`** para ofrecer una experiencia **amigable en 3 segundos** para cualquier usuario y, al mismo tiempo, profundidad analítica completa para auditoría de ingeniería.

---

## 1. Experiencia de Usuario (UX) y Arquitectura de Decisiones

- **Respuesta en 3 Segundos (Hero Visual + Asistente Paso a Paso):**
  - **Anillo SVG de Continuidad 24h y Colchón SLA (*Error Budget*):** Muestra de un vistazo el porcentaje de energía y cuántos segundos libres quedan hoy sobre el límite permitido de `432 s/día`.
  - **Chips Táctiles de Perfil (`44×44 px` con iconografía SVG limpia, cero emojis):** Permite elegir con un clic **¿Qué proteges?** (*Cadena de Frío / Farmacia*, *Homelab / Servidores IT*, *Hogar / Equipos Críticos*) traduciendo los datos reales en pasos numerados claros.
- **Filtrado Temporal por Rango de Fechas (`Desde` – `Hasta` + Atajos Rápidos):**
  - Incluye chips táctiles de `44×44 px` (**`Hoy`**, **`Últimos 7 días`**, **`Últimos 30 días`**, **`Todo el historial`**) y selectores nativos `<input type="date">` (`Desde` / `Hasta`) con validación cruzada automática, sincronización en URL (`?desde=YYYY-MM-DD&hasta=YYYY-MM-DD`), consultas PostgREST alineadas a **`America/Mexico_City` (`-06:00`)** y exportación `.csv` nombrada con el periodo exacto auditado.
- **Revelación Progresiva (*Progressive Disclosure* con Estado en URL `?vista=...&perfil=...`):**
  1. `Resumen Operativo`: 6 KPIs clave con ayudas contextuales **`?` (`popover` nativo)** que explican `Uptime`, `Error Budget`, `MTBF` y `MTTR` en lenguaje cotidiano, más **Bullet Charts** con línea vertical de meta SLA (`99.500%`) y radiografía apilada por gravedad.
  2. `OKRs y Confiabilidad`: Seguimiento visual de `OKR 1`, `OKR 2` y `OKR 3` con barras de progreso por *Key Result*.
  3. `Bitácora y Auditoría SLA`: Chips de filtrado rápido por severidad (`Todos`, `Microcortes`, `Cortes Breves`, `Apagones Prolongados`), tabla diaria responsiva (`@container`) y botón **«Exportar CSV»**.
  4. `Vista Completa (Evaluación)`: Despliega todas las secciones simultáneamente para revisión académica o impresión.
- **Accesibilidad WCAG AA y Control en Vivo:**
  - Tipografía técnica **`Fira Sans` + `Fira Code`** (`tabular-nums`), contraste `>= 4.5:1` en modo Claro y Oscuro OLED, *Skip Link*, navegación por teclado (`ArrowLeft`/`ArrowRight` en pestañas), respeto a `prefers-reduced-motion` y selector de **Auto-actualización (`15 s` / `60 s` / `Pausado`)**.

---

## 2. Conexión Segura a Supabase (Cero Credenciales en Git)

1. Copia la plantilla local ignorada por Git:
   ```bash
   cp dashboard/supabase_config.example.js dashboard/supabase_config.local.js
   ```
2. Coloca tu `SUPABASE_URL` y `SUPABASE_ANON_KEY` en `supabase_config.local.js` (protegido en [`.gitignore`](../.gitignore)), o bien usa el botón **«Conexión»** dentro de la interfaz para guardarlas en el `localStorage` de tu navegador.

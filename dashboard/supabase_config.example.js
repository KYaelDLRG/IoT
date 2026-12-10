// ============================================================================
// PLANTILLA DE CONFIGURACIÓN LOCAL DEL DASHBOARD WEB (Segura para GitHub)
// ============================================================================
// Para auto-conectar el Dashboard sin escribir la clave cada vez:
// 1. Copia este archivo como `supabase_config.local.js` en esta misma carpeta (`dashboard/`).
// 2. Coloca tu URL y Publishable/Anon Key reales en `supabase_config.local.js`.
// (`supabase_config.local.js` está protegido en `.gitignore` y nunca se sube a GitHub).

window.EDGE_MONITOR_CONFIG = {
  SUPABASE_URL: "https://tu-proyecto.supabase.co",
  SUPABASE_ANON_KEY: "TU_SUPABASE_ANON_KEY"
};

// emmagatzematge.js — persistència de preferències a localStorage
//
// Keys compartides amb totes les pàgines d'iotv.binefa.cat:
//   iotv_lang   → 'ca' | 'es' | 'en'
//   iotv_theme  → 'light' | 'dark'
//
// Internament, app.js treballa amb 'clar'/'fosc' (valors legacy).
// Aquest mòdul normalitza la conversió per mantenir compatibilitat
// amb la resta de pàgines que fan servir 'light'/'dark'.

const LANG_KEY     = 'iotv_lang';
const THEME_KEY    = 'iotv_theme';
const FIRMWARE_KEY = 'iotv_webprg_firmware';
const ESBORRAR_KEY = 'iotv_webprg_esborrar';
const VERIFICAR_KEY = 'iotv_webprg_verificar';

// ── Idioma ────────────────────────────────────────────────────────────────────
export function desarIdioma(lang) {
  try { localStorage.setItem(LANG_KEY, lang); } catch (_) {}
}

export function llegirIdioma() {
  try { return localStorage.getItem(LANG_KEY) || null; } catch (_) { return null; }
}

// ── Tema ──────────────────────────────────────────────────────────────────────
// app.js passa 'clar' o 'fosc'; guardem com 'light'/'dark' per compatibilitat.
export function desarTema(tema) {
  const normalized = (tema === 'fosc') ? 'dark' : 'light';
  try { localStorage.setItem(THEME_KEY, normalized); } catch (_) {}
}

// app.js espera rebre 'clar' o 'fosc'.
export function llegirTema() {
  try {
    const v = localStorage.getItem(THEME_KEY);
    if (v === 'dark') return 'fosc';
    if (v === 'light') return 'clar';
    return 'clar'; // per defecte: mode clar
  } catch (_) { return 'clar'; }
}

// ── Firmware seleccionat ──────────────────────────────────────────────────────
export function desarFirmware(clau) {
  try {
    if (clau) localStorage.setItem(FIRMWARE_KEY, clau);
    else localStorage.removeItem(FIRMWARE_KEY);
  } catch (_) {}
}

export function llegirFirmware() {
  try { return localStorage.getItem(FIRMWARE_KEY) || null; } catch (_) { return null; }
}

// ── Opcions de programació ────────────────────────────────────────────────────
export function desarEsborrar(val) {
  try { localStorage.setItem(ESBORRAR_KEY, val ? '1' : '0'); } catch (_) {}
}

export function llegirEsborrar() {
  try { return localStorage.getItem(ESBORRAR_KEY) === '1'; } catch (_) { return false; }
}

export function desarVerificar(val) {
  try { localStorage.setItem(VERIFICAR_KEY, val ? '1' : '0'); } catch (_) {}
}

export function llegirVerificar() {
  try { return localStorage.getItem(VERIFICAR_KEY) === '1'; } catch (_) { return false; }
}

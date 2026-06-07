/**
 * prefs.js — Preferències compartides entre totes les pàgines d'iotv.binefa.cat
 *
 * Keys de localstorage:
 *   iotv_lang   → 'ca' | 'es' | 'en'
 *   iotv_theme  → 'light' | 'dark'
 *
 * Compatible amb webPrg/js/emmagatzematge.js que fa servir les mateixes keys
 * però amb noms interns 'clar'/'fosc'. Aquesta biblioteca normalitza al format
 * 'light'/'dark' (estàndard) i exposa també els àlies 'clar'/'fosc' per
 * compatibilitat amb l'app existent del programador.
 */

const LANG_KEY  = 'iotv_lang';
const THEME_KEY = 'iotv_theme';

const LANGS_SUPPORTED = ['ca', 'es', 'en'];

// ── Idioma ─────────────────────────────────────────────────────────────────

export function saveLang(lang) {
  if (LANGS_SUPPORTED.includes(lang)) {
    localStorage.setItem(LANG_KEY, lang);
  }
}

export function loadLang() {
  const stored = localStorage.getItem(LANG_KEY);
  if (stored && LANGS_SUPPORTED.includes(stored)) return stored;
  return null;
}

/** Detecta l'idioma del navegador i retorna 'ca', 'es' o 'en' */
export function detectLang() {
  const nav = (navigator.languages?.[0] || navigator.language || 'en')
    .toLowerCase().slice(0, 2);
  if (nav === 'ca') return 'ca';
  if (nav === 'es') return 'es';
  return 'en';
}

/** Retorna l'idioma actiu: desat > navegador */
export function getActiveLang() {
  return loadLang() || detectLang();
}

// ── Tema ───────────────────────────────────────────────────────────────────

/** Desa el tema. Accepta 'light'|'dark'|'clar'|'fosc' (àlies) */
export function saveTheme(theme) {
  const normalized = (theme === 'fosc') ? 'dark' : (theme === 'clar') ? 'light' : theme;
  if (normalized === 'light' || normalized === 'dark') {
    localStorage.setItem(THEME_KEY, normalized);
  }
}

/** Retorna 'light' o 'dark'. Per defecte 'light'. */
export function loadTheme() {
  const stored = localStorage.getItem(THEME_KEY);
  if (stored === 'dark' || stored === 'light') return stored;
  return 'light';
}

/** Aplica la classe CSS 'dark' a <html> i retorna el tema actiu */
export function applyTheme(theme) {
  const isDark = (theme === 'dark' || theme === 'fosc');
  document.documentElement.classList.toggle('dark', isDark);
  return isDark ? 'dark' : 'light';
}

// emmagatzematge.js — funcions per a localStorage

const CLAUS = {
  IDIOMA:   "iotv_idioma",
  TEMA:     "iotv_tema",
  FIRMWARE: "iotv_firmware",
  ESBORRAR: "iotv_esborrar",
  VERIFICAR:"iotv_verificar",
};

export function desarIdioma(lang)      { localStorage.setItem(CLAUS.IDIOMA,   lang); }
export function llegirIdioma()         { return localStorage.getItem(CLAUS.IDIOMA) ?? null; }

export function desarTema(tema)        { localStorage.setItem(CLAUS.TEMA,     tema); }
export function llegirTema()           { return localStorage.getItem(CLAUS.TEMA) ?? "clar"; }

export function desarFirmware(clau)    { localStorage.setItem(CLAUS.FIRMWARE, clau); }
export function llegirFirmware()       { return localStorage.getItem(CLAUS.FIRMWARE) ?? null; }

export function desarEsborrar(val)     { localStorage.setItem(CLAUS.ESBORRAR, val ? "1" : "0"); }
export function llegirEsborrar()       { return localStorage.getItem(CLAUS.ESBORRAR) === "1"; }

export function desarVerificar(val)    { localStorage.setItem(CLAUS.VERIFICAR, val ? "1" : "0"); }
export function llegirVerificar()      { return localStorage.getItem(CLAUS.VERIFICAR) === "1"; }

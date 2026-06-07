// esptool-helper.js — capa de baix nivell per a esptool-js 0.5.7
// Gestiona connexió, detecció de xip, esborrat i escriptura.

import { ESPLoader, Transport } from "./esptool-bundle.js";

// Xips suportats i el seu tipus canònic
const CHIP_ESP32   = "ESP32";
const CHIP_ESP32S3 = "ESP32-S3";
const CHIPS_SUPORTATS = [CHIP_ESP32, CHIP_ESP32S3];

let _transport = null;
let _esploader = null;

/**
 * Allibera el port sèrie si estava obert.
 */
export async function desconnectar() {
  if (_transport) {
    try { await _transport.disconnect(); } catch (_) {}
    _transport = null;
  }
  _esploader = null;
}

/**
 * Connecta al port sèrie, inicialitza esptool-js i retorna el nom del xip.
 * @param {SerialPort} port - Port obtingut de navigator.serial.requestPort()
 * @param {(msg: string) => void} log - Callback per a missatges de log
 * @returns {Promise<string>} Nom del xip ("ESP32" o "ESP32-S3")
 * @throws {Error} Si el xip no és suportat o hi ha error de connexió
 */
export async function connectarIDetectarXip(port, log) {
  await desconnectar();

  const loaderConfig = {
    transport: null,        // s'assigna a continuació
    baudrate: 115200,
    romBaudrate: 115200,
    enableTracing: false,
    debugLogging: false,
  };

  _transport = new Transport(port, true);
  loaderConfig.transport = _transport;

  _esploader = new ESPLoader(loaderConfig);

  // main() fa detectChip + carrega stub flasher
  await _esploader.main();

  const chipName = _esploader.chip?.CHIP_NAME ?? "";

  if (!CHIPS_SUPORTATS.includes(chipName)) {
    await desconnectar();
    throw new Error("CHIP_NO_SUPORTAT:" + chipName);
  }

  log && log("Xip detectat: " + chipName);
  return chipName;
}

/**
 * Esborra tota la Flash del xip.
 * @param {(pct: number) => void} onProgress
 */
export async function esborrarFlash(onProgress) {
  if (!_esploader) throw new Error("No connectat");
  onProgress && onProgress(0);
  await _esploader.eraseFlash();
  onProgress && onProgress(100);
}

/**
 * Grava un conjunt de fitxers a la Flash.
 * @param {Array<{data: string, address: number}>} fileArray
 *   - data: contingut binari com a binary string (bstr)
 *   - address: adreça d'inici (0x0 per a merged.bin)
 * @param {object} opts
 *   - eraseAll {boolean} esborra tot primer (si no s'ha fet abans)
 *   - compress  {boolean} usa compressió deflate (recomanat: true)
 *   - onProgress {(fileIndex, written, total) => void}
 */
export async function gravarFlash(fileArray, opts = {}) {
  if (!_esploader) throw new Error("No connectat");

  await _esploader.writeFlash({
    fileArray,
    flashSize:    "keep",
    flashMode:    "keep",
    flashFreq:    "keep",
    eraseAll:     opts.eraseAll  ?? false,
    compress:     opts.compress  ?? true,
    reportProgress: opts.onProgress ?? null,
  });
}

/**
 * Converteix un ArrayBuffer en binary string (format que espera esptool-js).
 * @param {ArrayBuffer} buffer
 * @returns {string}
 */
export function arrayBufferToBstr(buffer) {
  const bytes = new Uint8Array(buffer);
  let bstr = "";
  // Per a buffers grans, processem en blocs per evitar stack overflow
  const BLOC = 8192;
  for (let i = 0; i < bytes.length; i += BLOC) {
    bstr += String.fromCharCode.apply(null, bytes.subarray(i, i + BLOC));
  }
  return bstr;
}

/**
 * Retorna el chipName del loader actiu (o null si no connectat).
 */
export function getChipName() {
  return _esploader?.chip?.CHIP_NAME ?? null;
}

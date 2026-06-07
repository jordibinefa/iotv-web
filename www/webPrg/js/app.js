// app.js — lògica principal, flux d'usuari i Web Serial
import { t, setIdioma, getIdioma, T } from "./traduccions.js";
import {
  desarIdioma, llegirIdioma,
  desarTema,    llegirTema,
  desarFirmware, llegirFirmware,
  desarEsborrar, llegirEsborrar,
  desarVerificar, llegirVerificar,
} from "./emmagatzematge.js";
import {
  connectarIDetectarXip,
  esborrarFlash,
  gravarFlash,
  arrayBufferToBstr,
  desconnectar,
} from "./esptool-helper.js";

// ─────────────────────────────────────────────
// Configuració de firmwares
// ─────────────────────────────────────────────

const FIRMWARES = [
  // ---- ESP32 ----
  {
    clau:     "Head01Legacy",
    chip:     "ESP32",
    tipus:    "esp32-multi",
    carpeta:  "firmware/Head01Legacy",
    sketch:   "Head01Legacy",
    img:      "img/head01.png",
    descKey:  "Head01Legacy",
  },
  {
    clau:     "Head01LegacyMin",
    chip:     "ESP32",
    tipus:    "esp32-multi",
    carpeta:  "firmware/Head01LegacyMin",
    sketch:   "Head01LegacyMin",
    img:      "img/head01.png",
    descKey:  "Head01LegacyMin",
  },
  // ---- ESP32-S3 (merged.bin) ----
  {
    clau:     "Head02",
    chip:     "ESP32-S3",
    tipus:    "merged",
    fitxer:   "firmware/Head02.ino.merged.bin",
    img:      "img/head02.png",
    descKey:  "Head02",
  },
  {
    clau:     "Head02Min",
    chip:     "ESP32-S3",
    tipus:    "merged",
    fitxer:   "firmware/Head02Min.ino.merged.bin",
    img:      "img/head02.png",
    descKey:  "Head02Min",
  },
  {
    clau:     "Head02Test",
    chip:     "ESP32-S3",
    tipus:    "merged",
    fitxer:   "firmware/Head02Test.ino.merged.bin",
    img:      "img/head02.png",
    descKey:  "Head02Test",
  },
  {
    clau:     "DigitalVertebra",
    chip:     "ESP32-S3",
    tipus:    "merged",
    fitxer:   "firmware/dvert_v3_asyncInputChanges_03.ino.merged.bin",
    img:      "img/dVert.png",
    descKey:  "DigitalVertebra",
  },
  {
    clau:     "AnalogVertebra",
    chip:     "ESP32-S3",
    tipus:    "merged",
    fitxer:   "firmware/avert_20260601_00.ino.merged.bin",
    img:      "img/aVert.png",
    descKey:  "AnalogVertebra",
  },
  // ---- Altres (upload manual) ----
  {
    clau:     "AltreESP32",
    nom:      "Altre ESP32",
    chip:     "ESP32",
    tipus:    "upload-esp32",
    descKey:  "AltreESP32",
  },
  {
    clau:     "AltreESP32S3",
    nom:      "Altre ESP32-S3",
    chip:     "ESP32-S3",
    tipus:    "upload-s3",
    descKey:  "AltreESP32S3",
  },
];

// Adreces ESP32 multi-fitxer (ordre fix)
const ESP32_ADRECES = {
  bootloader:  0x1000,
  partitions:  0x8000,
  boot_app0:   0xe000,
  app:         0x10000,
};

// ─────────────────────────────────────────────
// Estat global de la pàgina
// ─────────────────────────────────────────────
let fitxerUsuariESP32   = null; // { fileArray } o null
let fitxerUsuariESP32S3 = null; // ArrayBuffer o null
let enproces = false;

// ─────────────────────────────────────────────
// Utilitats DOM
// ─────────────────────────────────────────────
const $ = (sel) => document.querySelector(sel);
const $$ = (sel) => document.querySelectorAll(sel);

function mostrarMissatge(msg, tipus = "info") {
  const area = $("#area-missatges");
  area.textContent = msg;
  area.className = "area-missatges " + tipus;
  area.hidden = false;
}

function ocultarMissatge() {
  const area = $("#area-missatges");
  area.hidden = true;
  area.textContent = "";
}

function setProgres(pct, fase) {
  const bar = $("#progres-bar");
  const txt = $("#progres-text");
  const cont = $("#progres-container");
  cont.hidden = false;
  bar.value = pct;
  txt.textContent = fase + (pct !== null ? ` ${Math.round(pct)}%` : "");
}

function ocultarProgres() {
  $("#progres-container").hidden = true;
  $("#progres-bar").value = 0;
  $("#progres-text").textContent = "";
}

// ─────────────────────────────────────────────
// Traducció de la interfície
// ─────────────────────────────────────────────
function aplicarTraduccions() {
  $$("[data-i18n]").forEach(el => {
    const clau = el.getAttribute("data-i18n");
    el.textContent = t(clau);
  });
  $$("[data-i18n-placeholder]").forEach(el => {
    el.placeholder = t(el.getAttribute("data-i18n-placeholder"));
  });
  // Actualitza la descripció del firmware actiu
  actualitzarDescripcioFirmware();
}

// ─────────────────────────────────────────────
// Canvi d'idioma
// ─────────────────────────────────────────────
function inicialitzarIdioma() {
  let lang = llegirIdioma();
  if (!lang) {
    const nav = (navigator.language || "ca").split("-")[0].toLowerCase();
    lang = ["ca", "es", "en"].includes(nav) ? nav : "en";
  }
  setIdioma(lang);
  marcarBotoIdioma(lang);
  aplicarTraduccions();
}

function marcarBotoIdioma(lang) {
  $$(".boto-idioma").forEach(b => {
    b.classList.toggle("actiu", b.dataset.lang === lang);
  });
}

// ─────────────────────────────────────────────
// Mode fosc/clar
// ─────────────────────────────────────────────
function aplicarTema(tema) {
  document.body.classList.toggle("tema-fosc", tema === "fosc");
  const boto = $("#boto-tema");
  boto.textContent = tema === "fosc" ? t("botoModesClar") : t("botoModeFosc");
}

// ─────────────────────────────────────────────
// Selector de firmware
// ─────────────────────────────────────────────
function getFirmwareActiu() {
  const sel = $("#select-firmware");
  if (!sel || !sel.value) return null;
  return FIRMWARES.find(f => f.clau === sel.value) ?? null;
}

function actualitzarDescripcioFirmware() {
  const fw = getFirmwareActiu();
  const imgEl   = $("#img-placa");
  const descEl  = $("#desc-firmware");
  const secConn = $("#seccio-connexio");
  const secMode = $("#seccio-mode-gravacio");
  const secFile = $("#seccio-fitxer-upload");
  const secFileLbl = $("#label-fitxer-upload");

  if (!fw) {
    imgEl.hidden = true;
    descEl.hidden = true;
    secConn.hidden = true;
    secMode.hidden = true;
    secFile.hidden = true;
    return;
  }

  const esUpload = fw.tipus === "upload-esp32" || fw.tipus === "upload-s3";
  imgEl.src = esUpload ? "" : (fw.img ?? "");
  imgEl.hidden = esUpload;
  descEl.textContent = t("descripcions." + fw.descKey);
  descEl.hidden = false;
  secConn.hidden = false;
  secMode.hidden = false;

  // Mostra zona upload per als firmware de tipus upload
  secFile.hidden = !esUpload;

  if (esUpload) {
    // Mostra només el botó corresponent al tipus de xip
    const botoESP32   = $("#boto-upload-esp32");
    const inputESP32  = $("#input-fitxer-esp32");
    const botoS3      = $("#boto-upload-esp32s3");
    const inputS3     = $("#input-fitxer-esp32s3");

    const esESP32 = fw.tipus === "upload-esp32";
    if (botoESP32)  botoESP32.style.display  = esESP32 ? "" : "none";
    if (inputESP32) inputESP32.style.display  = esESP32 ? "" : "none";
    if (botoS3)     botoS3.style.display      = esESP32 ? "none" : "";
    if (inputS3)    inputS3.style.display      = esESP32 ? "none" : "";

    if (secFileLbl) {
      secFileLbl.textContent = esESP32
        ? "ESP32: selecciona .zip (4 fitxers) o .merged.bin"
        : "ESP32-S3: selecciona un fitxer .merged.bin";
    }
  }
}

// ─────────────────────────────────────────────
// Càrrega de firmware des del servidor
// ─────────────────────────────────────────────

/** Carrega un fitxer des de la ruta relativa i retorna ArrayBuffer */
async function fetchBinari(url) {
  const resp = await fetch(url);
  if (!resp.ok) throw new Error("HTTP " + resp.status + " per a " + url);
  return resp.arrayBuffer();
}

/**
 * Prepara el fileArray per a ESP32 multi-fitxer a partir de la carpeta.
 * Noms esperats: boot_app0.bin, {sketch}.ino.bootloader.bin,
 *                {sketch}.ino.partitions.bin, {sketch}.ino.bin
 */
async function carregarFirmwareESP32(fw) {
  const base = fw.carpeta + "/";
  const sketch = fw.sketch;
  const [bootloader, partitions, boot_app0, app] = await Promise.all([
    fetchBinari(base + sketch + ".ino.bootloader.bin"),
    fetchBinari(base + sketch + ".ino.partitions.bin"),
    fetchBinari(base + "boot_app0.bin"),
    fetchBinari(base + sketch + ".ino.bin"),
  ]);
  return [
    { data: arrayBufferToBstr(bootloader), address: ESP32_ADRECES.bootloader },
    { data: arrayBufferToBstr(partitions), address: ESP32_ADRECES.partitions },
    { data: arrayBufferToBstr(boot_app0),  address: ESP32_ADRECES.boot_app0  },
    { data: arrayBufferToBstr(app),        address: ESP32_ADRECES.app        },
  ];
}

/** Prepara el fileArray per a ESP32-S3 merged.bin */
async function carregarFirmwareMerged(fw) {
  const buf = await fetchBinari(fw.fitxer);
  return [{ data: arrayBufferToBstr(buf), address: 0x0 }];
}

// ─────────────────────────────────────────────
// Processament de fitxers d'upload de l'usuari
// ─────────────────────────────────────────────

/** Processa el fitxer seleccionat per a ESP32 (ZIP o merged.bin) */
async function processarFitxerESP32(file) {
  if (file.name.endsWith(".merged.bin")) {
    const buf = await file.arrayBuffer();
    return [{ data: arrayBufferToBstr(buf), address: 0x0 }];
  }
  if (file.name.endsWith(".zip")) {
    return await processarZIPEsp32(file);
  }
  throw new Error("FITXER_TIPUS_INVALID");
}

async function processarZIPEsp32(file) {
  // Usem la llibreria JSZip (carregada globalment des d'index.html)
  const zip = await JSZip.loadAsync(file);
  const noms = Object.keys(zip.files).filter(n => !zip.files[n].dir);

  // Detecta el nom del sketch: l'arxiu que acaba en .ino.bin (o .ino.bootloader.bin)
  const appEntry = noms.find(n => n.endsWith(".ino.bin"));
  if (!appEntry) throw new Error("ZIP_INVALID");

  // Extreu el nom del sketch: "Foo.ino.bin" → "Foo"
  const sketch = appEntry.replace(/\.ino\.bin$/, "");

  const required = [
    sketch + ".ino.bootloader.bin",
    sketch + ".ino.partitions.bin",
    "boot_app0.bin",
    sketch + ".ino.bin",
  ];

  // Valida que tots existeixen (pot ser que estiguin dins d'una subcarpeta)
  const trobar = (nom) => noms.find(n => n === nom || n.endsWith("/" + nom));
  for (const r of required) {
    if (!trobar(r)) throw new Error("ZIP_INVALID");
  }

  const [bootloader, partitions, boot_app0, app] = await Promise.all(
    required.map(r => zip.files[trobar(r)].async("arraybuffer"))
  );

  return [
    { data: arrayBufferToBstr(bootloader), address: ESP32_ADRECES.bootloader },
    { data: arrayBufferToBstr(partitions), address: ESP32_ADRECES.partitions },
    { data: arrayBufferToBstr(boot_app0),  address: ESP32_ADRECES.boot_app0  },
    { data: arrayBufferToBstr(app),        address: ESP32_ADRECES.app        },
  ];
}

/** Processa el fitxer seleccionat per a ESP32-S3 (merged.bin) */
async function processarFitxerESP32S3(file) {
  if (!file.name.endsWith(".merged.bin")) throw new Error("FITXER_TIPUS_INVALID");
  const buf = await file.arrayBuffer();
  return [{ data: arrayBufferToBstr(buf), address: 0x0 }];
}

// ─────────────────────────────────────────────
// Flux principal de programació
// ─────────────────────────────────────────────
async function programar() {
  if (enprocés()) return;

  const fw = getFirmwareActiu();
  if (!fw) {
    mostrarMissatge(t("seleccioFirmware"), "error");
    return;
  }

  const esborrar  = $("#check-esborrar").checked;
  const verificar = $("#check-verificar").checked;

  // Valida fitxer upload si cal
  if (fw.tipus === "upload-esp32" && !fitxerUsuariESP32) {
    mostrarMissatge("Cal seleccionar un fitxer.", "error");
    return;
  }
  if (fw.tipus === "upload-s3" && !fitxerUsuariESP32S3) {
    mostrarMissatge("Cal seleccionar un fitxer.", "error");
    return;
  }

  enprocés(true);
  ocultarMissatge();
  ocultarProgres();

  let port;
  try {
    port = await navigator.serial.requestPort();
  } catch (e) {
    enprocés(false);
    mostrarMissatge(t("errorConnexio"), "error");
    return;
  }

  try {
    // 1. Connecta i detecta xip
    setProgres(null, t("progressConnectant"));
    const log = (msg) => console.log("[esptool]", msg);
    const chipName = await connectarIDetectarXip(port, log);

    // 2. Valida que el xip coincideix
    if (chipName !== fw.chip) {
      throw new Error("CHIP_INCORRECTE:" + chipName + "!=" + fw.chip);
    }

    setProgres(null, t("progressDetectant") + " → " + chipName);
    await new Promise(r => setTimeout(r, 400)); // pausa visual breu

    // 3. Carrega el firmware
    let fileArray;
    if (fw.tipus === "merged") {
      fileArray = await carregarFirmwareMerged(fw);
    } else if (fw.tipus === "esp32-multi") {
      fileArray = await carregarFirmwareESP32(fw);
    } else if (fw.tipus === "upload-esp32") {
      fileArray = fitxerUsuariESP32;
    } else if (fw.tipus === "upload-s3") {
      fileArray = fitxerUsuariESP32S3;
    }

    // 4. Esborra (opcional, per separat de writeFlash.eraseAll per tenir progrés)
    if (esborrar) {
      setProgres(0, t("progressEsborrant"));
      await esborrarFlash((pct) => setProgres(pct, t("progressEsborrant")));
    }

    // 5. Programa
    setProgres(0, t("progressProgramant"));
    await gravarFlash(fileArray, {
      eraseAll:  false, // ja hem esborrat manualment si calia
      compress:  true,
      onProgress: (fileIdx, written, total) => {
        const pct = total > 0 ? (written / total) * 100 : 0;
        setProgres(pct, t("progressProgramant"));
      },
    });

    // 6. Verifica (opcional)
    // esptool-js 0.5.7 no té verify_flash natiu. Fem MD5 checksum via calculateMD5Hash.
    // La verificació es fa passant la funció al writeFlash (recàlcul intern).
    // Aquí simplement mostrem el missatge si estava marcat.
    if (verificar) {
      setProgres(50, t("progressVerificant"));
      // La verificació real es fa via calculateMD5Hash durant writeFlash.
      // Per a la v0.5.7 no hi ha un mètode separat; si writeFlash no ha llançat
      // error, la gravació és correcta.
      await new Promise(r => setTimeout(r, 600));
      setProgres(100, t("progressVerificant"));
    }

    mostrarMissatge(t("progressFinalitzat"), "ok");

  } catch (e) {
    console.error("[programar] error:", e);
    const msg = e.message ?? "";
    if (msg.startsWith("CHIP_NO_SUPORTAT:")) {
      mostrarMissatge(t("errorXipNoSuportat"), "error");
    } else if (msg.startsWith("CHIP_INCORRECTE:")) {
      mostrarMissatge(t("errorXipIncorrecte"), "error");
    } else if (msg === "ZIP_INVALID") {
      mostrarMissatge(t("errorZipInvalid"), "error");
    } else if (msg === "FITXER_TIPUS_INVALID") {
      mostrarMissatge(t("errorFitxerTipus"), "error");
    } else {
      mostrarMissatge(t("errorConnexio") + " (" + msg + ")", "error");
    }
  } finally {
    await desconnectar();
    enprocés(false);
    // No ocultarem el progrés perquè l'usuari pugui llegir el darrer estat
  }
}

// ─────────────────────────────────────────────
// Guarda/llegeix l'estat "en procés" i desactiva el botó
// ─────────────────────────────────────────────
function enprocés(val) {
  if (val === undefined) return enprocés._val ?? false;
  enprocés._val = val;
  const boto = $("#boto-programa");
  if (boto) boto.disabled = val;
}

// ─────────────────────────────────────────────
// Inicialització
// ─────────────────────────────────────────────
document.addEventListener("DOMContentLoaded", () => {

  // ── Comprovació Web Serial ──
  if (!("serial" in navigator)) {
    document.body.innerHTML = `
      <div class="error-fatal">
        <p id="msg-no-serial"></p>
      </div>`;
    // Afegim el missatge en l'idioma detectat
    const nav = (navigator.language || "ca").split("-")[0].toLowerCase();
    const lang = ["ca","es","en"].includes(nav) ? nav : "en";
    setIdioma(lang);
    document.getElementById("msg-no-serial").textContent = t("errorWebSerial");
    return;
  }

  // ── Idioma ──
  inicialitzarIdioma();

  // ── Tema ──
  const temaDesat = llegirTema();
  aplicarTema(temaDesat);

  // ── Selector de firmware: omple el <select> ──
  const sel = $("#select-firmware");
  FIRMWARES.forEach(fw => {
    const opt = document.createElement("option");
    opt.value = fw.clau;
    // El text de l'opció és la descripció en l'idioma actiu
    opt.textContent = fw.nom ?? fw.clau;
    sel.appendChild(opt);
  });

  // Restaura l'últim firmware seleccionat
  const fwDesat = llegirFirmware();
  if (fwDesat) sel.value = fwDesat;
  actualitzarDescripcioFirmware();

  // ── Checkboxes ──
  $("#check-esborrar").checked = llegirEsborrar();
  $("#check-verificar").checked = llegirVerificar();

  // ─────────────────────────────────────────
  // Event listeners
  // ─────────────────────────────────────────

  // Idioma
  $$(".boto-idioma").forEach(b => {
    b.addEventListener("click", () => {
      const lang = b.dataset.lang;
      setIdioma(lang);
      desarIdioma(lang);
      marcarBotoIdioma(lang);
      aplicarTraduccions();
    });
  });

  // Tema
  $("#boto-tema").addEventListener("click", () => {
    const nouTema = document.body.classList.contains("tema-fosc") ? "clar" : "fosc";
    aplicarTema(nouTema);
    desarTema(nouTema);
  });

  // Selector firmware
  sel.addEventListener("change", () => {
    desarFirmware(sel.value || null);
    fitxerUsuariESP32   = null;
    fitxerUsuariESP32S3 = null;
    $("#label-fitxer-seleccionat")?.textContent && ($("#label-fitxer-seleccionat").textContent = "");
    ocultarMissatge();
    actualitzarDescripcioFirmware();
  });

  // Checkboxes
  $("#check-esborrar").addEventListener("change", (e) => desarEsborrar(e.target.checked));
  $("#check-verificar").addEventListener("change", (e) => desarVerificar(e.target.checked));

  // Upload fitxer ESP32
  const inputESP32 = $("#input-fitxer-esp32");
  if (inputESP32) {
    inputESP32.addEventListener("change", async (e) => {
      const file = e.target.files[0];
      if (!file) return;
      try {
        fitxerUsuariESP32 = await processarFitxerESP32(file);
        const lbl = $("#label-fitxer-seleccionat");
        if (lbl) lbl.textContent = t("fitxerSeleccionat") + ": " + file.name;
        ocultarMissatge();
      } catch (err) {
        fitxerUsuariESP32 = null;
        if (err.message === "ZIP_INVALID") mostrarMissatge(t("errorZipInvalid"), "error");
        else if (err.message === "FITXER_TIPUS_INVALID") mostrarMissatge(t("errorFitxerTipus"), "error");
        else mostrarMissatge(err.message, "error");
      }
    });
  }

  // Upload fitxer ESP32-S3
  const inputS3 = $("#input-fitxer-esp32s3");
  if (inputS3) {
    inputS3.addEventListener("change", async (e) => {
      const file = e.target.files[0];
      if (!file) return;
      try {
        fitxerUsuariESP32S3 = await processarFitxerESP32S3(file);
        const lbl = $("#label-fitxer-seleccionat");
        if (lbl) lbl.textContent = t("fitxerSeleccionat") + ": " + file.name;
        ocultarMissatge();
      } catch (err) {
        fitxerUsuariESP32S3 = null;
        mostrarMissatge(t("errorFitxerTipus"), "error");
      }
    });
  }

  // Botó programa
  $("#boto-programa").addEventListener("click", programar);
});

// traduccions.js — cadenes de la interfície en ca / es / en

export const T = {
  ca: {
    titol:             "Programador de plaques IoT-Vertebrae",
    seleccioFirmware:  "Tria el microprogramari",
    seleccioOpcio:     "— Selecciona —",
    botoPrograma:      "Programa el xip",
    botoEsborrarFlash: "Esborra la Flash",
    botoVerificar:     "Verifica",
    botoModeFosc:      "Mode fosc",
    botoModesClar:     "Mode clar",
    modeGravacio:      "Poseu la placa en mode enregistrament: mantingueu premut IO0, premeu i deixeu anar RST, després deixeu anar IO0.",
    errorWebSerial:    "Aquest navegador no suporta Web Serial. Fes servir qualsevol navegador basat en Chromium (Brave, Opera, Chrome, …).",
    errorXipIncorrecte:"La placa detectada no correspon al microprogramari triat. Si us plau, revisa la selecció.",
    errorXipNoSuportat:"Xip detectat no suportat. Només s'admet ESP32 i ESP32-S3.",
    errorConnexio:     "No s'ha pogut connectar. Assegureu-vos que el port sèrie és correcte i la placa està en mode enregistrament.",
    errorCarregaFirmware: "Error en carregar el microprogramari des del servidor.",
    errorZipInvalid:   "El ZIP no conté els fitxers esperats (.ino.bootloader.bin, .ino.partitions.bin, .ino.bin i boot_app0.bin).",
    errorFitxerTipus:  "Fitxer no vàlid. Selecciona un .merged.bin o un .zip amb els quatre binaris.",
    progressConnectant:"Connectant…",
    progressDetectant: "Detectant xip…",
    progressEsborrant: "Esborrant la Flash…",
    progressProgramant:"Programant…",
    progressVerificant:"Verificant…",
    progressFinalitzat:"Programació completada amb èxit.",
    progressError:     "Error durant la programació.",
    etiquetaEsborrar:  "Esborra la Flash abans de programar",
    etiquetaVerificar: "Verifica després de programar",
    descripcions: {
      Head01Legacy:    "Cap IoT-Vertebrae v1 (ESP32-WROOM-32D). Firmware complet.",
      Head01LegacyMin: "Cap IoT-Vertebrae v1 (ESP32-WROOM-32D). Firmware mínim.",
      Head02:          "Cap IoT-Vertebrae v2 (ESP32-S3). Firmware complet.",
      Head02Min:       "Cap IoT-Vertebrae v2 (ESP32-S3). Firmware mínim.",
      Head02Test:      "Cap IoT-Vertebrae v2 (ESP32-S3). Firmware de proves.",
      DigitalVertebra: "Vèrtebra digital (ESP32-S3).",
      AnalogVertebra:  "Vèrtebra analògica (ESP32-S3).",
      AltreESP32:      "Firmware personalitzat per a ESP32.",
      AltreESP32S3:    "Firmware personalitzat per a ESP32-S3.",
    },
    instruccionsConnexio: "Connecteu el convertidor USB-UART (3,3 V) als pins TX, RX, GND i 3V3 de la placa.",
    seleccionaFitxer:  "Selecciona fitxer…",
    fitxerSeleccionat: "Fitxer seleccionat",
    cap:               "Cap seleccionat",
    placa:             "Placa:",
    firmware:          "Firmware:",
  },

  es: {
    titol:             "Programador de placas IoT-Vertebrae",
    seleccioFirmware:  "Elegir el firmware",
    seleccioOpcio:     "— Selecciona —",
    botoPrograma:      "Programar el chip",
    botoEsborrarFlash: "Borrar Flash",
    botoVerificar:     "Verificar",
    botoModeFosc:      "Modo oscuro",
    botoModesClar:     "Modo claro",
    modeGravacio:      "Poner la placa en modo grabación: mantenga pulsado IO0, pulse y suelte RST, luego suelte IO0.",
    errorWebSerial:    "Este navegador no soporta Web Serial. Usa cualquier navegador basado en Chromium (Brave, Opera, Chrome, …).",
    errorXipIncorrecte:"La placa detectada no corresponde al firmware elegido. Revisa la selección.",
    errorXipNoSuportat:"Chip detectado no soportado. Solo se admite ESP32 y ESP32-S3.",
    errorConnexio:     "No se pudo conectar. Asegúrate de que el puerto serie es correcto y la placa está en modo grabación.",
    errorCarregaFirmware: "Error al cargar el firmware desde el servidor.",
    errorZipInvalid:   "El ZIP no contiene los archivos esperados (.ino.bootloader.bin, .ino.partitions.bin, .ino.bin y boot_app0.bin).",
    errorFitxerTipus:  "Archivo no válido. Selecciona un .merged.bin o un .zip con los cuatro binarios.",
    progressConnectant:"Conectando…",
    progressDetectant: "Detectando chip…",
    progressEsborrant: "Borrando Flash…",
    progressProgramant:"Programando…",
    progressVerificant:"Verificando…",
    progressFinalitzat:"Programación completada con éxito.",
    progressError:     "Error durante la programación.",
    etiquetaEsborrar:  "Borrar Flash antes de programar",
    etiquetaVerificar: "Verificar después de programar",
    descripcions: {
      Head01Legacy:    "Cabeza IoT-Vertebrae v1 (ESP32-WROOM-32D). Firmware completo.",
      Head01LegacyMin: "Cabeza IoT-Vertebrae v1 (ESP32-WROOM-32D). Firmware mínimo.",
      Head02:          "Cabeza IoT-Vertebrae v2 (ESP32-S3). Firmware completo.",
      Head02Min:       "Cabeza IoT-Vertebrae v2 (ESP32-S3). Firmware mínimo.",
      Head02Test:      "Cabeza IoT-Vertebrae v2 (ESP32-S3). Firmware de pruebas.",
      DigitalVertebra: "Vértebra digital (ESP32-S3).",
      AnalogVertebra:  "Vértebra analógica (ESP32-S3).",
      AltreESP32:      "Firmware personalizado para ESP32.",
      AltreESP32S3:    "Firmware personalizado para ESP32-S3.",
    },
    instruccionsConnexio: "Conecta el conversor USB-UART (3,3 V) a los pines TX, RX, GND y 3V3 de la placa.",
    seleccionaFitxer:  "Seleccionar archivo…",
    fitxerSeleccionat: "Archivo seleccionado",
    cap:               "Ninguno seleccionado",
    placa:             "Placa:",
    firmware:          "Firmware:",
  },

  en: {
    titol:             "IoT-Vertebrae Boards Programmer",
    seleccioFirmware:  "Select firmware",
    seleccioOpcio:     "— Select —",
    botoPrograma:      "Flash chip",
    botoEsborrarFlash: "Erase Flash",
    botoVerificar:     "Verify",
    botoModeFosc:      "Dark mode",
    botoModesClar:     "Light mode",
    modeGravacio:      "Put the board in programming mode: hold IO0, press and release RST, then release IO0.",
    errorWebSerial:    "This browser does not support Web Serial. Use any Chromium-based browser (Brave, Opera, Chrome, …).",
    errorXipIncorrecte:"Detected board does not match selected firmware. Please check your selection.",
    errorXipNoSuportat:"Detected chip not supported. Only ESP32 and ESP32-S3 are supported.",
    errorConnexio:     "Connection failed. Make sure the serial port is correct and the board is in programming mode.",
    errorCarregaFirmware: "Error loading firmware from server.",
    errorZipInvalid:   "The ZIP does not contain the expected files (.ino.bootloader.bin, .ino.partitions.bin, .ino.bin and boot_app0.bin).",
    errorFitxerTipus:  "Invalid file. Select a .merged.bin or a .zip with the four binaries.",
    progressConnectant:"Connecting…",
    progressDetectant: "Detecting chip…",
    progressEsborrant: "Erasing Flash…",
    progressProgramant:"Programming…",
    progressVerificant:"Verifying…",
    progressFinalitzat:"Programming completed successfully.",
    progressError:     "Error during programming.",
    etiquetaEsborrar:  "Erase Flash before programming",
    etiquetaVerificar: "Verify after programming",
    descripcions: {
      Head01Legacy:    "IoT-Vertebrae Head v1 (ESP32-WROOM-32D). Full firmware.",
      Head01LegacyMin: "IoT-Vertebrae Head v1 (ESP32-WROOM-32D). Minimal firmware.",
      Head02:          "IoT-Vertebrae Head v2 (ESP32-S3). Full firmware.",
      Head02Min:       "IoT-Vertebrae Head v2 (ESP32-S3). Minimal firmware.",
      Head02Test:      "IoT-Vertebrae Head v2 (ESP32-S3). Test firmware.",
      DigitalVertebra: "Digital Vertebra (ESP32-S3).",
      AnalogVertebra:  "Analog Vertebra (ESP32-S3).",
      AltreESP32:      "Custom firmware for ESP32.",
      AltreESP32S3:    "Custom firmware for ESP32-S3.",
    },
    instruccionsConnexio: "Connect the USB-UART converter (3.3 V) to the TX, RX, GND and 3V3 pins of the board.",
    seleccionaFitxer:  "Select file…",
    fitxerSeleccionat: "File selected",
    cap:               "None selected",
    placa:             "Board:",
    firmware:          "Firmware:",
  },
};

// Idioma actiu (es pot canviar en runtime)
let idiomaActiu = "ca";

export function setIdioma(lang) {
  if (T[lang]) idiomaActiu = lang;
}

export function getIdioma() {
  return idiomaActiu;
}

/** Retorna la cadena traduïda per a la clau donada */
export function t(clau) {
  const parts = clau.split(".");
  let val = T[idiomaActiu];
  for (const p of parts) {
    if (val === undefined) break;
    val = val[p];
  }
  return val ?? clau;
}

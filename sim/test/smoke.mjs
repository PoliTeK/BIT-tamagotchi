// Prova automatica del simulatore senza browser (Node 18+): avvia il firmware in WebAssembly, fa il primo
// avvio con dei tocchi e salva gli screenshot in PNG. Esce con errore se lo schermo resta nero.
//   node sim/test/smoke.mjs build-sim/www [cartella-screenshot]
import {createRequire} from "node:module";
import {mkdirSync, writeFileSync} from "node:fs";
import {join, resolve} from "node:path";
import {deflateSync} from "node:zlib";

const www = resolve(process.argv[2] || "build-sim/www");
const outDir = process.argv[3] ? resolve(process.argv[3]) : null;
const W = 466, H = 466;

const require = createRequire(import.meta.url);
const createBitSim = require(join(www, "bit_sim.js"));

const store = {};
const tones = [];
const M = await createBitSim({
  bitHost: {
    save: (b) => { store.state = b; },
    load: () => store.state || null,
    erase: () => { delete store.state; },
    saveSleep: () => {},
    takeSleep: () => null,
    tone: (f, ms) => tones.push(f),
  },
  print: () => {},
});

M._sim_init();

// Fa passare il tempo a passi di 15 ms, come i fotogrammi della pagina
function run(ms) {
  for (let t = 0; t < ms; t += 15) {
    M._sim_advance_ms(15);
    M._sim_step();
  }
}

function tap(x, y) {
  M._sim_pointer(x, y, 1);
  run(120);
  M._sim_pointer(x, y, 0);
  run(400);
}

function swipe(x0, y0, x1, y1) {
  const steps = 10;
  for (let i = 0; i <= steps; i++) {
    M._sim_pointer(Math.round(x0 + (x1 - x0) * i / steps), Math.round(y0 + (y1 - y0) * i / steps), 1);
    run(15);
  }
  M._sim_pointer(x1, y1, 0);
  run(600);
}

function frame() {
  const ptr = M._sim_frame();
  return M.HEAPU8.slice(ptr, ptr + W * H * 4);
}

function litPixels(px) {
  let n = 0;
  for (let i = 0; i < px.length; i += 4) if (px[i] | px[i + 1] | px[i + 2]) n++;
  return n;
}

function crc32(buf) {
  let c, crc = 0xffffffff;
  for (const b of buf) {
    c = (crc ^ b) & 0xff;
    for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
    crc = (crc >>> 8) ^ c;
  }
  return (crc ^ 0xffffffff) >>> 0;
}

function png(px) {
  const raw = Buffer.alloc((W * 4 + 1) * H);
  for (let y = 0; y < H; y++) {
    raw[y * (W * 4 + 1)] = 0;
    Buffer.from(px.buffer, y * W * 4, W * 4).copy(raw, y * (W * 4 + 1) + 1);
  }
  const chunk = (type, data) => {
    const len = Buffer.alloc(4);
    len.writeUInt32BE(data.length);
    const td = Buffer.concat([Buffer.from(type), data]);
    const crc = Buffer.alloc(4);
    crc.writeUInt32BE(crc32(td));
    return Buffer.concat([len, td, crc]);
  };
  const ihdr = Buffer.alloc(13);
  ihdr.writeUInt32BE(W, 0);
  ihdr.writeUInt32BE(H, 4);
  ihdr[8] = 8;
  ihdr[9] = 6;
  return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk("IHDR", ihdr),
    chunk("IDAT", deflateSync(raw)), chunk("IEND", Buffer.alloc(0))]);
}

// Pixel dell'arancione delle grafiche (0xF48100 in RGB565)
function orangePixels(px) {
  let n = 0;
  for (let i = 0; i < px.length; i += 4) if (px[i] > 230 && px[i + 1] > 120 && px[i + 1] < 140 && px[i + 2] < 10) n++;
  return n;
}

// Corda simulata a freq Hz per ms millisecondi (fondamentale e due armoniche); restituisce la frequenza sentita
function string(freq, ms) {
  const ptr = M._sim_audio_buffer() >> 1;
  let phase = 0;
  for (let t = 0; t < ms; t += 64) {
    const n = 1024;
    for (let i = 0; i < n; i++) {
      M.HEAP16[ptr + i] = 8000 * Math.sin(phase) + 5000 * Math.sin(2 * phase) + 2500 * Math.sin(3 * phase);
      phase += 2 * Math.PI * freq / 16000;
    }
    M._sim_audio_push(n);
    run(64);
  }
  return M._sim_audio_freq();
}

const shots = [];
function shot(name) {
  const px = frame();
  shots.push({name, lit: litPixels(px)});
  if (outDir) {
    mkdirSync(outDir, {recursive: true});
    writeFileSync(join(outDir, `${name}.png`), png(px));
  }
}

// Primo avvio: logo, tre INFO, creazione del Bit, conferma, menu
run(1500); shot("logo");
run(4000); shot("info_1");
tap(233, 359); shot("info_2");
tap(233, 352); shot("info_3");
tap(233, 360); shot("crea_bit");
// Colore dell'interfaccia (prima fila di frecce): l'arancione delle grafiche deve cambiare, poi si torna indietro
const before = orangePixels(frame());
tap(350, 78); shot("crea_bit_colore");
const recolored = orangePixels(frame());
tap(116, 78);
const accentOk = recolored < before / 4;
tap(233, 411); shot("conferma");
tap(300, 363); shot("menu");
run(1000);
swipe(400, 233, 60, 233); shot("menu_pratica");
swipe(400, 233, 60, 233); shot("menu_accorda");
tap(233, 375);
// Corda La (110 Hz) simulata, come la pagina: l'accordatore deve riconoscerla
const tuned = string(110, 1500);
shot("accorda");
// Tendina delle impostazioni sopra l'accordatore: a metà discesa si vede la schermata sotto
M._sim_pointer(233, 40, 1); run(15);
for (let i = 1; i <= 10; i++) { M._sim_pointer(233, 40 + 36 * i, 1); run(15); }
M._sim_pointer(233, 400, 0); run(120); shot("tendina_scende");
run(600); shot("impostazioni");
tap(233, 74 + 2 * 70 + 33); shot("cosmetici");
swipe(60, 233, 400, 233); shot("impostazioni_ritorno");
// Swipe verso l'alto: la tendina risale e scopre l'accordatore
for (let i = 0; i <= 10; i++) { M._sim_pointer(233, 400 - 36 * i, 1); run(15); }
M._sim_pointer(233, 40, 0); run(150); shot("tendina_sale");
run(600); shot("accorda_dopo");

for (const s of shots) console.log(`${s.name.padEnd(14)} ${s.lit} pixel accesi`);
console.log(`suoni richiesti: ${tones.length}, stato salvato: ${store.state ? store.state.length + " byte" : "no"}`);

console.log(`colore dell'interfaccia: arancione ${before} -> ${recolored} pixel`);
console.log(`accordatore: corda a 110 Hz sentita a ${tuned.toFixed(2)} Hz`);

const errors = [];
const dark = shots.filter((s) => s.lit < 500);
if (dark.length) errors.push(`schermo nero in: ${dark.map((s) => s.name).join(", ")}`);
if (!accentOk) errors.push("il colore dell'interfaccia non cambia");
if (Math.abs(tuned - 110) > 1) errors.push("l'accordatore non riconosce la corda simulata");
if (!store.state) errors.push("lo stato non è stato salvato");
if (errors.length) {
  for (const e of errors) console.error(e);
  process.exit(1);
}

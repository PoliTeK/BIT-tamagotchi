// Pagina del simulatore: collega il firmware in WebAssembly (bit_sim.js, da sim/sim_hal.c) al browser.
// Schermo -> <canvas>, mouse/dito -> touch, tasti PWR e BOOT, suoni con WebAudio,
// microfono o corda simulata -> analisi del suono, stato salvato nel localStorage.
"use strict";

(() => {
  const W = 466, H = 466;
  const RATE = 16000;            // frequenza di campionamento dell'analisi, come sul device
  const STATE_KEY = "bit-sim-state";
  const SLEEP_KEY = "bit-sim-sleep";
  const PWR_LONG_MS = 5000;      // come PWR_LONG_PRESS_MS in components/bsp/bsp_power.c
  const BOOT_LONG_MS = 2000;
  const DOUBLE_MS = 350;
  const EV_CLICK = 0, EV_DOUBLE = 1, EV_LONG = 2;
  const BTN_PWR = 0, BTN_BOOT = 1;
  // Corde dell'accordatura standard
  const STRINGS = [
    {name: "E", hz: 82.41}, {name: "A", hz: 110.0}, {name: "D", hz: 146.83},
    {name: "G", hz: 196.0}, {name: "B", hz: 246.94}, {name: "e", hz: 329.63},
  ];

  const $ = (id) => document.getElementById(id);
  const canvas = $("screen");
  const ctx2d = canvas.getContext("2d");
  const image = ctx2d.createImageData(W, H);

  /* ---------- Salvataggio, spegnimento e suoni per il firmware ---------- */

  let audioCtx = null;
  function audio() {
    if (!audioCtx) {
      const AC = window.AudioContext || window.webkitAudioContext;
      if (!AC) return null;
      audioCtx = new AC();
    }
    if (audioCtx.state === "suspended") audioCtx.resume();
    return audioCtx;
  }

  const bitHost = {
    save(bytes) {
      let s = "";
      for (const b of bytes) s += String.fromCharCode(b);
      try { localStorage.setItem(STATE_KEY, btoa(s)); } catch (e) { /* storage pieno o bloccato */ }
    },
    load() {
      let s = null;
      try { s = localStorage.getItem(STATE_KEY); } catch (e) { return null; }
      if (!s) return null;
      const bin = atob(s);
      return Uint8Array.from(bin, (c) => c.charCodeAt(0));
    },
    erase() {
      try { localStorage.removeItem(STATE_KEY); } catch (e) { /* niente */ }
    },
    saveSleep(info) {
      try { sessionStorage.setItem(SLEEP_KEY, JSON.stringify(info)); } catch (e) { /* niente */ }
    },
    takeSleep() {
      try {
        const s = sessionStorage.getItem(SLEEP_KEY);
        sessionStorage.removeItem(SLEEP_KEY);
        return s ? JSON.parse(s) : null;
      } catch (e) {
        return null;
      }
    },
    // Onda quadra con attacco e rilascio di 3 ms, come play_note() in components/audio/bit_audio.c
    tone(freq, ms, delayMs, volume) {
      const ac = audioCtx;  // niente suoni finché l'utente non ha toccato la pagina
      if (!ac || ac.state !== "running" || !freq) return;
      const t0 = ac.currentTime + delayMs / 1000, t1 = t0 + ms / 1000;
      const peak = 0.18 * Math.pow(volume / 100, 1.5);
      const osc = ac.createOscillator();
      const gain = ac.createGain();
      osc.type = "square";
      osc.frequency.value = freq;
      gain.gain.setValueAtTime(0, t0);
      gain.gain.linearRampToValueAtTime(peak, t0 + 0.003);
      gain.gain.setValueAtTime(peak, Math.max(t0 + 0.003, t1 - 0.003));
      gain.gain.linearRampToValueAtTime(0, t1);
      osc.connect(gain).connect(ac.destination);
      osc.start(t0);
      osc.stop(t1 + 0.01);
    },
  };

  /* ---------- Avvio del firmware ---------- */

  let M = null;

  createBitSim({bitHost, print: (t) => console.log(t), printErr: (t) => console.warn(t)}).then((mod) => {
    M = mod;
    M._sim_init();
    M._sim_set_battery_mv(+$("battery").value);
    $("loading").classList.add("hidden");
    requestAnimationFrame(frame);
  }).catch((err) => {
    $("loading").innerHTML = "Errore<br><small>" + String(err).slice(0, 120) + "</small>";
    console.error(err);
  });

  let lastFrame = performance.now();

  function frame(now) {
    const dt = Math.min(now - lastFrame, 200);
    lastFrame = now;
    feedAudio(dt);
    M._sim_step();
    if (M._sim_frame_dirty()) {
      const ptr = M._sim_frame();
      image.data.set(M.HEAPU8.subarray(ptr, ptr + W * H * 4));
      ctx2d.putImageData(image, 0, 0);
    }
    const on = M._sim_screen_on();
    // L'AMOLED regola la luminosità del pannello: qui un filtro sul canvas
    canvas.style.filter = on ? `brightness(${Math.max(0.15, M._sim_brightness() / 100)})` : "brightness(0)";
    $("off").classList.toggle("hidden", !M._sim_powered_off());
    updateAudioStatus();
    requestAnimationFrame(frame);
  }

  /* ---------- Touch ---------- */

  let pointerDown = false;

  function toScreen(e) {
    const r = canvas.getBoundingClientRect();
    const x = Math.round((e.clientX - r.left) * W / r.width);
    const y = Math.round((e.clientY - r.top) * H / r.height);
    return [Math.max(0, Math.min(W - 1, x)), Math.max(0, Math.min(H - 1, y))];
  }

  canvas.addEventListener("pointerdown", (e) => {
    if (!M) return;
    audio();
    pointerDown = true;
    canvas.setPointerCapture(e.pointerId);
    const [x, y] = toScreen(e);
    M._sim_pointer(x, y, 1);
    e.preventDefault();
  });
  canvas.addEventListener("pointermove", (e) => {
    if (!M || !pointerDown) return;
    const [x, y] = toScreen(e);
    M._sim_pointer(x, y, 1);
  });
  const release = (e) => {
    if (!M || !pointerDown) return;
    pointerDown = false;
    const [x, y] = toScreen(e);
    M._sim_pointer(x, y, 0);
  };
  canvas.addEventListener("pointerup", release);
  canvas.addEventListener("pointercancel", release);

  /* ---------- Tasti PWR e BOOT ---------- */

  function button(id, which, longMs, onClick) {
    const el = $(id);
    let timer = null, longFired = false;
    const down = (e) => {
      if (!M) return;
      audio();
      e.preventDefault();
      el.classList.add("held");
      longFired = false;
      timer = setTimeout(() => {
        longFired = true;
        M._sim_button(which, EV_LONG);
      }, longMs);
    };
    const up = () => {
      if (!timer) return;
      clearTimeout(timer);
      timer = null;
      el.classList.remove("held");
      if (!longFired) onClick();
    };
    el.addEventListener("pointerdown", down);
    el.addEventListener("pointerup", up);
    el.addEventListener("pointerleave", up);
  }

  function pwrClick() {
    if (M._sim_powered_off()) {
      location.reload();  // sul device la riaccensione riparte da capo, come un reset
      return;
    }
    M._sim_button(BTN_PWR, EV_CLICK);
  }

  let lastBoot = 0;
  function bootClick() {
    const now = performance.now();
    if (now - lastBoot < DOUBLE_MS) {
      lastBoot = 0;
      M._sim_button(BTN_BOOT, EV_DOUBLE);
    } else {
      lastBoot = now;
      M._sim_button(BTN_BOOT, EV_CLICK);
    }
  }

  button("btn-pwr", BTN_PWR, PWR_LONG_MS, pwrClick);
  button("btn-boot", BTN_BOOT, BOOT_LONG_MS, bootClick);

  $("btn-day").addEventListener("click", () => M && M._sim_button(BTN_BOOT, EV_DOUBLE));
  $("btn-reset").addEventListener("click", () => {
    if (!confirm("Cancellare il Bit salvato in questo browser e ripartire dal primo avvio?")) return;
    bitHost.erase();
    try { sessionStorage.removeItem(SLEEP_KEY); } catch (e) { /* niente */ }
    location.reload();
  });

  const battery = $("battery");
  const batteryOut = $("battery-out");
  function showBattery() {
    batteryOut.textContent = (battery.value / 1000).toFixed(2) + " V";
    if (M) M._sim_set_battery_mv(+battery.value);
  }
  battery.addEventListener("input", showBattery);
  showBattery();

  /* ---------- Suono in ingresso: corda simulata o microfono ---------- */

  let source = "synth";
  let stringIdx = -1;
  let phase = 0, noiseSeed = 12345;
  let synthCarry = 0;
  const detune = $("detune");
  const stringsEl = $("strings");

  STRINGS.forEach((s, i) => {
    const b = document.createElement("button");
    b.textContent = s.name;
    b.title = `${s.name}: ${s.hz} Hz`;
    b.addEventListener("click", () => selectString(stringIdx === i ? -1 : i));
    stringsEl.appendChild(b);
  });

  function selectString(i) {
    stringIdx = i;
    [...stringsEl.children].forEach((b, j) => b.classList.toggle("on", j === i));
    if (i >= 0 && source !== "synth") setSource("synth");
  }

  detune.addEventListener("input", () => {
    $("detune-out").textContent = (detune.value > 0 ? "+" : "") + detune.value + " cent";
  });

  document.querySelectorAll("input[name=src]").forEach((r) => {
    r.addEventListener("change", () => setSource(r.value));
  });

  function setSource(s) {
    source = s;
    document.querySelector(`input[name=src][value=${s}]`).checked = true;
    $("synth-controls").style.opacity = s === "synth" ? 1 : 0.4;
    if (s !== "mic") stopMic();
  }

  // Scrive i campioni nel buffer del firmware e li fa analizzare
  function push(samples) {
    const ptr = M._sim_audio_buffer() >> 1;
    for (let off = 0; off < samples.length; off += 4096) {
      const part = samples.subarray(off, off + 4096);
      M.HEAP16.set(part, ptr);
      M._sim_audio_push(part.length);
    }
  }

  // Corda simulata o silenzio, generati al ritmo del tempo che passa
  function feedAudio(dt) {
    if (!M || !M._sim_listening() || source === "mic") return;
    synthCarry += dt * RATE / 1000;
    const n = Math.min(Math.floor(synthCarry), 8192);
    synthCarry -= n;
    if (n <= 0) return;
    const out = new Int16Array(n);
    if (source === "synth" && stringIdx >= 0) {
      // Fondamentale più due armoniche e un po' di rumore, come bit_audio_selftest()
      const f = STRINGS[stringIdx].hz * Math.pow(2, detune.value / 1200);
      const step = 2 * Math.PI * f / RATE;
      for (let i = 0; i < n; i++) {
        noiseSeed = (noiseSeed * 1103515245 + 12345) >>> 0;
        const noise = (((noiseSeed >>> 16) & 0x7fff) - 16384) / 16384;
        out[i] = 8000 * Math.sin(phase) + 5000 * Math.sin(2 * phase) + 2500 * Math.sin(3 * phase) + 300 * noise;
        phase += step;
      }
      phase %= 2 * Math.PI;
    }
    push(out);
  }

  // Microfono: AudioWorklet che passa i campioni, ricampionati a 16 kHz
  let mic = null, micStarting = false, micError = "";

  const WORKLET = `
    class Tap extends AudioWorkletProcessor {
      process(inputs) {
        const ch = inputs[0] && inputs[0][0];
        if (ch) this.port.postMessage(ch.slice(0));
        return true;
      }
    }
    registerProcessor("bit-tap", Tap);`;

  async function startMic() {
    if (mic || micStarting) return;
    micStarting = true;
    micError = "";
    try {
      const ac = audio();
      const stream = await navigator.mediaDevices.getUserMedia({
        audio: {echoCancellation: false, noiseSuppression: false, autoGainControl: false},
      });
      const url = URL.createObjectURL(new Blob([WORKLET], {type: "application/javascript"}));
      await ac.audioWorklet.addModule(url);
      const src = ac.createMediaStreamSource(stream);
      const node = new AudioWorkletNode(ac, "bit-tap");
      const ratio = ac.sampleRate / RATE;
      let pos = 0;
      node.port.onmessage = (e) => {
        if (!M || !M._sim_listening() || source !== "mic") return;
        const x = e.data;
        const out = [];
        // Media dei campioni di ogni intervallo: decimazione con un filtro passa-basso semplice
        for (; pos + ratio <= x.length; pos += ratio) {
          let sum = 0, cnt = 0;
          for (let j = Math.floor(pos); j < Math.floor(pos + ratio); j++) { sum += x[j]; cnt++; }
          out.push(Math.max(-32768, Math.min(32767, Math.round(sum / Math.max(cnt, 1) * 32767 * 2))));
        }
        pos -= x.length;
        if (pos < 0) pos = 0;
        if (out.length) push(Int16Array.from(out));
      };
      src.connect(node);
      mic = {stream, node, src};
    } catch (err) {
      micError = err && err.name === "NotAllowedError" ? "permesso negato" : "non disponibile";
      setSource("synth");
    } finally {
      micStarting = false;
    }
  }

  function stopMic() {
    if (!mic) return;
    mic.src.disconnect();
    mic.node.disconnect();
    mic.stream.getTracks().forEach((t) => t.stop());
    mic = null;
  }

  const NOTE_NAMES = ["Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si"];
  const statusEl = $("audio-status");

  function updateAudioStatus() {
    const listening = M._sim_listening();
    if (listening && source === "mic") startMic();
    if (!listening && mic) stopMic();
    let text;
    if (!listening) {
      text = "Il Bit non sta ascoltando: apri Accorda o una sessione di Pratica.";
    } else if (source === "mic" && !mic) {
      text = micError ? `Microfono ${micError}: uso la corda simulata.` : "Attivo il microfono…";
    } else {
      const f = M._sim_audio_freq();
      if (f > 0) {
        const midi = Math.round(69 + 12 * Math.log2(f / 440));
        text = `Il Bit sente ${f.toFixed(1)} Hz (${NOTE_NAMES[midi % 12]}${Math.floor(midi / 12) - 1})`;
      } else {
        text = source === "mic" ? "Il Bit ascolta il microfono: suona!" : "Il Bit ascolta: scegli una corda.";
      }
    }
    statusEl.textContent = text;
    statusEl.classList.toggle("live", listening);
  }

  /* ---------- Tastiera ---------- */

  window.addEventListener("keydown", (e) => {
    if (!M || e.repeat || e.target.tagName === "INPUT") return;
    const k = e.key.toLowerCase();
    if (k === "p") pwrClick();
    else if (k === "n") M._sim_button(BTN_BOOT, EV_DOUBLE);
    else if (k >= "1" && k <= "6") selectString(stringIdx === +k - 1 ? -1 : +k - 1);
    else return;
    audio();
    e.preventDefault();
  });
})();

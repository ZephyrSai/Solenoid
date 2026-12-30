// Solenoid for the browser - sound output. A worker plays a few hundredths of a second ahead; the browser's audio
// thread only copies finished blocks. The output is closed, not just silent, whenever nothing can be heard.
import { SONGS, unzip } from './link.js';
export const FRAMES = 256;
const clock = () => (performance.timeOrigin + performance.now()) / 1000;
// ---- runs on the audio thread: copies, and eases in and out so that nothing ever clicks
const COPY = `registerProcessor('solenoid', class extends AudioWorkletProcessor { constructor() { super(); this.q = []; this.b = null; this.at = 0; this.g = this.l = this.r = 0; this.end = false; this.port.onmessage = e => { if (e.data) { this.p = e.data; this.p.onmessage = m => { this.began = true; this.q.push(m.data); }; } else this.end = true; }; }
process(i, o) { const L = o[0][0], R = o[0][1] || L; let dry = false; for (let k = 0; k < L.length; ++k) { if (!this.b) { this.b = this.q.shift() || null; this.at = 0; } const b = this.b; this.g = !b ? Math.max(0, this.g - 1 / 240) : this.end ? Math.max(0, this.g - 1 / 3600) : Math.min(1, this.g + 1 / 900); if (b) { this.l = b[this.at * 2]; this.r = b[this.at * 2 + 1]; if (++this.at === ${FRAMES}) { this.p.postMessage(b, [b.buffer]); this.b = null; } } else dry = true; const e = this.g * this.g * (3 - 2 * this.g); L[k] = this.l * e; R[k] = this.r * e; } if (dry && this.began && !this.end) this.p.postMessage(0); return !(this.end && this.g <= 0); } });`;

export class Sound {
    // files: where each song and its notes of what is heard in it lie. heard: told when those notes have come.
    constructor(workerUrl, module, files, heard) {
        this.ctx = null; this.node = null; this.playing = false; this.allowed = true; this.touched = false; this.gain = 0.7; this.fx = 0.8; this.lastFx = this.lastWant = -9; this.lastSync = 0; this.files = files; this.heard = heard; this.ears = new Set(); this.have = []; this.want = ''; this.job = null; this.closedAt = -1e9; this.spare = 6; this.room = (navigator.deviceMemory || 8) < 3 ? 1 : 2;
        try { this.w = new Worker(workerUrl); this.w.onmessage = e => { if (e.data.k === 'took' && this.took) this.took(); }; this.w.postMessage({ k: 'program', module }); } catch { this.w = null; }
    }
    // While something heavy is being loaded, a little more is played ahead.
    brace(by) { this.heavy = Math.max(0, (this.heavy || 0) + by); this.send({ k: 'ahead', n: this.heavy ? 20 : 0 }); }
    send(m, t) { if (this.w) this.w.postMessage(m, t || []); }
    // What the game says, in the order of src/audio.hpp
    say(what, a, b, c, d, e, f, g) {
        switch (what) {
            case 0: this.playing = true; this.lastSync = 0; this.send({ k: 'track', t: a, l: [b, c, d, e], beat: f, fade: g, at: clock() }); this.load(a); break; case 1: this.send({ k: 'leg', l: [a, b, c, d] }); break; case 2: this.stop(); break;
            case 3: { this.playing = true; const t = clock(), key = `${b.toFixed(2)}${c.toFixed(2)}${d.toFixed(2)}${e.toFixed(1)}${f.toFixed(2)}${g}`; if (g === this.dying && t - this.lastSync < (key === this.key ? 0.1 : 0.03)) break; this.dying = g; this.key = key; this.lastSync = t; this.send({ k: 'sync', beat: a, v: [b, c, d, e, f, g], at: t }); break; }
            case 4: if (this.fx <= 0.001) break; this.lastFx = clock(); this.tick(); this.send({ k: 'say', n: [a, b, c, d, e] }); break; case 5: this.send({ k: 'world', w: a }); break;
            case 6: { const woke = this.gain <= 0.001 && a > 0.001; this.gain = a; this.fx = b; this.send({ k: 'gains', v: [a, b, c, d] }); if (woke && this.want !== '') this.load(this.want); break; }
        }
    }
    async unpack(url, stop) { const a = await fetch(url, { signal: stop }); if (!a.ok) throw 0; const file = await a.arrayBuffer(), Off = globalThis.OfflineAudioContext || globalThis.webkitOfflineAudioContext, c = this.off ||= new Off(2, 1, 44100); return new Promise((ok, no) => { const p = c.decodeAudioData(file, ok, no); if (p && p.catch) p.catch(no); }); }
    // The recorded instruments come first: they are small, and they are what the player hears of their own hands.
    async instruments() { if (this.asked || !this.w) return; this.asked = true; try { const b = await this.unpack(this.files.notes), d = b.getChannelData(0).slice(); this.send({ k: 'notes', d }, [d.buffer]); } catch { this.asked = false; } }
    // What is heard in a song was worked out when the page was built; the picture needs it even when the sound is off.
    async listen(t) { if (this.ears.has(t)) return; this.ears.add(t); try { const a = await fetch(this.files.ears[SONGS[t]]); if (!a.ok) throw 0; const raw = await unzip(a); this.heard(t, raw); this.send({ k: 'ears', t, raw }); } catch { setTimeout(() => this.ears.delete(t), 4000); } }
    // Fetches a song when it is needed, and keeps the song of the menus and wizards beside the one of the table, so that a wizard can begin at once.
    async load(t) { this.want = t; this.listen(t); await this.bring(t); if (this.want === t && t !== 3 && this.room > 1) { this.listen(3); await this.bring(3); } }
    // The song of the table that is up in the menu is fetched ahead, once nothing else is on its way.
    async ahead(t) { if (this.room < 2 || !this.touched || this.job || this.have.includes(t) || !this.have.includes(3) || this.early === t) return; this.early = t; this.listen(t); await this.bring(t); this.early = -1; }
    bring(t) { if (!this.w || this.gain <= 0.001 && this.fx <= 0.001 || this.have.includes(t)) return Promise.resolve(); if (this.job) { if (this.job.t === t) return this.job.p; this.job.stop.abort(); } const job = this.job = { t, stop: new AbortController() }; return job.p = this.get(job); }
    async get(job) {
        const t = job.t, late = () => this.job !== job;
        try {
            await this.instruments(); if (late()) return; const b = await this.unpack(this.files.music[SONGS[t]], job.stop.signal), n = b.length, step = 132300; if (late()) return; for (const q of [...this.have]) if (this.have.length >= this.room && q !== this.want && (q !== 3 || this.room < 2)) this.drop(q);
            for (let i = 0; i < n; i += step) { const m = Math.min(step, n - i), l = new Float32Array(m), r = new Float32Array(m); b.copyFromChannel(l, 0, i); b.copyFromChannel(r, b.numberOfChannels > 1 ? 1 : 0, i); this.send({ k: 'pcm', t, i, n, l, r, last: i + m >= n }, [l.buffer, r.buffer]); await new Promise(r => { this.took = r; }); if (late()) return; } this.have.push(t); while (this.have.length > this.room) this.drop(this.have.find(q => q !== t && q !== this.want) ?? this.have[0]);
        } catch { /* no connection, or a newer song is wanted: the game plays on */ } finally { if (!late()) this.job = null; }
    }
    drop(t) { this.have = this.have.filter(q => q !== t); this.send({ k: 'drop', t }); }
    stop() { if (!this.playing) return; this.playing = false; this.key = ''; this.send({ k: 'stop' }); this.tick(); }
    allow(on) { this.allowed = on; if (!on) this.close(); }
    // Browsers only allow sound after a tap or a key press; phones ask for a fresh one each time the output reopens.
    gesture() { this.touched = true; this.tick(); if (this.ctx && this.ctx.state === 'suspended') this.ctx.resume().catch(() => { }); }
    tick() {
        if (!this.w || !this.touched) return; const t = clock(); let want = this.allowed && (this.playing && this.gain > 0.001 || t - this.lastFx < 4); if (want) this.lastWant = t; else if (this.allowed && t - this.lastWant < 0.6) want = !!this.ctx;
        if (want && !this.ctx) this.open(); else if (!want && this.ctx) this.close();
        // The game may rest with no more frames to call this, so it checks again by itself until the output is closed.
        clearTimeout(this.later); if (this.ctx && !(this.playing && this.gain > 0.001)) this.later = setTimeout(() => this.tick(), 400);
    }
    async open() {
        const C = globalThis.AudioContext || globalThis.webkitAudioContext; if (!C) return; let c; try { c = new C({ sampleRate: 48000, latencyHint: 'interactive' }); } catch { return; } this.ctx = c;
        const ch = new MessageChannel(), go = () => { this.send({ k: 'open', port: ch.port1, n: this.spare, out: Math.round(((c.baseLatency || 0) + (c.outputLatency || 0)) * 48000) }, [ch.port1]); }; if (c.state === 'suspended') c.resume().catch(() => { });
        if (c.audioWorklet) { try { const u = URL.createObjectURL(new Blob([COPY], { type: 'text/javascript' })); await c.audioWorklet.addModule(u); URL.revokeObjectURL(u); if (this.ctx !== c) return; const n = this.node = new AudioWorkletNode(c, 'solenoid', { numberOfInputs: 0, outputChannelCount: [2] }); n.port.postMessage(ch.port2, [ch.port2]); n.connect(c.destination); go(); return; } catch { if (this.ctx !== c) return; } }
        const n = this.node = c.createScriptProcessor(1024, 0, 2), q = []; let at = 0, g = 0, l = 0, r = 0; ch.port2.onmessage = m => q.push(m.data);       // older browsers and plain http pages
        n.onaudioprocess = e => { const L = e.outputBuffer.getChannelData(0), R = e.outputBuffer.getChannelData(1); for (let k = 0; k < L.length; ++k) { const b = q[0]; g = b && !n.end ? Math.min(1, g + 1 / 900) : Math.max(0, g - 1 / 1200); if (b) { l = b[at * 2]; r = b[at * 2 + 1]; if (++at === FRAMES) { at = 0; q.shift(); ch.port2.postMessage(b, [b.buffer]); } } else if (k % 256 === 0) ch.port2.postMessage(0); L[k] = l * g; R[k] = r * g; } }; n.connect(c.destination); go();
    }
    // Fades to nothing first, on the audio thread, then lets the device go. Cutting it off at full volume is what makes speakers crackle.
    // Closing the tab cuts the sound wherever it is, which can crackle. Holding the page for a few hundredths of a second lets it fade out first.
    leave() { this.close(); while (performance.now() - this.closedAt < 90); }
    close() { const c = this.ctx, n = this.node; if (!c) return; this.ctx = this.node = null; if (n) { n.end = true; if (n.port) { n.port.postMessage(null); this.closedAt = performance.now(); } } setTimeout(() => this.ctx || this.send({ k: 'close' }), 100); setTimeout(() => { if (n) { n.disconnect(); n.onaudioprocess = null; } c.close().catch(() => { }); }, n ? 160 : 0); }
}

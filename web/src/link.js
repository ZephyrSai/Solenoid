// Solenoid for the browser - the small bridge between the page and the game's own program (WebAssembly). Used by the page and by the sound worker.
export const TABLES = ['leviathan', 'totality', 'watch'], SONGS = ['nightfall', 'dreams', 'resonance', 'convergence'];
export class Link {
    constructor(more = {}) {
        const js = { mod: (a, b) => a % b, num: (v, kind, places, to) => { const s = kind ? String(+v.toPrecision(places || 1)) : v.toFixed(places), u = this.bytes(to, s.length + 1); for (let i = 0; i < s.length; ++i) u[i] = s.charCodeAt(i); u[s.length] = 0; return s.length; }, stop: p => { throw new Error(this.text(p)); }, log_: p => console.log(this.text(p)) };
        for (const k of ['sin', 'cos', 'tan', 'asin', 'acos', 'atan', 'atan2', 'exp', 'log', 'log2', 'log10', 'pow']) js[k] = Math[k]; for (const k of ['keep', 'table', 'snd', 'glyph', 'shake']) js[k] = more[k] || (() => 0); this.js = js;
    }
    async open(module) { this.X = (await WebAssembly.instantiate(module, { js: this.js })).exports; return this.X; }
    // The memory can grow, so every look at it is taken afresh.
    bytes(p, n) { return new Uint8Array(this.X.memory.buffer, p, n); } floats(p, n) { return new Float32Array(this.X.memory.buffer, p, n); } words(p, n) { return new Uint32Array(this.X.memory.buffer, p, n); }
    text(p) { if (!p) return null; const u = new Uint8Array(this.X.memory.buffer, p), n = u.indexOf(0); return new TextDecoder().decode(u.slice(0, n)); }
    put(b) { const p = this.X.take(b.length); this.bytes(p, b.length).set(b); return p; }
    name(s) { this.names ||= {}; return this.names[s] ||= this.put(new TextEncoder().encode(s + '\0')); }
    with(b, f) { const p = this.put(b); try { return f(p); } finally { this.X.give(p); } }
}
export async function unzip(a) { return new Uint8Array(await new Response(a.body.pipeThrough(new DecompressionStream('gzip'))).arrayBuffer()); }

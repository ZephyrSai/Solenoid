// Solenoid for the browser - plays the music a few hundredths of a second ahead, in a worker of its own, with a second copy of the game's program.
import { Link } from './link.js';
import { FRAMES } from './sound.js';
const clock = () => (performance.timeOrigin + performance.now()) / 1000, link = new Link(); let X = null, early = [];
let port = null, n = 0, out = 0, goal = 0, at = 0, playing = false, dying = false, added = 0, jumped = -9, got = null, extra = 0, spare = 6, skip = 0;
const fill = b => {
    // Keep the music on the game's beat: nudge the tempo, and jump only when far off.
    if (playing && !dying) { const t = clock(), bps = X.s_bpm() / 60, heard = goal + (t - at) * bps + ((n - 1) * FRAMES + out) / 48000 * bps; let off = heard - X.s_beat(); const waits = X.s_waiting(); if (waits || Math.abs(off) > 0.5 && t - jumped > 1) { if (!waits) jumped = t; X.s_seek(heard); off = 0; } X.s_speed(1 + Math.max(-0.02, Math.min(0.02, off * 0.3))); }
    b.set(link.floats(X.s_render(FRAMES), FRAMES * 2)); port.postMessage(b, [b.buffer]);
}, more = () => { ++n; fill(new Float32Array(FRAMES * 2)); };
const take = m => {
    switch (m.k) {
        case 'open': if (port) { port.onmessage = null; port.close(); } port = m.port; n = 0; out = m.out; port.onmessage = q => { if (!port) return; if (q.data === 0) { if (n < 24 && clock() - added > 0.05) { added = clock(); ++spare; if (n < Math.max(spare, extra)) more(); } } else if (n > Math.max(spare, extra) && ++skip % 3 === 0) --n; else fill(q.data); }; spare = m.n; while (n < Math.max(spare, extra)) more(); break;        // when less is wanted ahead, one block in three is left out until it is so
        case 'ahead': extra = m.n; if (port) while (n < extra) more(); break;
        case 'close': if (port) { port.onmessage = null; port.close(); port = null; } break;
        case 'track': X.s_music(m.t, ...m.l, m.beat, m.fade); goal = m.beat; at = m.at; playing = true; dying = false; break; case 'leg': X.s_leg(...m.l); break; case 'world': X.s_world(m.w); break;
        case 'notes': { const p = X.s_room(m.d.length), o = new Int16Array(X.memory.buffer, p, m.d.length * 2); for (let i = 0; i < m.d.length; ++i) o[i * 2] = o[i * 2 + 1] = Math.max(-32768, Math.min(32767, m.d[i] * 32768)); X.s_notes(); break; } case 'ears': link.with(m.raw, p => X.s_ears(m.t, p)); break;
        // A song arrives in slices, each sent when the last one is done, so that unpacking one never holds up the music that is playing.
        case 'pcm': {
            if (m.i === 0) got = { t: m.t, p: X.s_room(m.n), n: 0 }; if (!got || got.t !== m.t) { self.postMessage({ k: 'took' }); break; } const { l, r } = m, o = new Int16Array(X.memory.buffer, got.p + got.n * 4, l.length * 2); for (let i = 0; i < l.length; ++i) { const a = l[i], b = r[i]; o[i * 2] = a > 1 ? 32767 : a < -1 ? -32767 : a * 32767; o[i * 2 + 1] = b > 1 ? 32767 : b < -1 ? -32767 : b * 32767; } got.n += l.length;
            if (m.last) { X.s_give(got.t); got = null; } self.postMessage({ k: 'took' }); break;
        }
        case 'drop': X.s_drop(m.t); break;
        case 'sync': playing = true; goal = m.beat; at = m.at; X.s_sync(...m.v); dying = !!m.v[5]; break;
        case 'stop': playing = false; X.s_stop(); break; case 'say': X.s_say(...m.n); break; case 'gains': X.s_gains(...m.v); break;
    }
};
self.onmessage = async e => { const m = e.data; if (m.k === 'program') { const x = await link.open(m.module); x.s_boot(); X = x; for (const q of early) take(q); early = null; } else if (!X) early.push(m); else take(m); };

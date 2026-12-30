// Solenoid for the browser - fingers. The left half of the screen is the left flipper and the right half is the right one; a finger that rests holds its flipper up.
// A quick swipe while a finger is down nudges the table that way. The round button launches: hold it and let go, or drag it down like a real plunger.
import { KEY } from './keys.js';
export class Touch {
    constructor(X, el, ball) {
        this.X = X; this.f = new Map(); this.held = [0, 0]; const on = (t, to, f) => to.addEventListener(t, e => { if (e.pointerType === 'mouse') return; e.preventDefault(); f.call(this, e); }, { passive: false }), now = () => performance.now() / 1000;
        on('pointerdown', el, e => { try { el.setPointerCapture(e.pointerId); } catch { /* a finger made up by a test */ } const side = e.clientX < innerWidth / 2 ? 0 : 1; this.f.set(e.pointerId, { side, past: [[e.timeStamp, e.clientX, e.clientY]], done: false }); if (++this.held[side] === 1) X.key(side, 1, now()); });
        on('pointermove', el, e => {
            const q = this.f.get(e.pointerId); if (!q) return; const all = e.getCoalescedEvents ? e.getCoalescedEvents() : []; for (const m of all.length ? all : [e]) q.past.push([m.timeStamp, m.clientX, m.clientY]); while (q.past.length > 2 && e.timeStamp - q.past[0][0] > 90) q.past.shift(); if (q.done) return;
            const a = q.past[0], ms = Math.max(8, e.timeStamp - a[0]), x = e.clientX - a[1], y = e.clientY - a[2], far = Math.hypot(x, y); if (far < 30 || far / ms < 0.6) return; const k = Math.abs(x) > Math.abs(y) ? x < 0 ? KEY.NudgeL : KEY.NudgeR : y < 0 ? KEY.NudgeU : -1; if (k < 0) return; q.done = true; X.key(k, 1, now()); X.key(k, 0, now());
        });
        const up = e => { const q = this.f.get(e.pointerId); if (!q) return; this.f.delete(e.pointerId); if (--this.held[q.side] === 0) X.key(q.side, 0, now()); }; on('pointerup', el, up); on('pointercancel', el, up); for (const t of ['touchstart', 'touchmove', 'touchend', 'contextmenu', 'gesturestart']) for (const q of [el, ball]) q.addEventListener(t, e => e.preventDefault(), { passive: false });
        // The launch button takes the mouse as well
        const take = (t, f) => ball.addEventListener(t, e => { e.preventDefault(); e.stopPropagation(); f(e); }); take('pointerdown', e => { try { ball.setPointerCapture(e.pointerId); } catch { /* made up */ } this.l = { id: e.pointerId, y: e.clientY, drag: false, room: Math.max(55, Math.min(130, innerHeight - e.clientY - 22)) }; X.key(KEY.Launch, 1, now()); });        // a full pull fits between the finger and the edge of the screen
        take('pointermove', e => { const l = this.l; if (!l || l.id !== e.pointerId) return; const y = e.clientY - l.y; if (!l.drag && y < 14) return; l.drag = true; X.drag(Math.max(0.13, Math.min(1, (y - 6) / l.room))); });
        const let_ = e => { const l = this.l; if (!l || l.id !== e.pointerId) return; this.l = null; if (l.drag) X.drag(0); else X.key(KEY.Launch, 0, now()); }; take('pointerup', let_); take('pointercancel', let_);
    }
    clear() { this.f.clear(); this.held = [0, 0]; this.l = null; }
}

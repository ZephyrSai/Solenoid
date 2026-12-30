// Opens the newest page when there is a connection and the last good copy when there is none. Songs are kept once they have been heard.
const NAME = 'solenoid.1-VERSION', MUSIC = 'solenoid-songs-1', FILES = [/*FILES*/];
// "reload" goes past the browser's own cache, which could otherwise hand back the previous page and keep it here for good.
self.addEventListener('install', e => e.waitUntil(caches.open(NAME).then(async c => { const old = async f => /-[0-9a-f]{8}\./.test(f) && await caches.match(f); await Promise.all(FILES.map(async f => { const a = await old(f); await (a ? c.put(f, a) : c.add(new Request(f, { cache: 'reload' }))); })); }).then(() => self.skipWaiting())));
self.addEventListener('activate', e => e.waitUntil((async () => { await Promise.all((await caches.keys()).filter(n => n.startsWith('solenoid.') && n !== NAME).map(n => caches.delete(n))); await self.clients.claim(); })()));
const saved = r => caches.match(r, { ignoreSearch: true });
async function page(r) { const net = fetch(new Request(r, { cache: 'no-cache' })).then(async a => { if (a.ok) await (await caches.open(NAME)).put('./', a.clone()); return a; }), late = new Promise((_, no) => setTimeout(no, 3000)); try { return await Promise.race([net, late]); } catch { return await saved('./') || net; } }
async function song(r) { const a = await fetch(r); if (a.ok && a.status === 200) { const b = a.clone(); caches.open(MUSIC).then(c => c.put(r.url, b)).catch(() => { }); } return a; }
self.addEventListener('fetch', e => { const r = e.request, u = new URL(r.url); if (r.method !== 'GET' || u.origin !== location.origin) return; e.respondWith(r.mode === 'navigate' && !/\.\w+$/.test(u.pathname) ? page(r) : saved(r).then(a => a || (u.pathname.includes('/music/') ? song(r) : fetch(r)))); });

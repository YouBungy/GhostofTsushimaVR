// The Recordings tab (vrcapture_layer) and the start-up update notice, with the same TEST-ONLY stand-in bridge as ui_check.cjs (never shipped).
// Fixtures: readIni-style JSON from tests/ini_dump.cpp, made from COPIES of real settings files. Usage: node tests/ui_recordings.cjs <dist ui dir> <out dir> <fixture dir>
const {chromium} = require('playwright');
const fs = require('fs'), path = require('path');
const [ui, out, fx] = process.argv.slice(2).map(p => path.resolve(p));
const read = n => JSON.parse(fs.readFileSync(path.join(fx, n + '.json'), 'utf8'));
const files = {gotvr: read('gotvr'), cheeky: read('cheeky'), ofxr: read('ofxr'), 'ofxr-profile': read('ofxr-profile'), 'ofxr-host': read('ofxr-host')};
if (fs.existsSync(path.join(fx, 'game.json'))) files.game = read('game');   // the game's graphics settings (readIni id "game"), test values
const dir = process.env.GOTVR_TEST_GAME_DIR || 'C:\\Games\\Ghost of Tsushima DIRECTOR\'S CUT'; // fixture path only
const f = () => ({present: true, size: 3310592, modified: '2026-11-08 12:52', sha256: 'ab12cd34ef56ab12cd34ef56'});
const payload = {complete: true, ownerDefaults: true, files: [{path: 'xinput1_4.dll', size: 3310592}, {path: 'GoTVR\\GoTVRHost.exe', size: 2173952}]};
const installation = {dir, source: 'steam', gameFound: true, modInstalled: true, dll: f(), host: f(), loader: f(), ini: f(), hostFrameLayout: false};
const base = {
  inspect: {gameRunning: false, installation, candidates: [], payload},
  companions: {ofxr: {installed: true, version: 'v773', filesPresent: 7, filesExpected: 7, settings: true}, cheeky: {installed: true, version: '0.6.3-gotvr-afw1-standalone', versionSource: 'from the last game session', gotvrAfwBuild: true, loader: 'dxgi.dll', settings: true}},
  scanRuntime: {runtime: {active: {present: true, name: 'VirtualDesktopXR', manifest: 'C:\\VD\\virtualdesktop-openxr.json'}, installed: [], choices: {auto: {present: true, name: 'VirtualDesktopXR'}, steamvr: {present: true, name: 'SteamVR'}, virtualdesktop: {present: true, name: 'VirtualDesktopXR'}, oculus: {present: false}, custom: {present: false}}, implicitLayers: []},
    lastSession: {found: true, modified: '2026-11-08 12:58', host: 'GoTVRHost test', runtime: 'VirtualDesktopXR 1.1.0', system: 'Meta Quest 3', leftProfile: '/interaction_profiles/oculus/touch_controller'}},
  detectHeadset: {devices: [], services: ['virtualdesktop'], steamvrLog: {found: false}, lastSession: {found: true, system: 'Meta Quest 3', leftProfile: '/interaction_profiles/oculus/touch_controller'}},
  listIni: [{id: 'gotvr', label: 'GoTVR settings', exists: true}, {id: 'cheeky', label: 'Cheeky Foveated DLSS', exists: true}, {id: 'ofxr', label: 'OFXR Bridge', exists: true}, {id: 'ofxr-profile', label: 'OFXR Bridge profile', exists: true}, {id: 'ofxr-host', label: 'OFXR per-app profile (GoTVRHost)', exists: true}],
};
async function page(b, fixtures, w = 1366) {
  const pg = await b.newPage({viewport: {width: w, height: 900}});
  pg.errors = []; pg.on('pageerror', e => pg.errors.push(e.message));
  await pg.addInitScript(()=>{addEventListener('DOMContentLoaded',()=>{const g=document.getElementById('guide');if(g)g.showModal=()=>{};});});   // the first-start walkthrough has its own test (guide_walkthrough.cjs); here it must not cover the page
  await pg.addInitScript(([fx, files]) => {
    const L = []; window.__calls = []; window.__fx = fx;
    const send = d => setTimeout(() => L.forEach(fn => fn({data: d})), 15);
    window.chrome = {webview: {addEventListener: (t, fn) => L.push(fn), postMessage: m => {
      window.__calls.push(m);
      if (m.action === 'readIni') return send({id: m.id, ok: true, result: files[m.args.id] || {exists: false}});
      if (m.action === 'saveIni') { const c = JSON.parse(JSON.stringify(files[m.args.id])); for (const ch of m.args.changes) { const e = c.entries.find(x => x.key.toLowerCase() === ch.key.toLowerCase() && x.section.toLowerCase() === ch.section.toLowerCase()); if (e) e.value = ch.value; else c.entries.push({section: ch.section, key: ch.key, value: ch.value, comment: '', topic: '', count: 1}); } files[m.args.id] = c; return send({id: m.id, ok: true, result: {file: c, changed: [], appended: []}}); }
      if (m.action in window.__fx) return send({id: m.id, ok: true, result: window.__fx[m.action]});
      send({id: m.id, ok: false, error: {code: 'test', message: 'not in test: ' + m.action}});
    }}};
  }, [fixtures, JSON.parse(JSON.stringify(files))]);
  await pg.goto('file://' + ui + '/launcher/index.html'); await pg.waitForTimeout(500);
  return pg;
}
const writes = pg => pg.evaluate(() => window.__calls.filter(c => c.action === 'saveIni').map(c => c.args));
(async () => {
  const b = await chromium.launch(); const log = (...a) => console.log(...a);
  const upd = {current: {tag: 'r41', commit: 'aaaaaaa', sha256: 'a'.repeat(64), singleFile: true}, latest: {tag: 'r42', commit: 'bbbbbbb', published: '2026-11-22T20:00:00Z', title: 'Test release', size: 48234496, sha256: 'b'.repeat(64)}, updateAvailable: true, canUpdate: true, page: 'https://github.com/YouBungy/GhostofTsushimaVR/releases'};
  const pg = await page(b, {...base, checkUpdate: upd});
  await pg.waitForTimeout(600);
  log('calls at start:', (await pg.evaluate(() => window.__calls.map(c => c.action))).join(' '));
  log('notice:', (await pg.$$eval('.notice-bar', n => n.map(x => x.innerText.replace(/\s+/g, ' ')))).join(' || ').slice(0, 400));
  await pg.screenshot({path: `${out}/start-update-notice.png`});
  await pg.evaluate(() => location.hash = 'settings'); await pg.waitForTimeout(200);
  log('tabs:', (await pg.$$eval('[data-category]', x => x.map(y => y.textContent))).join(' | '));
  await pg.click('[data-category="Recordings"]'); await pg.waitForTimeout(150);
  log('rows:', await pg.$$eval('.setting-row', r => r.map(x => x.innerText.replace(/\s+/g, ' '))));
  log('checked before:', await pg.isChecked('#f-vrcapture_layer'));
  await pg.screenshot({path: `${out}/recordings.png`});
  log('writes before any change:', JSON.stringify(await writes(pg)));
  await pg.evaluate(() => document.querySelector('#f-vrcapture_layer').click()); await pg.waitForTimeout(150);
  log('checked after:', await pg.isChecked('#f-vrcapture_layer'));
  await pg.evaluate(() => document.querySelector('[data-action=review]').click()); await pg.waitForTimeout(150);
  log('review:', (await pg.evaluate(() => document.querySelector('#dialog').innerText.replace(/\s+/g, ' '))).slice(0, 300));
  await pg.screenshot({path: `${out}/recordings-review.png`});
  await pg.evaluate(() => document.querySelector('#dialog').close());
  await pg.evaluate(() => document.querySelector('[data-action=save]').click()); await pg.waitForTimeout(500);
  for (const w of await writes(pg)) log('saveIni', w.id, JSON.stringify(w.changes.map(c => `[${c.section}] ${c.key}=${c.value}`)));
  await pg.setViewportSize({width: 420, height: 900}); await pg.waitForTimeout(150); await pg.screenshot({path: `${out}/recordings-narrow.png`});
  if (pg.errors.length) log('ERRORS', pg.errors);
  // A launcher newer than the newest published release (owner, 22 Nov 2026): nothing is offered, and the Updates page says why.
  const pg2 = await page(b, {...base, checkUpdate: {...upd, current: {...upd.current, tag: '', commit: ''}, latest: {...upd.latest, tag: 'build-5', published: '2026-11-19T00:13:26Z'}, updateAvailable: false, canUpdate: false, releaseOlder: true}});
  await pg2.waitForTimeout(600);
  log('older release - notices:', (await pg2.$$eval('.notice-bar', n => n.map(x => x.innerText.replace(/\s+/g, ' ').slice(0, 60)))).join(' || ') || 'none');
  await pg2.evaluate(() => location.hash = 'updates'); await pg2.waitForTimeout(250);
  log('older release - updates page:', (await pg2.$$eval('.update-card', c => c.filter(x => /GoTVR itself/.test(x.innerText)).map(x => x.innerText.replace(/\s+/g, ' ')))).join(' ').slice(0, 420));
  log('older release - Update now button:', await pg2.$$eval('[data-action=upd-apply]', x => x.length));
  await pg2.screenshot({path: `${out}/updates-older-release.png`});
  if (pg2.errors.length) log('ERRORS', pg2.errors);
  await b.close();
})();

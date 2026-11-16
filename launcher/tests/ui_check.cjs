// UI behaviour check with a TEST-ONLY stand-in for the native bridge (never shipped). Fixture data: readIni-style JSON
// produced by tests/ini_dump.cpp from COPIES of real settings files. Usage: node tests/ui_check.cjs <dist ui dir> <out dir> <fixture dir>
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
  // 1. setup pages
  for (const [n, fx] of Object.entries({none: {...base, inspect: {gameRunning: false, installation: null, candidates: [], payload}}, found: {...base, inspect: {gameRunning: false, installation: {...installation, modInstalled: false, ini: {present: false}}, candidates: [{dir, source: 'steam', modInstalled: false}], payload}}})) {
    const pg = await page(b, fx); await pg.screenshot({path: `${out}/setup-${n}.png`}); log(n, 'page:', await pg.textContent('#breadcrumb')); if (pg.errors.length) log('ERRORS', pg.errors); await pg.close(); }
  // 2. installed: values, zero writes, headset steps, controls, settings tabs
  const pg = await page(b, base);
  log('play shows', JSON.stringify(await pg.evaluate(() => ({mode: document.querySelector('#f-mode').value, size: document.querySelector('#f-render_size').value, headset: document.querySelector('#f-headset').value, sizes: [...document.querySelectorAll('#f-render_size option')].map(o => o.textContent).slice(0, 14)}))));
  await pg.screenshot({path: `${out}/play.png`});
  for (const h of ['settings', 'controls', 'updates', 'play']) { await pg.evaluate(h => location.hash = h, h); await pg.waitForTimeout(120); }
  log('writes after navigation:', JSON.stringify(await writes(pg)));
  await pg.evaluate(() => location.hash = 'controls'); await pg.waitForTimeout(150);
  await pg.screenshot({path: `${out}/controls-quest3.png`, fullPage: true});
  for (const h of ['psvr2', 'index', 'frame', 'dreamair']) { await pg.selectOption('#f-headset', h); await pg.waitForTimeout(120); if (h === 'psvr2' || h === 'frame') await pg.screenshot({path: `${out}/controls-${h}.png`}); }
  log('psvr2 Y label check:', await pg.evaluate(() => { const s = window.GOTVR_SCHEMES.sense.labels; return s.LY; }));
  log('frame guide text sample:', (await pg.textContent('.guide-row:nth-of-type(2)')).slice(0, 80));
  await pg.evaluate(() => location.hash = 'play'); await pg.waitForTimeout(120);
  log('dreamair sizes:', JSON.stringify(await pg.evaluate(() => [...document.querySelectorAll('#f-render_size option')].map(o => o.textContent))));
  await pg.selectOption('#f-headset', 'auto'); await pg.waitForTimeout(100);
  // plug in a PS VR2: detection switches the guide
  await pg.evaluate(() => { window.__fx.detectHeadset = {devices: [{name: 'PlayStation VR2', hardwareId: 'USB\\VID_054C&PID_0CDE', vendor: 'sony'}], services: ['steamvr'], steamvrLog: {found: true, model: 'playstation vr2'}, lastSession: {found: false}}; });
  await pg.waitForTimeout(5600);
  log('after plugging PS VR2:', await pg.evaluate(() => document.querySelector('#f-headset option:checked').textContent), '| toast:', await pg.textContent('#toast'));
  log('writes so far:', JSON.stringify(await writes(pg)));
  // regression (owner 2026-11-09: a Quest 3 over Virtual Desktop was detected as a PS VR2): no USB headset, a stray peripheral whose name
  // holds "vr2", the VD streamer running and GoTVRHost's last session naming the Quest 3 -> Quest 3, never psvr2
  await pg.evaluate(() => { window.__fx.detectHeadset = {devices: [{name: 'USB Audio Device AVR2', hardwareId: 'USB\\VID_1234&PID_0001', vendor: ''}], services: ['virtualdesktop'], steamvrLog: {found: true, model: 'playstation vr2', ageSec: 900000}, lastSession: {found: true, system: 'Meta Quest 3', leftProfile: '/interaction_profiles/oculus/touch_controller'}}; });
  await pg.waitForTimeout(5600);
  log('Quest 3 over VD with a stray vr2 device:', await pg.evaluate(() => document.querySelector('#f-headset option:checked').textContent));
  // settings tabs
  await pg.evaluate(() => location.hash = 'settings'); await pg.waitForTimeout(150);
  log('tabs:', (await pg.$$eval('[data-category]', b => b.map(x => x.textContent))).join(' | '));
  await pg.screenshot({path: `${out}/settings-picture.png`, fullPage: true});
  await pg.click('[data-category="VRIK / World"]'); await pg.waitForTimeout(120); await pg.screenshot({path: `${out}/settings-vrik.png`, fullPage: true});
  await pg.click('[data-category="Combat"]'); await pg.waitForTimeout(120); await pg.screenshot({path: `${out}/settings-combat.png`});
  log('stance toggle checked:', await pg.evaluate(() => document.querySelector('#f-stance_special').checked));
  // Graphics: the game's own settings; locked ones disabled; nothing written by viewing
  await pg.click('[data-category="Graphics"]'); await pg.waitForTimeout(120); await pg.screenshot({path: `${out}/settings-graphics.png`, fullPage: true});
  log('graphics rows:', await pg.$$eval('.setting-row', r => r.length), '| locked:', await pg.$$eval('.setting-row', r => r.filter(x => x.querySelector('select:disabled,input:disabled')).map(x => x.querySelector('label').textContent).join(', ')));
  log('graphics shown:', await pg.evaluate(() => ['g_TextureQuality', 'g_TextureFiltering', 'g_MotionBlurScale', 'g_LensFlares', 'g_AA'].map(id => { const e = document.querySelector('#f-' + id); return id + '=' + (e.type === 'checkbox' ? e.checked : e.tagName === 'SELECT' ? e.selectedOptions[0]?.textContent : e.value); }).join(' · ')));
  log('lens flares note:', await pg.evaluate(() => document.querySelector('#f-g_LensFlares').closest('.setting-row').querySelector('.lock-note')?.textContent));
  log('writes after viewing graphics:', JSON.stringify(await writes(pg)));
  await pg.selectOption('#f-g_TextureQuality', '2'); await pg.waitForTimeout(60);
  await pg.click('[data-category="Comfort"]'); await pg.waitForTimeout(80);
  log('comfort rows:', (await pg.$$eval('.setting-row label', l => l.map(x => x.textContent))).join(' | '));
  // edit: OFXR 3x, Cheeky width, world scale, stance on -> one save per file
  await pg.click('[data-category="Picture"]'); await pg.waitForTimeout(80);
  const fgState = () => pg.evaluate(() => ['vr_frame_generation', 'ofxr_multiplier'].map(id => { const e = document.querySelector('#f-' + id); return `${id}: ${e.disabled ? 'locked' : 'open'} shows ${e.value}`; }).join(' · '));
  log('Picture in AFW:', await fgState(), '| cheeky FG row present:', !!(await pg.$('#f-cheeky_fg')));
  log('lock note:', await pg.evaluate(() => document.querySelector('#f-vr_frame_generation').closest('.setting-row')?.querySelector('.lock-note')?.textContent || '(none)'));
  // launching in AFW asks about SSW / ASW / Motion Smoothing first, and launches nothing until confirmed
  await pg.evaluate(() => location.hash = 'play'); await pg.waitForTimeout(120);
  await pg.evaluate(() => document.querySelector('[data-action=launch]')?.click()); await pg.waitForTimeout(120);
  log('AFW launch popup:', await pg.evaluate(() => document.querySelector('#dialog').open ? document.querySelector('#dialog-title').textContent + ' / ' + document.querySelector('#dialog-confirm').textContent : 'none'),
      '| launch calls:', await pg.evaluate(() => window.__calls.filter(c => c.action === 'launch').length));
  await pg.screenshot({path: `${out}/afw-ssw.png`});
  await pg.evaluate(() => document.querySelector('#dialog').close());
  // switch to native: frame generation opens up; back to AFW shows the warning again
  await pg.selectOption('#f-mode', 'native'); await pg.waitForTimeout(120);
  log('Play in native:', await fgState());
  await pg.selectOption('#f-mode', 'afw'); await pg.waitForTimeout(120);
  log('mode -> AFW popup:', await pg.evaluate(() => document.querySelector('#dialog').open ? document.querySelector('#dialog-title').textContent : 'none'), '|', await fgState());
  await pg.evaluate(() => document.querySelector('#dialog').close());
  await pg.selectOption('#f-mode', 'native'); await pg.waitForTimeout(120);
  await pg.evaluate(() => location.hash = 'settings'); await pg.waitForTimeout(150);
  await pg.click('[data-category="Picture"]'); await pg.waitForTimeout(80);
  await pg.selectOption('#f-ofxr_multiplier', '1'); await pg.selectOption('#f-cheeky_width', '0.45');
  await pg.click('[data-category="VRIK / World"]'); await pg.waitForTimeout(80);
  await pg.fill('#f-world_scale', '1.1'); await pg.press('#f-world_scale', 'Tab');
  await pg.click('[data-category="Combat"]'); await pg.waitForTimeout(80);
  await pg.check('#f-stance_special');
  await pg.evaluate(() => document.querySelector('[data-action=review]').click()); await pg.waitForTimeout(100);
  await pg.screenshot({path: `${out}/review.png`});
  await pg.evaluate(() => document.querySelector('#dialog').close());
  await pg.evaluate(() => document.querySelector('[data-action=save]').click()); await pg.waitForTimeout(400);
  for (const w of await writes(pg)) log('saveIni', w.id, JSON.stringify(w.changes.map(c => `[${c.section}] ${c.key}=${c.value}`)));
  if (pg.errors.length) log('ERRORS', pg.errors);
  await b.close();
})();

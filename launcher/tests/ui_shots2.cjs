// UI check for runtime/headset, companions and the INI editor, with a TEST-ONLY stand-in for the native bridge.
const {chromium} = require('playwright');
const fs = require('fs'), path = require('path');
const [ui, out, gotvrJson, cheekyJson] = process.argv.slice(2).map(p => path.resolve(p));
const gotvr = JSON.parse(fs.readFileSync(gotvrJson, 'utf8')), cheeky = JSON.parse(fs.readFileSync(cheekyJson, 'utf8'));
const values = {}; for (const e of gotvr.entries) if (e.section === 'gotvr') values[e.key] = e.value;
const dir = process.env.GOTVR_TEST_GAME_DIR || path.join(out, 'fixture-game');
const f = () => ({present: true, size: 3310592, modified: '2026-11-08 12:52', sha256: 'ab12cd34ef56ab12cd34ef56'});
const fixtures = {
  inspect: {gameRunning: false, installation: {dir, source: 'steam', gameFound: true, modInstalled: true, dll: f(), host: f(), loader: f(), ini: f()}, candidates: [], payload: {complete: false, files: [], ownerDefaults: true}},
  readConfig: {exists: true, path: dir + '\\GoTVR\\gotvr.ini', revision: 'r1', values, duplicates: []},
  companions: {ofxr: {installed: true, version: 'v773', filesPresent: 7, filesExpected: 7, settings: true, files: []}, cheeky: {installed: true, version: '0.6.3-gotvr-afw1-standalone', versionSource: 'from the last game session', gotvrAfwBuild: true, loader: 'dxgi.dll', settings: true}},
  scanRuntime: {runtime: {active: {manifest: 'C:\\Program Files\\Virtual Desktop Streamer\\OpenXR\\virtualdesktop-openxr.json', present: true, name: 'VirtualDesktopXR'}, installed: [], selected: 'auto',
      choices: {auto: {present: true, name: 'VirtualDesktopXR', manifest: 'C:\\Program Files\\Virtual Desktop Streamer\\OpenXR\\virtualdesktop-openxr.json'}, steamvr: {present: true, name: 'SteamVR', manifest: 'C:\\Program Files (x86)\\Steam\\steamapps\\common\\SteamVR\\steamxr_win64.json'}, virtualdesktop: {present: true, name: 'VirtualDesktopXR', manifest: 'C:\\Program Files\\Virtual Desktop Streamer\\OpenXR\\virtualdesktop-openxr.json'}, oculus: {present: false, name: '', manifest: 'C:\\Program Files\\Oculus\\Support\\oculus-runtime\\oculus_openxr_64.json'}, custom: {present: false, manifest: ''}},
      implicitLayers: [{name: 'XR_APILAYER_OFXRBridge', manifest: path.join(out, 'fixture-runtime', 'XR_APILAYER_OFXRBridge.json'), present: true, disabled: false, scope: 'user'}]},
    lastSession: {found: true, modified: '2026-11-08 12:58', host: 'GoTVRHost 0.18.99-gpthandoff-dev', runtime: 'VirtualDesktopXR 1.1.0', system: 'Meta Quest 3', leftProfile: '/interaction_profiles/oculus/touch_controller'}},
  listIni: [{id: 'gotvr', label: 'GoTVR settings', exists: true}, {id: 'cheeky', label: 'Cheeky Foveated DLSS', exists: true}, {id: 'ofxr', label: 'OFXR Bridge', exists: false}],
  companionReleases: {id: 'cheeky', repo: 'ClarkCheekyKent/CheekyFoveatedDLSS', releases: [{tag: 'v0.7.0', title: 'Cheeky Foveated DLSS v0.7.0', published: '2026-11-07T20:00:00Z', prerelease: false, notes: 'TEST FIXTURE notes', asset: {name: 'CheekyFoveatedDLSS-0.7.0-Standalone-test.zip', size: 9000000, sha256: 'a'.repeat(64)}}]},
  probeHeadset: {runtime: 'VirtualDesktopXR', runtimeVersion: '1.1.0', headset: 'Meta Quest 3', maxWidth: 4096, maxHeight: 4096},
};
(async () => {
  const b = await chromium.launch();
  const pg = await b.newPage({viewport: {width: 1366, height: 900}});
  const errors = []; pg.on('pageerror', e => errors.push(e.message));
  await pg.addInitScript(()=>{addEventListener('DOMContentLoaded',()=>{const g=document.getElementById('guide');if(g)g.showModal=()=>{};});});   // the first-start walkthrough has its own test (guide_walkthrough.cjs); here it must not cover the page
  await pg.addInitScript(([fx, gotvr, cheeky]) => {
    const L = []; window.__calls = [];
    const send = d => setTimeout(() => L.forEach(fn => fn({data: d})), 20);
    window.chrome = {webview: {addEventListener: (t, fn) => L.push(fn), postMessage: m => {
      window.__calls.push(m);
      if (m.action === 'readIni') return send({id: m.id, ok: true, result: m.args.id === 'gotvr' ? gotvr : cheeky});
      if (m.action === 'saveIni') { const src = m.args.id === 'gotvr' ? gotvr : cheeky; const copy = JSON.parse(JSON.stringify(src)); for (const c of m.args.changes) copy.entries.find(e => e.key === c.key && e.section === c.section).value = c.value; copy.revision = 'r2'; return send({id: m.id, ok: true, result: {file: copy, changed: m.args.changes.map(c => c.key), appended: []}}); }
      if (m.action === 'installCompanion') { send({event: 'progress', package: m.args.id, phase: 'download', got: 4500000, total: 9000000}); return; }
      if (m.action in fx) return send({id: m.id, ok: true, result: fx[m.action]});
      send({id: m.id, ok: false, error: {code: 'test', message: 'not in test'}});
    }}};
  }, [fixtures, gotvr, cheeky]);
  await pg.goto('file://' + ui + '/launcher/index.html'); await pg.waitForTimeout(500);
  await pg.screenshot({path: `${out}/v2-play.png`});
  await pg.evaluate(() => document.querySelector('.addons').open = true); await pg.waitForTimeout(100);
  await pg.evaluate(() => document.querySelector('.addons').scrollIntoView()); await pg.screenshot({path: `${out}/v2-companions-play.png`});
  console.log('FG select enabled?', await pg.evaluate(() => !document.querySelector('#vr_frame_generation').disabled), 'mode', values.vr_same_frame, values.vr_afw);
  // settings > System
  await pg.evaluate(() => location.hash = 'settings'); await pg.waitForTimeout(150);
  await pg.click('[data-category="System"]'); await pg.waitForTimeout(150);
  await pg.click('[data-action=probe]'); await pg.waitForTimeout(200);
  await pg.screenshot({path: `${out}/v2-system.png`, fullPage: true});
  // raw editor
  await pg.click('[data-category="All INI files"]'); await pg.waitForTimeout(300);
  await pg.screenshot({path: `${out}/v2-ini.png`});
  await pg.fill('#search', 'render_size'); await pg.waitForTimeout(150);
  const inp = await pg.$('[data-ini-key="gotvr::render_size"]');
  await inp.fill('2560'); await pg.waitForTimeout(100);
  await pg.screenshot({path: `${out}/v2-ini-edit.png`});
  await pg.click('[data-action=ini-save]'); await pg.waitForTimeout(300);
  const saves = await pg.evaluate(() => window.__calls.filter(c => c.action === 'saveIni').map(c => c.args));
  console.log('saveIni:', JSON.stringify(saves));
  await pg.fill('#search', ''); await pg.click('[data-ini="cheeky"]'); await pg.waitForTimeout(300);
  await pg.screenshot({path: `${out}/v2-ini-cheeky.png`});
  // updates: companions + check + install review
  await pg.evaluate(() => location.hash = 'updates'); await pg.waitForTimeout(150);
  await pg.click('[data-action=comp-check][data-id=cheeky]'); await pg.waitForTimeout(200);
  await pg.screenshot({path: `${out}/v2-updates.png`, fullPage: true});
  await pg.click('[data-action=comp-install][data-id=cheeky]'); await pg.waitForTimeout(150);
  await pg.screenshot({path: `${out}/v2-install-review.png`});
  await pg.click('#dialog-confirm'); await pg.waitForTimeout(200);
  await pg.screenshot({path: `${out}/v2-installing.png`, fullPage: true});
  const calls = await pg.evaluate(() => window.__calls.map(c => c.action + (c.args && c.args.confirmReplaceGotvrBuild ? '(confirmed)' : '')));
  console.log('calls:', calls.join(','));
  console.log('controls badge:', await pg.evaluate(async () => { location.hash = 'controls'; await new Promise(r => setTimeout(r, 150)); return [...document.querySelectorAll('.toolbar .badge')].map(b => b.textContent).join(' | ') + ' / guide=' + document.querySelector('#headset').value; }));
  if (errors.length) console.log('ERRORS', errors);
  await b.close();
})();

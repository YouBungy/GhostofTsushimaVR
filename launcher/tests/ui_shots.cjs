// Visual/behaviour check of the packaged UI with a TEST-ONLY stand-in for the native bridge (never shipped).
const {chromium} = require('playwright');
const fs = require('fs'), path = require('path');
const ui = path.resolve(process.argv[2]), out = path.resolve(process.argv[3]), liveIni = fs.readFileSync(process.argv[4], 'utf8');
const values = {}; let sec = '';
for (const line of liveIni.split(/\r?\n/)) { const t = line.trim(); if (t.startsWith('[')) { sec = t.slice(1, -1).toLowerCase(); continue; } if (sec !== 'gotvr' || !t || t[0] === ';') continue; const i = t.indexOf('='); if (i > 0) { const k = t.slice(0, i).trim(); if (!(k in values)) values[k] = t.slice(i + 1).trim(); } }
const dir = process.env.GOTVR_TEST_GAME_DIR || path.join(out, 'fixture-game');
const file = (p, present = true) => ({path: p, present, size: 3310592, modified: '2026-11-08 12:52', sha256: 'ab12cd34ef56ab12cd34ef56'});
const payload = {complete: true, ownerDefaults: true, files: [{path: 'xinput1_4.dll', size: 3310592}, {path: 'GoTVR\\GoTVRHost.exe', size: 2173952}, {path: 'GoTVR\\openxr_loader.dll', size: 2086400}, {path: 'GoTVR\\fonts\\OFL.txt', size: 4399}, {path: 'GoTVR\\fonts\\ShipporiMincho-SemiBold-sub.ttf', size: 235816}]};
const scenarios = {
  none: {inspect: {gameRunning: false, installation: null, candidates: [], payload}},
  found: {inspect: {gameRunning: false, installation: {dir, source: 'steam', gameFound: true, modInstalled: false, dll: file('', false), host: file('', false), loader: file('', false), ini: file('', false)}, candidates: [{dir, source: 'steam', modInstalled: false}], payload}},
  installed: {inspect: {gameRunning: false, installation: {dir, source: 'steam', gameFound: true, modInstalled: true, dll: file('x'), host: file('h'), loader: file('l'), ini: file('i')}, candidates: [{dir, source: 'steam', modInstalled: true}], payload}},
};
(async () => {
  const b = await chromium.launch();
  for (const [name, sc] of Object.entries(scenarios)) {
    const pg = await b.newPage({viewport: {width: 1366, height: 900}});
    const errors = []; pg.on('pageerror', e => errors.push(e.message)); pg.on('console', m => { if (m.type() === 'error') errors.push(m.text()); });
    await pg.addInitScript(()=>{addEventListener('DOMContentLoaded',()=>{const g=document.getElementById('guide');if(g)g.showModal=()=>{};});});   // the first-start walkthrough has its own test (guide_walkthrough.cjs); here it must not cover the page
    await pg.addInitScript(([sc, values, dir]) => {
      const listeners = []; window.__calls = [];
      const reply = (id, result) => setTimeout(() => listeners.forEach(f => f({data: {id, ok: true, result}})), 30);
      window.chrome = {webview: {addEventListener: (t, f) => listeners.push(f), postMessage: m => {
        window.__calls.push(m);
        if (m.action === 'inspect') reply(m.id, sc.inspect);
        else if (m.action === 'readConfig') reply(m.id, {exists: true, path: dir + '\\GoTVR\\gotvr.ini', revision: 'r1', values, duplicates: []});
        else if (m.action === 'saveConfig') reply(m.id, {config: {exists: true, path: dir + '\\GoTVR\\gotvr.ini', revision: 'r2', values: {...values, ...m.args.patch}, duplicates: []}, changed: Object.keys(m.args.patch), appended: []});
        else listeners.forEach(f => f({data: {id: m.id, ok: false, error: {code: 'test', message: 'not in test'}}}));
      }}};
    }, [sc, values, dir]);
    await pg.goto('file://' + ui + '/launcher/index.html');
    await pg.waitForTimeout(400);
    await pg.screenshot({path: `${out}/${name}.png`});
    if (name === 'installed') {
      const shown = await pg.evaluate(() => ({mode: document.querySelector('#mode')?.value, size: document.querySelector('#render_size')?.value, dlss: document.querySelector('#quick_dlss')?.value, rt: document.querySelector('#vr_runtime')?.value, fg: document.querySelector('#vr_frame_generation')?.value}));
      console.log('installed play page shows', JSON.stringify(shown), 'live:', values.vr_same_frame, values.vr_afw, values.render_size, values.dlss_quality, values.vr_frame_generation);
      // navigate everywhere: no saveConfig may be sent
      for (const h of ['settings', 'controls', 'updates', 'crash', 'play']) { await pg.evaluate(h => location.hash = h, h); await pg.waitForTimeout(150); if (h === 'settings') await pg.screenshot({path: `${out}/settings.png`}); }
      await pg.selectOption('#headset', 'index');
      let calls = await pg.evaluate(() => window.__calls.map(c => c.action));
      console.log('calls after navigation + guide change:', calls.join(','));
      // change one setting and save: patch must contain exactly that key
      await pg.selectOption('#render_size', values.render_size === '2560' ? '2304' : '2560');
      await pg.waitForTimeout(100);
      await pg.screenshot({path: `${out}/dirty.png`});
      await pg.evaluate(() => document.querySelector('[data-action=save]').click());
      await pg.waitForTimeout(300);
      const saves = await pg.evaluate(() => window.__calls.filter(c => c.action === 'saveConfig').map(c => c.args));
      console.log('save patches:', JSON.stringify(saves));
      // mode change -> three mode keys (and FG dependency review only if FG on)
      await pg.selectOption('#mode', 'native'); await pg.waitForTimeout(100);
      await pg.evaluate(() => document.querySelector('[data-action=review]').click()); await pg.waitForTimeout(100);
      console.log('review after mode change:', (await pg.textContent('#dialog pre')).replace(/\n/g, ' | '));
      await pg.screenshot({path: `${out}/review.png`});
    }
    if (errors.length) console.log(name, 'ERRORS', errors);
    await pg.close();
  }
  // narrow width
  const pg = await b.newPage({viewport: {width: 760, height: 900}});
  await pg.addInitScript(()=>{addEventListener('DOMContentLoaded',()=>{const g=document.getElementById('guide');if(g)g.showModal=()=>{};});});   // the first-start walkthrough has its own test (guide_walkthrough.cjs); here it must not cover the page
  await pg.addInitScript(sc => { const L = []; window.chrome = {webview: {addEventListener: (t, f) => L.push(f), postMessage: m => setTimeout(() => L.forEach(f => f({data: {id: m.id, ok: true, result: sc.inspect}})), 20)}}; }, scenarios.found);
  await pg.goto('file://' + ui + '/launcher/index.html'); await pg.waitForTimeout(300);
  await pg.screenshot({path: `${out}/found-narrow.png`, fullPage: true});
  // no bridge at all (opened as a plain page)
  const p2 = await b.newPage({viewport: {width: 1366, height: 900}});
  await p2.goto('file://' + ui + '/launcher/index.html'); await p2.waitForTimeout(300);
  await p2.screenshot({path: `${out}/nobridge.png`});
  await b.close();
})();

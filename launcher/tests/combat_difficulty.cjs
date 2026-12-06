// Exercise the launcher's real catalog and save logic without opening a window.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const ui = path.resolve(__dirname, '../ui');
const source = name => fs.readFileSync(path.join(ui, name), 'utf8');
const window = {};
const context = vm.createContext({window});
vm.runInContext(source('defaults/owner-defaults.js'), context);
vm.runInContext(source('catalog.js'), context);
const key = 'vr_combat_difficulty';
const def = window.GOTVR_SETTINGS.find(row => row.id === key);
assert.equal(window.GOTVR_CATEGORIES.filter(x => x === 'Combat').length, 1);
assert.equal(def.category, 'Combat');
assert.equal(def.fallback, 'default');
assert.deepEqual(Array.from(def.options, pair => pair[0]), ['default', 'easy', 'hard']);
const app = source('app.js');
function actual(start, end) {
  const pos = app.indexOf(start), stop = app.indexOf(end, pos);
  assert.ok(pos >= 0 && stop > pos);
  return app.slice(pos, stop);
}
const values = {parry_difficulty:'custom', parry_impact_perfect_ms:'61', parry_enh_cross_deg:'32',
  parry_intercept_lead_ms:'231', parry_deflect_windup_ms:'175', enemy_block_guard_ms:'713'};
const original = {...values};
Object.assign(context, {schema:window.GOTVR_SETTINGS, owner:window.GOTVR_OWNER_DEFAULTS.values,
  fileOk:()=>true, val:(file,section,k)=>values[k], lc:v=>String(v).toLowerCase(),
  gameUpscaling:()=>({}), UPSCALING_KEYS:[], inherited:new Set(), same:(a,b)=>a===b});
vm.runInContext(actual('function readSetting(', 'function gameUpscaling('),context);
vm.runInContext(actual('function patchList(', 'const dirty='),context);
assert.equal(context.readSetting(def), 'default');
context.fileOk = ()=>false;
assert.equal(context.readSetting(def), 'default'); // first installation, before the INI exists
context.fileOk = ()=>true;
for (const choice of ['easy','hard','default']) {
  const current = context.readSetting(def);
  context.saved = {[key]:current};
  context.draft = {[key]:choice};
  const delta = JSON.parse(JSON.stringify(context.patchList()));
  assert.deepEqual(delta, [{file:'gotvr',section:'gotvr',key,value:choice,id:key}]);
  values[key] = delta[0].value;
  assert.equal(context.readSetting(def), choice);
}
delete values[key];
assert.deepEqual(values, original);
console.log('Combat tab: global default, existing and new profiles, all three selections and single-key saves passed');

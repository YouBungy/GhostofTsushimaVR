// One-time explicit baseline capture, never part of launcher startup/build/update.
// Refuses to replace an established baseline. Refresh requires the owner's authorization.
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto');
const source=process.argv[2];
if(!source)throw Error('Pass the explicit INI path to capture.');
const out=path.join(__dirname,'defaults');
if(fs.existsSync(out))throw Error('Owner baseline already exists. Do not overwrite without explicit owner authorization.');
const bytes=fs.readFileSync(source),hash=crypto.createHash('sha256').update(bytes).digest('hex');
let section='',values={};
for(const line of bytes.toString('utf8').replace(/^\uFEFF/,'').split(/\r?\n/)){
  const sec=line.match(/^\s*\[([^\]]+)\]/);if(sec){section=sec[1].toLowerCase();continue;}
  if(section!=='gotvr'||/^\s*[;#]/.test(line))continue;
  const kv=line.match(/^\s*([^=]+?)\s*=\s*(.*?)\s*$/);if(!kv)continue;
  const k=kv[1].toLowerCase();if(Object.hasOwn(values,k))throw Error('Duplicate key requires review: '+k);
  values[k]=kv[2];
}
const data={source:"<GAME_DIR>/GoTVR/gotvr.ini",capturedAt:new Date().toISOString(),sha256:hash,policy:'Owner-approved baseline. Never rewrite, optimize, or replace without explicit owner instruction. Existing live INI wins on load.',values};
fs.mkdirSync(out);fs.writeFileSync(path.join(out,'owner-defaults.ini'),bytes,{flag:'wx'});
fs.writeFileSync(path.join(out,'owner-defaults.json'),JSON.stringify(data,null,2)+'\n',{flag:'wx'});
fs.writeFileSync(path.join(out,'owner-defaults.js'),'// Generated from the exact owner baseline. Do not hand-edit.\nwindow.GOTVR_OWNER_DEFAULTS = '+JSON.stringify(data,null,2)+';\n',{flag:'wx'});
if(crypto.createHash('sha256').update(fs.readFileSync(source)).digest('hex')!==hash)throw Error('Source changed during capture; review snapshot before use.');
console.log('Captured '+Object.keys(values).length+' keys; source unchanged; SHA-256 '+hash);

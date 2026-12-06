// Real production UI, fixture bridge only: never opens or writes a game INI.
// Separate settings files. Viewing either must not mutate the other.
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const {pathToFileURL}=require('node:url');
let pw;try{pw=require('playwright');}catch{pw=require(path.resolve(process.execPath,'../../node_modules/playwright'));}
const ui=path.resolve(process.argv[2]||path.join(__dirname,'../ui'));
(async()=>{
 const fallback=['C:/Program Files/Google/Chrome/Application/chrome.exe','C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'].find(fs.existsSync);
 const browser=await pw.chromium.launch({headless:true,...(fs.existsSync(pw.chromium.executablePath())?{}:{executablePath:fallback})});
 try{
  const page=await browser.newPage({viewport:{width:1100,height:800}}),errors=[];page.on('pageerror',e=>errors.push(e.message));
  await page.addInitScript(()=>{addEventListener('DOMContentLoaded',()=>{const g=document.getElementById('guide');if(g)g.showModal=()=>{};});});   // the first-start walkthrough has its own test (guide_walkthrough.cjs); here it must not cover the page
  await page.addInitScript(()=>{
   const listeners=[];window.testCalls=[];
   const plugin={FixMotionBlur:'0',Width:'0.55',NrEnabled:'0'};
   const values={pair_late_warp:'1',foveated_dlss:'1',vr_aa:'DLSS',xr:'4',vr_same_frame:'1',vr_afw:'0',vr_frame_generation:'0',render_size:'2304',render_size_dynamic:'0',hand_collisions:'0',weapon_collisions:'1'};
   const stored=JSON.parse(sessionStorage.getItem('saved')||'{}');
   Object.assign(plugin,stored.plugin);Object.assign(values,stored.values);
   const config=id=>({exists:true,path:'fixture/'+id+'.ini',revision:'fixture',entries:Object.entries(id==='cheeky'?plugin:values).map(([key,value])=>({section:id==='cheeky'?'CheekyFoveatedDLSS':'gotvr',key,value,count:1}))});
   window.chrome={webview:{addEventListener:(_,fn)=>listeners.push(fn),postMessage:m=>{
    window.testCalls.push(m);let result={};
    if(m.action==='inspect')result={gameRunning:false,installation:{dir:'fixture',gameFound:true,modInstalled:true},candidates:[],payload:{complete:false}};
    if(m.action==='readIni')result=['cheeky','gotvr'].includes(m.args.id)?config(m.args.id):{exists:false};
    if(m.action==='saveIni'){for(const ch of m.args.changes)(m.args.id==='cheeky'?plugin:values)[ch.key]=ch.value;sessionStorage.setItem('saved',JSON.stringify({plugin,values}));result={file:config(m.args.id),changed:m.args.changes.map(ch=>ch.key),appended:[]};}
    if(m.action==='companions')result={cheeky:{installed:true},ofxr:{installed:true,version:'v994'}};
    if(m.action==='listIni')result=[];
    setTimeout(()=>listeners.forEach(fn=>fn({data:{id:m.id,ok:true,result}})),0);
   }}};
  });
  await page.goto(pathToFileURL(path.join(ui,'index.html')).href);
  await page.waitForFunction(()=>testCalls.some(c=>c.action==='readIni'));
  await page.evaluate(()=>location.hash='settings');
  const saves=()=>page.evaluate(()=>testCalls.filter(c=>c.action==='saveIni').map(c=>c.args.changes.map(e=>[e.section,e.key,e.value])));
  // Picture: defaults shown, nothing written by looking.
  await page.locator('[data-category="Picture"]').click();

  page.setDefaultTimeout(4000);
  const warp=page.locator('#f-pair_late_warp'), fix=page.locator('#f-cheeky_center_motion');
  assert.equal(await warp.isChecked(),true);assert.equal(await fix.isChecked(),false);
  assert.deepEqual(await saves(),[]);
  for(const [field,section,key,checked] of [[warp,'gotvr','pair_late_warp',false],[fix,'CheekyFoveatedDLSS','FixMotionBlur',true],[warp,'gotvr','pair_late_warp',true],[fix,'CheekyFoveatedDLSS','FixMotionBlur',false]]){
    await page.evaluate(()=>{testCalls.length=0;});
    await field.evaluate(el=>el.click());
    assert.deepEqual(await saves(),[]);
    await page.locator('[data-action="save"]').click();
    await page.waitForFunction(()=>testCalls.some(c=>c.action==='saveIni'));
    await page.waitForFunction(()=>document.querySelector('.savebar strong')?.textContent==='Settings');
    assert.deepEqual(await saves(),[[[section,key,checked?'1':'0']]]);
    assert.equal(await field.isChecked(),checked);
    await page.reload();
    await page.waitForFunction(()=>testCalls.some(c=>c.action==='readIni'));
    await page.evaluate(()=>location.hash='settings');
    await page.locator('[data-category="Picture"]').click();
    await page.waitForFunction(({id,checked})=>document.querySelector(id)?.checked===checked,{id:key==='pair_late_warp'?'#f-pair_late_warp':'#f-cheeky_center_motion',checked});
    assert.deepEqual(await saves(),[]);
  }
  assert.deepEqual(errors,[]);await page.close();
  console.log('PASS late warp and Cheeky center motion. Both directions, no automatic writes, only the intended setting saved.');
 }finally{await browser.close();}
})().catch(e=>{console.error('FAIL',e);process.exit(1);});

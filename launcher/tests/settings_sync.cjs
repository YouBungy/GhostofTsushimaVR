// Production UI with synthetic settings only; no real launcher, game or INI.
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const {pathToFileURL}=require('node:url');
let pw;try{pw=require('playwright');}catch{pw=require(path.resolve(process.execPath,'../../node_modules/playwright'));}
(async()=>{
 const fallback=['C:/Program Files/Google/Chrome/Application/chrome.exe','C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'].find(fs.existsSync);
 const browser=await pw.chromium.launch({headless:true,...(fs.existsSync(pw.chromium.executablePath())?{}:{executablePath:fallback})});
 try{
  const page=await browser.newPage(),errors=[];page.on('pageerror',e=>errors.push(e.message));
  await page.addInitScript(()=>{
   const listeners=[];window.calls=[];window.running=false;
   const record=(section,values)=>({exists:true,path:'fixture/'+section,revision:'1',entries:Object.entries(values).map(([key,value])=>({section,key,value,count:1}))});
   window.files={gotvr:record('gotvr',{xr:'4',vr_same_frame:'1',vr_afw:'0',vr_aa:'dlss',dlss_quality:'quality',vr_runtime:'auto',cutscene_bars_scale:'1.5'}),game:record('Graphics',{TextureQuality:'3',ShadowQuality:'3',AA:'3',UpscaleMethod:'1',UpscaleQuality:'3'})};
   window.changeGame=(key,value)=>{files.game.entries.find(e=>e.key===key).value=value;files.game.revision=String(+files.game.revision+1);window.dispatchEvent(new Event('focus'));};
   window.chrome={webview:{addEventListener:(_,fn)=>listeners.push(fn),postMessage:m=>{
    calls.push(m);let result={};
    if(m.action==='inspect')result={gameRunning:running,installation:{dir:'fixture',profile:'GoTVR',gameFound:true,modInstalled:true},candidates:[],payload:{complete:false}};
    if(m.action==='readIni')result=files[m.args.id]||{exists:false};
    if(m.action==='settingsSnapshot')result={gameRunning:running,profile:'GoTVR',files:{...files,cheeky:{exists:false},ofxr:{exists:false},'ofxr-profile':{exists:false},'ofxr-host':{exists:false}}};
    if(m.action==='saveIni'){
     const file=files[m.args.id];
     if(file.revision!==m.args.revision){setTimeout(()=>listeners.forEach(fn=>fn({data:{id:m.id,ok:false,error:{code:'changed',message:'Changed outside launcher'}}})),0);return;}
     for(const change of m.args.changes){const old=file.entries.find(e=>e.key===change.key);if(old)old.value=change.value;else file.entries.push({...change,count:1});}
     file.revision=String(+file.revision+1);
     if(m.args.id==='gotvr'){files.game.revision=String(+files.game.revision+1);files.game.entries.find(e=>e.key==='UpscaleQuality').value='2';}
     result={file,changed:[],appended:[]};
    }
    if(m.action==='listIni')result=[];
    const data=JSON.parse(JSON.stringify(result));const deliver=()=>listeners.forEach(fn=>fn({data:{id:m.id,ok:true,result:data}}));
    if(m.action==='settingsSnapshot'&&window.holdSnapshots)window.releaseSnapshot=deliver;else setTimeout(deliver,0);
   }}};
  });
  await page.goto(pathToFileURL(path.join(__dirname,'../ui/index.html')).href+'#settings');
  await page.waitForFunction(()=>document.querySelector('[data-key="vr_aa"]'));
  await page.evaluate(()=>location.hash='settings');
  await page.locator('[data-category="Picture"]').click();
  assert.equal(await page.locator('#f-vr_aa').inputValue(),'DLSS');
  assert.equal(await page.locator('#f-dlss_quality').isDisabled(),false);
  await page.locator('[data-category="Graphics"]').click();
  await page.evaluate(()=>changeGame('ShadowQuality','1'));
  await page.waitForFunction(()=>document.querySelector('#f-g_ShadowQuality')?.value==='1');
  assert.equal(await page.evaluate(()=>calls.filter(c=>c.action==='saveIni').length),0);
  // An INI edit survives an independent game-graphics refresh.
  await page.locator('[data-category="Picture"]').click();await page.locator('#f-dlss_quality').selectOption('balanced');
  await page.evaluate(()=>changeGame('TextureQuality','1'));
  await page.waitForFunction(()=>calls.filter(c=>c.action==='settingsSnapshot').length>=3);
  assert.equal(await page.locator('#f-dlss_quality').inputValue(),'balanced');
  await page.locator('[data-category="Graphics"]').click();
  await page.waitForFunction(()=>document.querySelector('#f-g_TextureQuality')?.value==='1');
  await page.locator('#f-g_ShadowQuality').selectOption('2');
  // Saving both files must save graphics before DLSS preparation changes its revision.
  await page.locator('[data-action="save"]').click();
  await page.waitForFunction(()=>calls.filter(c=>c.action==='saveIni').length===2);
  assert.deepEqual(await page.evaluate(()=>calls.filter(c=>c.action==='saveIni').map(c=>c.args.id)),['game','gotvr']);
  await page.waitForFunction(()=>document.querySelector('[data-action="save"]')?.disabled);
  await page.locator('#f-g_ShadowQuality').selectOption('3');
  await page.evaluate(()=>changeGame('ShadowQuality','4'));
  await page.locator('[data-action="settings-reload"]').waitFor();
  assert.equal(await page.locator('#f-g_ShadowQuality').inputValue(),'3');
  await page.locator('[data-action="settings-reload"]').click();await page.locator('#dialog-confirm').click();
  await page.waitForFunction(()=>document.querySelector('#f-g_ShadowQuality')?.value==='4');
  assert.equal(await page.evaluate(()=>calls.filter(c=>c.action==='saveIni').length),2);
  // A read that started before Save must not replace Save's newer result.
  await page.waitForTimeout(100);
  await page.evaluate(()=>{window.holdSnapshots=true;window.dispatchEvent(new Event('focus'));});
  await page.waitForFunction(()=>typeof window.releaseSnapshot==='function');
  await page.locator('#f-g_ShadowQuality').selectOption('3');await page.locator('[data-action="save"]').click();
  await page.waitForFunction(()=>calls.filter(c=>c.action==='saveIni').length===3&&document.querySelector('[data-action="save"]')?.disabled);
  await page.evaluate(()=>{window.holdSnapshots=false;window.releaseSnapshot();});await page.waitForTimeout(100);
  assert.equal(await page.locator('#f-g_ShadowQuality').inputValue(),'3');
  assert.deepEqual(errors,[]);
  console.log('PASS: lowercase DLSS, external refresh, no incidental writes, retained edits, graphics-before-DLSS save, conflict reload, stale response rejected');
 }finally{await browser.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});

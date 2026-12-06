// Headless UI contract check. The bridge below never touches an installation.
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const {pathToFileURL}=require('node:url');
let pw;try{pw=require('playwright');}catch{pw=require(path.resolve(process.execPath,'../../node_modules/playwright'));}
const root=path.resolve(__dirname,'../..');
const ui=path.resolve(process.argv[2]||path.join(root,'launcher/dist/GoTVRLauncher/ui/launcher'));
(async()=>{
 const fallback=['C:/Program Files/Google/Chrome/Application/chrome.exe','C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'].find(fs.existsSync);
 const browser=await pw.chromium.launch({headless:true,...(fs.existsSync(pw.chromium.executablePath())?{}:{executablePath:fallback})});
 try{
  for(const custom of [false,true]){
   const page=await browser.newPage();const errors=[];page.on('pageerror',e=>errors.push(e.message));
   // Exercise the current catalog against the packaged production app.
   await page.addInitScript(()=>{addEventListener('DOMContentLoaded',()=>{const g=document.getElementById('guide');if(g)g.showModal=()=>{};});});   // the first-start walkthrough has its own test (guide_walkthrough.cjs); here it must not cover the page
   await page.addInitScript(custom=>{
    const listeners=[];window.testCalls=[];
    let values={xr:'4',vr_same_frame:'0',vr_afw:'1',dlss_quality:'quality',vr_frame_generation:'off',unknown_calibration:'keep me',...(custom?{fp_eye_up_cm:'7.25',units_per_m:'97',player_height_cm:'182',world_scale:'1.15'}:{})};
    const config=()=>({exists:true,path:'test/GoTVR/gotvr.ini',revision:'test',entries:Object.entries(values).map(([key,value])=>({section:'gotvr',key,value,count:1}))});
    window.chrome={webview:{addEventListener:(_,fn)=>listeners.push(fn),postMessage:m=>{
     window.testCalls.push(m);let result;
     if(m.action==='inspect')result={gameRunning:false,installation:{dir:'test',gameFound:true,modInstalled:true},candidates:[],payload:{complete:false}};
     else if(m.action==='readIni')result=m.args.id==='gotvr'?config():{exists:false};
     else if(m.action==='saveIni'){for(const e of m.args.changes)values[e.key]=e.value;result={file:config(),changed:m.args.changes.map(e=>e.key),appended:[]};}
     else if(['companions','scanRuntime','detectHeadset'].includes(m.action))result={};
     else if(m.action==='listIni')result=[];
     else throw Error('Unexpected action '+m.action);
     setTimeout(()=>listeners.forEach(fn=>fn({data:{id:m.id,ok:true,result}})),0);
    }}};
   },custom);
   await page.goto(pathToFileURL(path.join(ui,'index.html')).href);
   await page.waitForFunction(()=>window.testCalls.some(c=>c.action==='readIni'));
   await page.evaluate(()=>location.hash='settings');
   await page.locator('[data-category="VRIK / World"]').click();
   assert.equal(await page.locator('#f-fp_eye_up_cm').inputValue(),custom?'7.25':'0');
   assert.equal(await page.locator('#f-units_per_m').inputValue(),custom?'97':'100');
   assert.equal(await page.locator('#f-player_height_cm').inputValue(),custom?'182':'0');
   assert.equal(await page.locator('#f-world_scale').inputValue(),custom?'1.15':'1.0');
   assert.equal(await page.locator('#f-fp_run_drop_scale').inputValue(),'0.5');
   assert.equal(await page.locator('#f-fp_roll_drop_scale').inputValue(),'0.33333333');
   assert.ok(await page.locator('#f-fp_roll_comfort').isChecked());
   assert.ok(await page.locator('#f-fp_roll_body').isChecked());
   assert.equal(await page.evaluate(()=>testCalls.filter(c=>c.action==='saveIni').length),0);
   await page.locator('#f-player_height_cm').fill('179');
   await page.locator('#f-player_height_cm').blur();
   await page.locator('[data-action="save"]').click();
   await page.waitForFunction(()=>testCalls.some(c=>c.action==='saveIni'));
   await page.locator('#toast.visible').filter({hasText:'Saved 1 value'}).waitFor();
   assert.deepEqual(await page.evaluate(()=>testCalls.filter(c=>c.action==='saveIni').map(c=>c.args.changes.map(e=>[e.key,e.value]))),[[['player_height_cm','179']]]);
   assert.equal(await page.locator('#f-fp_eye_up_cm').inputValue(),custom?'7.25':'0');
   assert.equal(await page.locator('#f-units_per_m').inputValue(),custom?'97':'100');
   assert.equal(await page.locator('#f-world_scale').inputValue(),custom?'1.15':'1.0');
   await page.locator('#f-world_scale').fill('1.125');
   await page.locator('#f-world_scale').blur();
   await page.locator('[data-action="save"]').click();
   await page.waitForFunction(()=>testCalls.filter(c=>c.action==='saveIni').length===2);
   assert.deepEqual(await page.evaluate(()=>testCalls.filter(c=>c.action==='saveIni').map(c=>c.args.changes.map(e=>[e.key,e.value]))),
    [[['player_height_cm','179']],[['world_scale','1.125']]]);
   assert.equal(await page.locator('#f-player_height_cm').inputValue(),'179');
   assert.equal(await page.locator('#f-units_per_m').inputValue(),custom?'97':'100');
   assert.deepEqual(errors,[]);await page.close();
  }
  console.log('PASS: game defaults, exact custom height/scale, read-only navigation, height-only and fractional scale-only save patches.');
 }finally{await browser.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});

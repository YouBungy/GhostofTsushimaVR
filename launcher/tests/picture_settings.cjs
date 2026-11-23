// Real production UI, fixture bridge only: never opens or writes a game INI.
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const {pathToFileURL}=require('node:url');
let pw;try{pw=require('playwright');}catch{pw=require(path.resolve(process.execPath,'../../node_modules/playwright'));}
const ui=path.resolve(process.argv[2]||path.join(__dirname,'../ui'));
(async()=>{
 const fallback=['C:/Program Files/Google/Chrome/Application/chrome.exe','C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'].find(fs.existsSync);
 const browser=await pw.chromium.launch({headless:true,...(fs.existsSync(pw.chromium.executablePath())?{}:{executablePath:fallback})});
 try{for(const custom of [false,true]){
  const page=await browser.newPage({viewport:{width:1100,height:800}}),errors=[];page.on('pageerror',e=>errors.push(e.message));
  await page.addInitScript(custom=>{
   const listeners=[];window.testCalls=[];
   const values={xr:'4',vr_same_frame:'1',vr_afw:'0',vr_frame_generation:'1',unknown_calibration:'unchanged',...(custom?{cutscene_bars_scale:'2.25'}:{})};
   const config=()=>({exists:true,path:'fixture/gotvr.ini',revision:'fixture',entries:Object.entries(values).map(([key,value])=>({section:'gotvr',key,value,count:1}))});
   window.chrome={webview:{addEventListener:(_,fn)=>listeners.push(fn),postMessage:m=>{
    window.testCalls.push(m);let result={};
    if(m.action==='inspect')result={gameRunning:false,installation:{dir:'fixture',gameFound:true,modInstalled:true},candidates:[],payload:{complete:false}};
    if(m.action==='readIni')result=m.args.id==='gotvr'?config():{exists:false};
    if(m.action==='saveIni'){for(const ch of m.args.changes)values[ch.key]=ch.value;result={file:config(),changed:m.args.changes.map(ch=>ch.key),appended:[]};}
    if(m.action==='companions')result={ofxr:{installed:true,version:'v994'}};
    if(m.action==='listIni')result=[];
    setTimeout(()=>listeners.forEach(fn=>fn({data:{id:m.id,ok:true,result}})),0);
   }}};
  },custom);
  await page.goto(pathToFileURL(path.join(ui,'index.html')).href);
  await page.waitForFunction(()=>testCalls.some(c=>c.action==='readIni'));
  await page.evaluate(()=>location.hash='settings');
  await page.locator('[data-category="Picture"]').click();
  assert.equal(await page.locator('#f-cutscene_bars_scale').inputValue(),custom?'2.25':'1.5');
  assert.equal(await page.locator('#f-cutscene_bars_scale').getAttribute('min'),'1');
  assert.equal(await page.locator('#f-cutscene_bars_scale').getAttribute('max'),'4');
  assert.equal(await page.locator('#f-vr_frame_generation option[value="3"]').count(),1);
  assert.equal(await page.evaluate(()=>testCalls.filter(c=>c.action==='saveIni').length),0);
  await page.locator('#f-cutscene_bars_scale').fill('1.8');await page.locator('#f-cutscene_bars_scale').blur();
  await page.locator('[data-action="save"]').click();
  await page.waitForFunction(()=>testCalls.some(c=>c.action==='saveIni'));
  assert.deepEqual(await page.evaluate(()=>testCalls.filter(c=>c.action==='saveIni').map(c=>c.args.changes.map(e=>[e.key,e.value]))),[[['cutscene_bars_scale','1.8']]]);
  assert.deepEqual(errors,[]);await page.close();
 } console.log('PASS: letterbox inherited 1.5, exact live value, Picture control, zero incidental writes, one-key save, interpolation option.');}
 finally{await browser.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});

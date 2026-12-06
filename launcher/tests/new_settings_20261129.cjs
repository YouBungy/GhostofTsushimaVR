// Real production UI, fixture bridge only: never opens or writes a game INI.
// 29 Nov: riding direction, vibration multiplier, custom width x height, even pacing (with its pop-up box).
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
   const values={xr:'4',vr_same_frame:'1',vr_afw:'0',vr_frame_generation:'0',render_size:'2304',render_size_dynamic:'0',hand_collisions:'0',weapon_collisions:'1'};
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
  });
  await page.goto(pathToFileURL(path.join(ui,'index.html')).href);
  await page.waitForFunction(()=>testCalls.some(c=>c.action==='readIni'));
  await page.evaluate(()=>location.hash='settings');
  const saves=()=>page.evaluate(()=>testCalls.filter(c=>c.action==='saveIni').map(c=>c.args.changes.map(e=>[e.section,e.key,e.value])));
  // Picture: defaults shown, nothing written by looking.
  await page.locator('[data-category="Picture"]').click();
  assert.equal(await page.locator('#f-render_width').count(),0);assert.equal(await page.locator('#f-render_height').count(),0);   // no rows of their own
  assert.equal(await page.locator('#f-render_size').inputValue(),'2304');
  assert.equal(await page.locator('#f-render_size option[value="custom"]').count(),1);
  assert.equal(await page.locator('#f-render_size option[value="custom-edit"]').count(),0);
  assert.equal(await page.locator('#f-xr_even_pacing').isChecked(),false);
  assert.equal(await page.locator('#f-render_size_dynamic').isDisabled(),false);
  assert.deepEqual(await saves(),[]);
  // Even pacing on: the box pops up and says when to use it and to use motion smoothing with it.
  await page.locator('#f-xr_even_pacing').evaluate(el=>el.click());
  await page.waitForFunction(()=>document.querySelector('#dialog').open);
  const box=await page.locator('#dialog-body').innerText();
  assert.match(box,/Even pacing/);assert.match(box,/Use this if frames feel uneven/);assert.match(box,/motion smoothing/i);
  await page.locator('#dialog-close').click();
  assert.equal(await page.locator('#f-xr_even_pacing').isChecked(),true);
  // Custom in the resolution list opens the box for width and height. Closing it changes nothing.
  await page.locator('#f-render_size').selectOption('custom');
  await page.waitForFunction(()=>document.querySelector('#dialog').open);
  assert.match(await page.locator('#dialog-body').innerText(),/Custom resolution per eye/);
  assert.equal(await page.locator('#cs-w').inputValue(),'2304');assert.equal(await page.locator('#cs-h').inputValue(),'2304');   // no headset chosen: the current square size
  await page.locator('#dialog-close').click();
  assert.equal(await page.locator('#f-render_size').inputValue(),'2304');assert.equal(await page.locator('#f-render_size_dynamic').isDisabled(),false);
  // A value out of range is refused and the box comes back with what was typed.
  await page.locator('#f-render_size').selectOption('custom');await page.waitForFunction(()=>document.querySelector('#dialog').open);
  await page.locator('#cs-w').fill('300');await page.locator('#cs-h').fill('2688');await page.locator('#dialog-confirm').click();
  await page.waitForFunction(()=>document.querySelector('#dialog').open&&/Both must be numbers/.test(document.querySelector('#dialog-body').innerText));
  assert.equal(await page.locator('#cs-w').inputValue(),'300');
  // A real size: the list shows it as the chosen entry, with an entry to change it; adaptive resolution is locked.
  await page.locator('#cs-w').fill('2496');await page.locator('#cs-h').fill('2688');await page.locator('#dialog-confirm').click();
  await page.waitForFunction(()=>!document.querySelector('#dialog').open);
  assert.equal(await page.locator('#f-render_size').inputValue(),'custom');
  assert.match(await page.locator('#f-render_size option[value="custom"]').innerText(),/Custom · 2496 × 2688/);
  assert.equal(await page.locator('#f-render_size option[value="custom-edit"]').count(),1);
  assert.match(await page.locator('#setting-rows').innerText(),/Custom size, used from the next launch: 2496 × 2688 per eye/);
  assert.equal(await page.locator('#f-render_size_dynamic').isDisabled(),true);
  // "Change the custom size" opens the box again with the current numbers.
  await page.locator('#f-render_size').selectOption('custom-edit');await page.waitForFunction(()=>document.querySelector('#dialog').open);
  assert.equal(await page.locator('#cs-w').inputValue(),'2496');assert.equal(await page.locator('#cs-h').inputValue(),'2688');
  await page.locator('#cs-w').fill('3840');await page.locator('#cs-h').fill('3200');await page.locator('#dialog-confirm').click();
  await page.waitForFunction(()=>!document.querySelector('#dialog').open);
  assert.equal(await page.locator('#f-render_size').inputValue(),'custom');
  // Controls: defaults, then changes.
  await page.locator('[data-category="Controls"]').click();
  assert.equal(await page.locator('#f-rumble_multiplier').inputValue(),'100');
  assert.equal(await page.locator('#f-ride_direction').inputValue(),'controller');
  await page.locator('#f-rumble_multiplier').fill('150');await page.locator('#f-rumble_multiplier').blur();
  await page.locator('#f-ride_direction').selectOption('walk');
  assert.deepEqual(await saves(),[]);
  await page.locator('[data-action="save"]').click();
  await page.waitForFunction(()=>testCalls.some(c=>c.action==='saveIni'));
  const got=(await saves()).flat().map(e=>e.join('|')).sort();
  assert.deepEqual(got,['controls|ride_direction|walk','controls|rumble_multiplier|150','gotvr|render_height|3200','gotvr|render_width|3840','gotvr|xr_even_pacing|1'].sort());
  // A listed size afterwards switches the custom size off: both keys go back to 0 on the next save.
  await page.locator('[data-category="Picture"]').click();
  assert.equal(await page.locator('#f-render_size').inputValue(),'custom');
  await page.locator('#f-render_size').selectOption('2560');
  assert.equal(await page.locator('#f-render_size').inputValue(),'2560');assert.equal(await page.locator('#f-render_size option[value="custom-edit"]').count(),0);
  await page.evaluate(()=>{testCalls.length=0;});
  await page.locator('[data-action="save"]').click();
  await page.waitForFunction(()=>testCalls.some(c=>c.action==='saveIni'));
  assert.deepEqual((await saves()).flat().map(e=>e.join('|')).sort(),['gotvr|render_height|0','gotvr|render_size|2560','gotvr|render_width|0']);
  const settingsSettled=()=>page.waitForFunction(()=>document.querySelector('.savebar strong')?.textContent==='Settings'&&document.querySelector('.savebar p')?.textContent.includes('Changes apply on next launch.'));
  await settingsSettled();
  // A one-sided legacy profile appears enabled. Only an explicit save writes the combined switch.
  await page.locator('[data-category="VRIK / World"]').click();
  const contact=page.locator('#f-environment_collisions');
  assert.equal(await contact.isChecked(),true);
  assert.equal(await page.locator('#f-hand_collisions,#f-weapon_collisions').count(),0);
  for(const expected of ['0','1']){
    await page.evaluate(()=>{testCalls.length=0;});
    await contact.evaluate(el=>el.click());
    await page.locator('[data-action="save"]').click();
    await page.waitForFunction(()=>testCalls.some(c=>c.action==='saveIni'));
    assert.deepEqual((await saves()).flat().map(e=>e.join('|')),['gotvr|environment_collisions|'+expected]);
    await settingsSettled();
    assert.equal(await contact.isChecked(),expected==='1');
  }
  assert.deepEqual(errors,[]);await page.close();
  console.log('PASS: new settings show their defaults, write nothing until saved, save exactly the changed keys in their sections; the even-pacing box pops up; Custom in the resolution list opens the width and height box, refuses a bad value, shows the chosen size, can be changed, and a listed size clears it.');
 } finally{await browser.close();}
})().catch(e=>{console.error('FAIL',e);process.exit(1);});

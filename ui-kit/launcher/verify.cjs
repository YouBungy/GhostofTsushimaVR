// Offline checks; isolated headless browser, never attaches to desktop or game.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict'),crypto=require('node:crypto');
const {pathToFileURL}=require('node:url');
let pw;try{pw=require('playwright');}catch{pw=require(path.resolve(process.execPath,'../../node_modules/playwright'));}
const hash=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex');
(async()=>{
 const owner=JSON.parse(fs.readFileSync(path.join(__dirname,'defaults/owner-defaults.json'),'utf8'));
 assert.equal(hash(path.join(__dirname,'defaults/owner-defaults.ini')),owner.sha256);
 const before=fs.existsSync(owner.source)?hash(owner.source):null;
 const fallback=['C:/Program Files/Google/Chrome/Application/chrome.exe','C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'].find(fs.existsSync);
 const browser=await pw.chromium.launch({headless:true,...(fs.existsSync(pw.chromium.executablePath())?{}:{executablePath:fallback})});
 try{
  const p=await browser.newPage({viewport:{width:1366,height:900}}),errors=[],network=[];
  p.on('pageerror',e=>errors.push(e.message));p.on('request',r=>{if(/^https?:/.test(r.url()))network.push(r.url());});
  await p.goto(pathToFileURL(path.join(__dirname,'index.html')).href);await p.evaluate(()=>document.fonts.ready);
  const values=await p.evaluate(()=>Object.fromEntries(GOTVR_SETTINGS.map(s=>[s.key,s.value])));
  for(const [k,v] of Object.entries(values))if(Object.hasOwn(owner.values,k))assert.equal(v,owner.values[k],k);
  for(const k of ['vr_runtime','render_size','vr_frame_generation'])assert.equal(await p.locator('#'+k).inputValue(),owner.values[k],k);
  assert.equal(await p.locator('#quick_dlss').inputValue(),owner.values.dlss_quality);
  assert.equal(await p.locator('[data-key=foveated_dlss]').isChecked(),owner.values.foveated_dlss==='1');
  assert(await p.locator('#vr_frame_generation').isDisabled());
  await p.screenshot({path:path.join(__dirname,'previews/play.png'),fullPage:true});
  await p.getByRole('button',{name:'Flat screen',exact:true}).click();assert(await p.getByRole('heading',{name:'Review related setting change'}).isVisible());
  await p.keyboard.press('Escape');assert.equal(await p.locator('#vr_frame_generation').inputValue(),owner.values.vr_frame_generation);
  await p.getByRole('button',{name:'Flat screen',exact:true}).click();await p.getByRole('button',{name:'Apply both changes'}).click();assert(await p.locator('#mode').isDisabled());
  await p.getByRole('button',{name:'Virtual reality',exact:true}).click();
  await p.locator('summary').first().click();await p.getByRole('button',{name:'Download OFXR',exact:true}).click();assert(await p.getByText('Package detection and downloading are not connected.',{exact:false}).isVisible());await p.keyboard.press('Escape');
  await p.locator('#quick_dlss').selectOption('off');await p.getByRole('button',{name:'Apply both changes'}).click();
  await p.locator('nav a[data-page=settings]').click();assert.equal(await p.locator('#vr_aa').inputValue(),'TAA');assert(await p.locator('#dlss_quality').isDisabled());
  await p.locator('#search').fill('wrist');assert.equal(await p.locator('.setting-row').count(),1);await p.locator('#search').fill('');
  await p.setViewportSize({width:1366,height:1100});await p.screenshot({path:path.join(__dirname,'previews/settings.png'),fullPage:true});await p.setViewportSize({width:1366,height:900});
  await p.getByRole('button',{name:'System',exact:true}).click();await p.locator('#vr_runtime').selectOption('custom');await p.getByRole('button',{name:'Save settings',exact:true}).click();assert(await p.getByRole('heading',{name:'Choose a runtime manifest'}).isVisible());await p.keyboard.press('Escape');
  for(const name of ['controls','updates']){await p.locator(`nav a[data-page=${name}]`).click();await p.screenshot({path:path.join(__dirname,'previews/'+name+'.png'),fullPage:true});}
  await p.getByRole('button',{name:'Check for updates',exact:true}).click();assert(await p.getByRole('heading',{name:'Updates unavailable'}).isVisible());await p.keyboard.press('Escape');
  for(const width of [1366,1100,683,390]){await p.setViewportSize({width,height:900});for(const name of ['play','settings','controls','updates']){await p.locator(`nav a[data-page=${name}]`).click();assert(await p.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),name+' overflow');assert(!/\b(demo|preview|concept|simulated|simulation)\b/i.test(await p.locator('body').innerText()),name+' has presentation labels');}}
  await p.locator('nav a[data-page=play]').click();await p.screenshot({path:path.join(__dirname,'previews/narrow.png'),fullPage:true});
  await p.locator('[data-action=launch]').click();assert(await p.getByRole('heading',{name:'Launch unavailable'}).isVisible());await p.keyboard.press('Escape');
  await p.setViewportSize({width:1366,height:1100});await p.locator('footer a[href="#crash"]').click();
  await p.getByRole('heading',{name:'Help us find what happened.'}).waitFor();
  await p.locator('#report-description').fill('The game closed when I drew the bow.');await p.locator('#report-settings').check();
  await p.locator('nav a[data-page=play]').click();await p.locator('footer a[href="#crash"]').click();
  assert.equal(await p.locator('#report-description').inputValue(),'The game closed when I drew the bow.');assert(await p.locator('#report-settings').isChecked());
  await p.getByRole('button',{name:'Create report ZIP',exact:false}).click();assert(await p.getByRole('heading',{name:'Report export unavailable'}).isVisible());await p.keyboard.press('Escape');
  await p.locator('#report-description').fill('');await p.locator('#report-settings').uncheck();
  await p.screenshot({path:path.join(__dirname,'previews/crash-report.png'),fullPage:true});
  for(const width of [1100,683,390]){await p.setViewportSize({width,height:900});assert(await p.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),'crash report overflow');}
  assert(!/\b(demo|preview|concept|simulated|simulation)\b/i.test(await p.locator('body').innerText()));
  assert.deepEqual(errors,[]);assert.deepEqual(network,[]);
  if(before)assert.equal(hash(owner.source),before,'LIVE INI CHANGED');
  assert.equal(hash(path.join(__dirname,'defaults/owner-defaults.ini')),owner.sha256);
  console.log('PASS: owner values match, immutable baseline, live INI unchanged, dependency review/cancel, Flat/VR, DLSS sync, search, runtime validation, no simulation actions, no demo/concept labels on four pages, responsive layouts, no JS errors or network requests.');
 }finally{await browser.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});

// Exercises the production Play/Updates UI against a simulated native bridge.
const { chromium } = require('playwright');
const assert = require('node:assert/strict');
const path = require('node:path');
const { pathToFileURL } = require('node:url');

async function run() {
  const browser = await chromium.launch(process.env.GOTVR_TEST_BROWSER ?
    { executablePath: process.env.GOTVR_TEST_BROWSER, headless: true } : { headless: true });
  let page;
  try {
    page = await browser.newPage({ viewport:{width:1366,height:900} });
    page.setDefaultTimeout(6500);
    const errors = [];
    page.on('pageerror', e => errors.push(String(e)));
    await page.addInitScript(() => {
      localStorage.setItem('gotvr.tourDone','1');
      const senders = [], fake = { ofxr:{installed:false}, cheeky:{installed:false} };
      window.calls=[];
      const release = (tag,build,approved,latest) => ({
        tag,build,approved,latest,title:tag,published:'2026-12-01',prerelease:latest,
        asset:{name:'bridge.zip',size:80000,sha256:'a'.repeat(64)} });
      const choices={ ofxr:{releases:[release('0.3.3-nightly-v994','994',true,false),release('v0.4.0','1185',false,true)]},
        cheeky:{releases:[release('v0.6.3','',true,false)]} };
      const rows = {gotvr:[['play_mode','vr'],['xr','4'],['vr_same_frame','1'],['vr_afw','0'],['render_size','2800'],
        ['vr_aa','DLSS'],['dlss_quality','quality'],['vr_frame_generation','0'],['foveated_dlss','0']],
        game:[]};
      window.mockCompanions=fake;
      window.chrome = { webview:{ addEventListener:(k,f) => senders.push(f), postMessage:m=>{
        window.calls.push([m.action,m.args]);
        let r={};
        switch(m.action) {
        case 'inspect':r={gameRunning:false,installation:{dir:'C:\\GoTVR-demo',modInstalled:true,profile:'GoTVR',gameFound:true},candidates:[],payload:{complete:true,files:[]}};break;
        case 'readIni':r={exists:m.args.id in rows,entries:(rows[m.args.id]||[]).map(([key,value])=>({section:'gotvr',key,value}))};break;
        case 'companions':r=fake;break;
        case 'companionReleases':r=choices[m.args.id];break;
        case 'installCompanion':
          if(m.args.id==='ofxr')Object.assign(fake.ofxr,{installed:true,version:m.args.tag==='v0.4.0'?'v1185':'v994'});
          else Object.assign(fake.cheeky,{installed:true,installedTag:'v0.6.3',currentPatch:true,gotvrNativeBuild:true});
          r={written:[],unchanged:[],notes:[],state:fake[m.args.id]};break;
        case 'scanRuntime':r={runtime:{active:{},choices:{},implicitLayers:[]}};break;
        case 'detectHeadset':r={devices:[],services:[],lastSession:{found:false}};break;
        case 'reportSession':r={};break;
        }
        setTimeout(()=>senders.forEach(f=>f({data:{id:m.id,ok:true,result:structuredClone(r)}})),2);
      }}};
      document.addEventListener('DOMContentLoaded',()=>{const guide=document.getElementById('guide');if(guide)guide.showModal=()=>{};});
    });
    const ui=path.resolve(process.argv[2]);
    await page.goto(pathToFileURL(path.join(ui,'index.html')).href);
    const addons=page.locator('details.addons').filter({hasText:'Frame generation and foveated DLSS'});
    await addons.locator('summary').click();
    await addons.getByRole('button',{name:/Get OFXR Bridge/}).click();
    await page.waitForURL(/#updates\/ofxr$/);
    const ofxr=page.locator('#companion-ofxr');
    await ofxr.locator('.release-row').first().waitFor();
    assert.equal(await ofxr.locator('.release-row').count(),2);
    assert.match(await ofxr.locator('.release-row').first().innerText(),/GoTVR approved/);
    assert.match(await ofxr.locator('.release-row').last().innerText(),/Latest upstream/);
    assert.equal(await page.evaluate(()=>window.calls.some(c=>c[0]==='installCompanion')),false);
    await ofxr.locator('[data-tag="0.3.3-nightly-v994"]').click();
    await page.locator('#dialog-confirm').click();
    await page.locator('#dialog-title').filter({hasText:'OFXR Bridge installed'}).waitFor();
    await page.locator('#dialog-close').click();
    assert(await ofxr.locator('[data-tag="0.3.3-nightly-v994"]').isDisabled());
    assert(await ofxr.locator('[data-tag="v0.4.0"]').isEnabled());
    await page.locator('nav [data-page="play"]').click();
    await addons.locator('summary').click();
    await addons.getByRole('button',{name:/Get Cheeky/}).focus();
    await page.keyboard.press('Enter');
    const cheeky=page.locator('#companion-cheeky');
    await cheeky.locator('.release-row').waitFor();
    assert.equal(await cheeky.locator('.release-row').count(),1);
    assert.match(page.url(),/#updates\/cheeky$/);
    await cheeky.locator('[data-tag]').click();
    await page.locator('#dialog-confirm').click();
    await page.locator('#dialog-title').filter({hasText:'Cheeky Foveated DLSS installed'}).waitFor();
    await page.locator('#dialog-close').click();
    assert(await cheeky.locator('[data-tag]').isDisabled());
    assert.match(await cheeky.innerText(),/GoTVR patch applied/);
    assert.equal(await page.evaluate(()=>window.calls.filter(c=>c[0]==='installCompanion').length),2);
    assert.equal(await page.evaluate(()=>window.calls.some(c=>c[0]==='saveIni')),false);
    assert.deepEqual(errors,[]);
    console.log('PASS main-page keyboard and mouse navigation, two OFXR builds, one pinned Cheeky, explicit install, installed row, alternate version and patch state.');
  } catch (error) {
    if (page) console.error(await page.evaluate(()=>({
      lastCalls:window.calls?.slice(-12), page:location.hash,
      addons:document.querySelector('details.addons')?.outerHTML.slice(0,1550),
      dialogs:[...document.querySelectorAll('dialog[open]')].map(d=>d.id)
    })));
    throw error;
  } finally {await browser.close();}
}
run().catch(e=>{console.error(e);process.exitCode=1;});

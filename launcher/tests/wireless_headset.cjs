const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),vm=require('node:vm');
const ui=path.join(__dirname,'../ui');
function launcher({choice='auto', vd=true, services=['virtualdesktop'], remembered=null,
                   session=null, running=false, installed=true, preference='auto', answer, model='Meta Quest 3'}={}){
  let input={services,devices:[],lastVirtualDesktop:remembered,lastSession:session};
  const calls=[], noop=()=>{};
  const native={call:async(action,args)=>{
    if(action==='detectHeadset')return input;
    assert.equal(action,'probeHeadset');calls.push(args);
    return answer?answer():{headset:model};
  }};
  const window={GoTVRNative:native,addEventListener:noop,GOTVR_OWNER_DEFAULTS:{values:{}}};
  const sandbox=vm.createContext({window,document:{hidden:false,addEventListener:noop,querySelector:()=>({open:false,addEventListener:noop})},
    localStorage:{getItem:key=>key==='gotvr.headset'?preference:null}});
  vm.runInContext(fs.readFileSync(path.join(ui,'catalog.js'),'utf8'),sandbox);
  const app=fs.readFileSync(process.env.GOTVR_TEST_APP||path.join(ui,'app.js'),'utf8').replace(/\r\n/g,'\n');
  const i=app.indexOf('  applyConfig();\n  go();');assert.ok(i>0);
  vm.runInContext(app.slice(0,i)+
    'render=()=>{};notify=()=>{};window.test={detectNow,headsetLabel,id:()=>det?.id||"",'+
    'use:(choice,vd,running,installed=true)=>{draft.vr_runtime=choice;inst={gameRunning:running,installation:{dir:"game",modInstalled:installed}};'+
    'rtScan={runtime:{choices:{[choice]:{vdxr:vd,manifest:vd?"vd.json":"other.json"}}}};}};})();',sandbox);
  window.test.use(choice,vd,running,installed);
  return {calls,...window.test,setRaw:r=>{input=r;}};
}
async function poll(l){await l.detectNow(false);await new Promise(r=>setImmediate(r));}
(async()=>{
  const fresh=launcher();await poll(fresh);
  assert.equal(fresh.id(),'quest3','wireless Quest 3 must work with no USB device or prior GoTVR session');
  assert.equal(fresh.calls.length,1);assert.equal(fresh.calls[0].wireless,true);
  await poll(fresh);assert.equal(fresh.calls.length,1,'successful checks are cached');
  const explicit=launcher({choice:'virtualdesktop',model:'Meta Quest 3S'});await poll(explicit);assert.equal(explicit.id(),'quest3s');
  const hist=launcher({services:[],remembered:{model:'Meta Quest 3',connection:'yesterday'},
    session:{found:true,system:'Valve Index'}});await poll(hist);
  assert.equal(hist.id(),'quest3');assert.match(hist.headsetLabel(),/last connected/);
  assert.equal(hist.calls.length,0);
  const pristine=launcher({installed:false,remembered:{model:'Meta Quest 3',connection:'first'}});
  await poll(pristine);assert.match(pristine.headsetLabel(),/Quest 3.*last connected/);assert.equal(pristine.calls.length,0);
  const sleeping=launcher({answer:()=>({error:'No headset'})});await poll(sleeping);
  assert.equal(sleeping.id(),'');await poll(sleeping);assert.equal(sleeping.calls.length,1);
  for(const opt of [{vd:false},{running:true},{services:[]},{preference:'quest2'},
                    {choice:'steamvr',vd:false,services:['virtualdesktop','steamvr']},
                    {services:['virtualdesktop','steamvr']}]){
    const l=launcher(opt);await poll(l);assert.equal(l.calls.length,0);
    if(opt.preference)assert.match(l.headsetLabel(),/Quest 2.*chosen/i);
  }
  let release;const switched=launcher({answer:()=>new Promise(r=>{release=r;})});
  await poll(switched);switched.use('steamvr',false,false);release({headset:'Meta Quest 3'});await poll(switched);assert.equal(switched.id(),'');
  const reconnect=launcher();await poll(reconnect);
  reconnect.setRaw({services:['virtualdesktop'],lastVirtualDesktop:{model:'Meta Quest 3',connection:'next'}});await poll(reconnect);
  assert.equal(reconnect.calls.length,2,'a new wireless connection must refresh the model');
  console.log('PASS wireless first launch, explicit VDXR, disconnected history, retry limits, reconnect, runtime switches, running game, and manual choice');
})().catch(e=>{console.error(e);process.exitCode=1;});

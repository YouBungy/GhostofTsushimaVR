(() => {
  'use strict';
  // Winds of Tsushima launcher UI, wired to GoTVRLauncher.exe through native.js.
  // Every value shown comes from the live files it belongs to (gotvr.ini, Cheeky's and OFXR's INIs); the owner profile only when
  // gotvr.ini does not exist. Nothing is written except by Save, and Save sends only the values the player changed.
  const $ = (s, el=document) => el.querySelector(s);
  const $$ = (s, el=document) => [...el.querySelectorAll(s)];
  const esc = s => String(s ?? '').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
  const N = window.GoTVRNative;
  const schema=window.GOTVR_SETTINGS, modes=window.GOTVR_MODES, HS=window.GOTVR_HEADSETS, HS_ORDER=window.GOTVR_HEADSET_ORDER, SCHEMES=window.GOTVR_SCHEMES;
  const owner=window.GOTVR_OWNER_DEFAULTS.values;
  const MODE_KEYS=['xr','vr_same_frame','vr_afw'];
  const SETTING_FILES=['gotvr','cheeky','ofxr','ofxr-profile','ofxr-host','game'];
  const FILE_LABEL={gotvr:'gotvr.ini',cheeky:'CheekyFoveatedDLSS.ini',ofxr:'OFXR ofxr_bridge.ini','ofxr-profile':'OFXR profile','ofxr-host':'OFXR GoTVRHost profile',game:'the game\'s graphics settings'};

  let inst=null, bootError='', booting=true, busy='';
  let saved={}, draft={}, inherited=new Set(), page='play', renderedPage='', category='Picture', query='', toastTimer;
  // Detected by the launcher (never assumed): companions, OpenXR runtimes, headset, the INI files.
  let comps=null, rtScan=null, probeRes=null, probing=false, rel={}, relBusy={}, prog=null, det=null, detRaw=null;
  let iniList=null, iniId='gotvr', iniData={}, rawDraft={};
  let settingsReading=false,settingsEpoch=0;const externalChanges=new Set();
  // The launcher's own release on GitHub (update.h) and the two notices at the top of every page.
  let upd=null, updErr='', updChecking=false, updBusy=false, updProg=null, updLater=false, modLater=false, buildLater=false, gpuLater=false;
  const ofxrOn=()=>!!comps?.ofxr?.installed, cheekyOn=()=>!!comps?.cheeky?.installed;
  const RAW='All INI files';

  // ---------------------------------------------------------------- launcher-owned preferences (not any INI)
  function pref(k,def){try{return localStorage.getItem('gotvr.'+k)??def;}catch{return def;}}
  function setPref(k,v){try{localStorage.setItem('gotvr.'+k,v);}catch{}}
  const headsetChoice=()=>pref('headset','auto');
  const headsetId=()=>{const c=headsetChoice();return c!=='auto'&&HS[c]?c:(det?.id||'');};
  const headset=()=>HS[headsetId()]||null;
  const scheme=()=>SCHEMES[(headset()||HS.quest3).scheme];

  // ---------------------------------------------------------------- values from the live files
  const installed=()=>!!inst?.installation?.modInstalled;
  const lc=s=>String(s||'').toLowerCase();
  function val(file,section,key){const d=iniData[file];if(!d?.exists)return undefined;const e=d.entries.find(x=>lc(x.section)===lc(section)&&lc(x.key)===lc(key));return e?e.value:undefined;}
  const fileOk=f=>!!iniData[f]?.exists;
  function ofxrTargets(){
    const t=[];for(const f of ['ofxr','ofxr-profile'])if(fileOk(f))t.push({file:f,section:'ofxr',key:'triple_frame_gen'});
    if(fileOk('ofxr-host')){t.push({file:'ofxr-host',section:'ofxr',key:'triple_frame_gen'});
      for(const e of iniData['ofxr-host'].entries)if(lc(e.section).startsWith('route.')&&lc(e.key)==='triple_frame_gen')t.push({file:'ofxr-host',section:e.section,key:'triple_frame_gen'});}
    return t;
  }
  function readSetting(def){
    if(def.composite==='ofxr_triple'){const t=ofxrTargets()[0];return t?(val(t.file,t.section,t.key)??'0'):undefined;}
    let v=val(def.file,def.section,def.key);
    if(v===undefined&&def.file==='gotvr'&&!fileOk('gotvr'))v=owner[def.key];
    if(v===undefined&&fileOk(def.file)){inherited.add(def.id);v=def.fallback;}
    // INI enum values are case-insensitive to the mod. Match the UI's option
    // spelling without rewriting the file or disabling DLSS/FSR controls.
    if(v!==undefined&&def.options){const option=def.options.find(([x])=>lc(x)===lc(v));if(option)v=option[0];}
    return v;
  }
  function buildSaved(){
    inherited=new Set();const s={};
    for(const def of schema)s[def.id]=readSetting(def)??'';
    const g=k=>{const v=val('gotvr','gotvr',k);return v!==undefined?v:fileOk('gotvr')?'':(owner[k]??'');};
    for(const k of ['play_mode',...MODE_KEYS])s[k]=g(k);
    s.mode=Object.keys(modes).find(m=>Object.entries(modes[m].keys).every(([k,v])=>s[k]===v))||'custom';
    return s;
  }
  function applyConfig(){saved=buildSaved();draft={...saved};externalChanges.clear();}
  async function loadSettingsFiles(keepRawDraft=true){
    ++settingsEpoch;
    for(const f of SETTING_FILES){try{iniData[f]=await N.call('readIni',{id:f});}catch{iniData[f]={exists:false};}if(!keepRawDraft||!rawDraft[f])rawDraft[f]={};}
    applyConfig();
  }
  async function syncSettings(){
    if(booting||busy||settingsReading||document.hidden||!installed()||!N.available)return;
    settingsReading=true;const folder=inst.installation.dir,epoch=settingsEpoch;
    try{
      const current=await N.call('settingsSnapshot');
      if(busy||epoch!==settingsEpoch||folder!==inst?.installation?.dir||!current.files)return;
      const edits=Object.fromEntries(Object.entries(draft).filter(([k,v])=>!same(saved[k],v)));
      const protectedFiles=dirtyFiles();for(const f of Object.keys(rawDraft))if(rawChanges(f).length)protectedFiles.add(f);
      const profileChanged=inst.installation.profile&&current.profile!==inst.installation.profile;
      let changed=inst.gameRunning!==current.gameRunning;
      inst.gameRunning=current.gameRunning;
      if(profileChanged&&protectedFiles.size){externalChanges.add('gotvr');render();return;}
      inst.installation.profile=current.profile;
      for(const [f,fresh] of Object.entries(current.files)){
        const old=iniData[f];
        if(old?.exists===fresh.exists&&old?.revision===fresh.revision&&old?.path===fresh.path)continue;
        if(protectedFiles.has(f)){externalChanges.add(f);changed=true;continue;}
        iniData[f]=fresh;externalChanges.delete(f);changed=true;
      }
      if(changed){saved=buildSaved();draft={...saved,...edits};render();}
    }catch{/* A transient read error must not replace live values with defaults. */}
    finally{settingsReading=false;}
  }
  // The edits Save would write: [{file, section, key, value, id}]
  function patchList(){
    const out=[];
    for(const def of schema){
      const a=saved[def.id],b=draft[def.id];
      if(b===undefined||b===''||same(a,b))continue;
      if(def.composite==='ofxr_triple'){for(const t of ofxrTargets())if(val(t.file,t.section,t.key)!==b)out.push({...t,value:b,id:def.id});continue;}
      if(!fileOk(def.file))continue;
      out.push({file:def.file,section:def.section,key:def.key,value:b,id:def.id});
    }
    if(draft.play_mode!==saved.play_mode&&draft.play_mode)out.push({file:'gotvr',section:'gotvr',key:'play_mode',value:draft.play_mode,id:'play_mode'});
    if(draft.mode!==saved.mode&&draft.mode!=='custom')for(const [k,v] of Object.entries(modes[draft.mode].keys))if(saved[k]!==v)out.push({file:'gotvr',section:'gotvr',key:k,value:v,id:'mode'});
    return out;
  }
  const dirty=()=>patchList().length>0;
  const dirtyFiles=()=>new Set(patchList().map(p=>p.file));
  const ctx=()=>({...draft,$ofxr:ofxrOn(),$cheeky:cheekyOn()});
  const lockOf=def=>def.locked?def.locked(ctx()):'';

  // ---------------------------------------------------------------- headset-dependent choices
  function resolutionOptions(cur){
    const h=headset(),o=[['0','Use the game\'s size']];
    if(h?.panel){const base=Math.max(...h.panel),seen=new Set();
      for(const pct of [50,60,70,80,90,100,110,120,130,140,150,175,200]){let v=Math.round(base*pct/100/32)*32;if(v>4096)v=4096;if(v<512||seen.has(v))continue;seen.add(v);
        o.push([String(v),`${v} × ${v} · ${Math.round(v*100/base)}%${pct===100?' · '+h.name+' panel':''}${v===4096&&pct>100?' · the mod\'s maximum':''}`]);}}
    else for(const v of [1536,2048,2304,2560,2816,3072,3584,4096])o.push([String(v),`${v} × ${v}`]);
    if(cur&&!o.some(([v])=>v===cur)){const base=h?.panel?Math.max(...h.panel):0;o.push([cur,`${cur} × ${cur}${base&&+cur?` · ${Math.round(+cur*100/base)}%`:''} · from your INI`]);o.sort((a,b)=>+a[0]-+b[0]);}
    return o;
  }
  function refreshOptions(cur){
    const h=headset(),o=[['0','Runtime default']];
    for(const hz of (h?.hz||[72,80,90,120,144]))o.push([String(hz),`${hz} Hz`]);
    if(cur&&!o.some(([v])=>v===cur))o.push([cur,`${cur} Hz · from your INI${h?.hz?' · not a '+h.name+' rate':''}`]);
    return o;
  }
  function optionsOf(def){
    const cur=draft[def.id];
    if(def.dynamicOptions==='resolution')return resolutionOptions(cur);
    if(def.dynamicOptions==='refresh')return refreshOptions(cur);
    const o=[...(def.options||[])];if(cur&&!o.some(([v])=>same(v,cur)))o.push([cur,cur+(def.file==='game'?' · from your game settings':' · from your INI')]);return o;
  }

  // ---------------------------------------------------------------- small UI helpers
  // ---------------------------------------------------------------- hand placement per headset (owner, 16 Nov: "the default hand tracking settings should
  // change when the user changes their selected headset, but their values should be saved for each respective headset and never overwritten (unless
  // changed manually in game via hotkeys)"). gotvr.ini holds fp_hand_headset (whose values the live fp_hand_* are) and fp_hand_set_<headset> per headset.
  // Switching: the live values are stored as the old headset's, the new headset's stored values become live - or, the first time, starting values from
  // the Quest 3 calibration plus that controller's known difference (catalog.js GOTVR_HAND_DELTA). Returns '' (nothing switched), 'saved' or 'start'.
  const HAND_KEYS=window.GOTVR_HAND_KEYS, HAND_DELTA=window.GOTVR_HAND_DELTA;
  const handParse=s=>{const a=String(s??'').trim().split(/\s+/).map(Number);return a.length===6&&a.every(Number.isFinite)?a:null;};
  const handFmt=a=>a.map(x=>String(+(+x).toFixed(2))).join(' ');
  function syncHandSet(){
    if(!fileOk('gotvr')||!HAND_KEYS)return '';
    const cur=draft.fp_hand_headset||'', now=handParse(HAND_KEYS.map(k=>draft[k]).join(' '));
    // A headset you chose, or one that is proven (the runtime's own name, a device ID, GoTVR's last session), switches the hand values. A guess (a device
    // name, a streamer running, SteamVR's log) never does: the values stay with the headset they belong to.
    let id=headsetId()||'quest3'; if(headsetChoice()==='auto'&&!det?.strong)id=cur&&HS[cur]?cur:'quest3';
    if(!now||!HS[id])return '';
    if(cur===id){if(draft['fp_hand_set_'+id]!==handFmt(now))draft['fp_hand_set_'+id]=handFmt(now);return '';}   // this headset's set follows the live values (the in-headset keys change them)
    const ownerSet=handParse(HAND_KEYS.map(k=>owner[k]).join(' '))||now;
    // the first time: untouched defaults are the Quest 3 calibration; values you have changed are taken as this headset's own and kept
    const from=cur&&HS[cur]?cur:(handFmt(now)===handFmt(ownerSet)?'quest3':id);
    draft['fp_hand_set_'+from]=handFmt(now);
    let next=handParse(draft['fp_hand_set_'+id]),how='saved';
    if(!next){const base=handParse(draft.fp_hand_set_quest3)||ownerSet,d=HAND_DELTA[HS[id].scheme]||[0,0,0,0,0,0];next=base.map((v,i)=>v+d[i]);how='start';}
    HAND_KEYS.forEach((k,i)=>{draft[k]=String(+next[i].toFixed(2));});
    draft['fp_hand_set_'+id]=handFmt(next);draft.fp_hand_headset=id;
    return from===id?'':how;
  }
  const same=(a,b)=>a===b||(a!==''&&b!==''&&a!=null&&b!=null&&!isNaN(+a)&&!isNaN(+b)&&Math.abs(+a-+b)<1e-5);   // 0.550000012 (Cheeky's float) is 0.55
  const opts=(items,value)=>{const hit=items.find(([v])=>v===value)?value:(items.find(([v])=>same(v,value))||[])[0];return items.map(([v,l])=>`<option value="${esc(v)}" ${v===hit?'selected':''}>${esc(l)}</option>`).join('');};
  function sel(id,items,value,disabled=false){return `<select id="f-${id}" data-key="${id}" ${disabled?'disabled':''}>${opts(items,value)}</select>`;}
  function field(id,label,items,value,help='',disabled=false){return `<div class="field"><label for="f-${id}">${label}</label>${sel(id,items,value,disabled)}${help?`<small>${help}</small>`:''}</div>`;}
  function input(def,extraDisabled=false){
    const lock=lockOf(def),shown=lock&&def.showsWhenLocked?def.showsWhenLocked(ctx()):null,v=shown??draft[def.id]??'',dis=!!busy||!!lock||extraDisabled||(def.file&&!fileOk(def.file)&&!def.composite)||(def.composite&&!ofxrTargets().length);
    if(def.type==='select')return sel(def.id,optionsOf(def),v,dis);
    if(def.type==='display')return `<span class="num"><input type="text" id="f-${def.id}" value="${esc(shownValue(def,v))}" disabled></span>`;   // shown only, never written
    if(def.type==='toggle')return `<input type="checkbox" id="f-${def.id}" data-key="${def.id}" ${v==='1'?'checked':''} ${dis?'disabled':''}>`;
    if(def.type==='number')return `<span class="num"><input type="number" id="f-${def.id}" data-key="${def.id}" value="${esc(v)}" ${def.min!==undefined?`min="${def.min}"`:''} ${def.max!==undefined?`max="${def.max}"`:''} step="${def.step||'any'}" ${dis?'disabled':''}>${def.unit?`<em>${esc(def.unit)}</em>`:''}</span>`;
    return `<input type="text" id="f-${def.id}" data-key="${def.id}" value="${esc(v)}" ${dis?'disabled':''} spellcheck="false">`;
  }
  const def=id=>schema.find(s=>s.id===id);
  // the game keeps some settings as a float's bits in a REG_DWORD (motion blur, film grain): shown as a percentage
  function shownValue(d,v){if(v===''||v===undefined)return 'not set';const n=+v>>>0;if(n===0)return 'Off (0%)';const dv=new DataView(new ArrayBuffer(4));dv.setUint32(0,n);const f=dv.getFloat32(0);return Number.isFinite(f)&&f>0&&f<=10?`${Math.round(f*100)}%`:String(v);}
  function notify(text){$('#toast').textContent=text;$('#toast').classList.add('visible');clearTimeout(toastTimer);toastTimer=setTimeout(()=>$('#toast').classList.remove('visible'),5000);}
  function modal(title,body,confirmLabel,action){$('#dialog-body').innerHTML=`<h2 id="dialog-title">${title}</h2>${body}`;const b=$('#dialog-confirm');b.hidden=!confirmLabel;b.textContent=confirmLabel||'';b.onclick=()=>{$('#dialog').close();action?.();};$('#dialog').showModal();}
  function failModal(title,e){modal(esc(title),`<p>${esc(e?.message||String(e))}</p>`);}
  $('#dialog-close').onclick=()=>$('#dialog').close();
  $('#appearance').onclick=()=>{const mono=document.body.classList.toggle('mono');$('#appearance').textContent=mono?'◐   Restore color':'◐   Ink cinema';};
  const header=(kicker,title,desc)=>`<div class="page-header"><div class="eyebrow">${kicker}</div><h1>${title}</h1><p>${desc}</p></div>`;
  const shortPath=p=>{p=String(p||'');return p.length>46?'…'+p.slice(-45):p;};
  const kb=n=>n>=1048576?(n/1048576).toFixed(1)+' MB':Math.max(1,Math.round(n/1024))+' KB';
  const modeItems=()=>{const m=Object.entries(modes).map(([k,v])=>[k,v.label]);if(saved.mode==='custom')m.push(['custom',`Custom · xr=${saved.xr||'?'} same_frame=${saved.vr_same_frame||'?'} afw=${saved.vr_afw||'?'}`]);return m;};
  async function withBusy(label,fn){++settingsEpoch;busy=label;render();try{return await fn();}finally{busy='';render();}}

  // ---------------------------------------------------------------- services
  async function refresh(){inst=await N.call('inspect');if(installed())await loadSettingsFiles();}
  async function loadDetections(){
    if(!installed())return;
    try{comps=await N.call('companions');}catch{}
    try{rtScan=await N.call('scanRuntime');}catch{}
    await detectNow(false);
    render();
  }
  const PROFILES={'/interaction_profiles/oculus/touch_controller':['Touch controllers','quest3'],'/interaction_profiles/meta/touch_controller_plus':['Touch Plus controllers','quest3'],'/interaction_profiles/facebook/touch_controller_pro':['Touch Pro controllers','quest3'],'/interaction_profiles/valve/index_controller':['Index controllers','index'],'/interaction_profiles/valve/frame_controller_valve':['Steam Frame controllers','frame'],'/interaction_profiles/htc/vive_controller':['Vive wands',''],'/interaction_profiles/microsoft/motion_controller':['Windows Mixed Reality controllers',''],'/interaction_profiles/khr/simple_controller':['Simple controller',''],'/interaction_profiles/bytedance/pico4_controller':['Pico 4 controllers',''],'/interaction_profiles/hp/mixed_reality_controller':['HP Reverb G2 controllers','']};
  const profileName=p=>p?(PROFILES[p]?.[0]||p):'controllers not reported';
  const nameToId=window.GOTVR_HEADSET_FROM_NAME;
  // Which headset is this? Proof outranks a name, and a name outranks a guess:
  //  1. the explicit headset check (the runtime itself names the system);
  //  2. a connected device whose vendor ID proves the maker (Meta 2833 / Valve 28DE / Sony 054C + a PS VR2 name);
  //  3. what GoTVRHost reported last session (the runtime's own system name, or the controller profile);
  //  4. a connected device known by name only;
  //  5. Virtual Desktop's streamer running (it streams Meta headsets; a Quest 3 over Wi-Fi shows no USB device at all);
  //  6. SteamVR running and its log naming a headset recently.
  // A PS VR2 is never concluded from a name alone (its USB name shares Sony's vendor ID with the DualSense, and "vr2" matched other
  // peripherals): it needs the Sony vendor ID with the PS VR2 name, the runtime's own word, or GoTVRHost's last session.
  const VENDOR_OF={quest3:'meta',quest3s:'meta',index:'valve',frame:'valve',psvr2:'sony'};
  function decide(raw){
    if(probeRes?.headset){const id=nameToId(probeRes.headset);if(id)return {id,strong:true,evidence:`headset check: ${probeRes.headset}`};}
    const devs=raw?.devices||[];
    for(const d of devs){const id=nameToId(d.name);if(id&&d.vendor&&VENDOR_OF[id]===d.vendor)return {id,strong:true,evidence:`connected: ${d.name}`};}
    if(devs.some(d=>d.vendor==='meta'||/vid_2833/i.test(d.hardwareId)))return {id:'quest3',strong:true,evidence:'a Meta headset is connected (model not reported; Quest 3 assumed)'};
    const ls=raw?.lastSession;
    if(ls?.found&&ls.system){const id=nameToId(ls.system);if(id)return {id,strong:true,evidence:`last GoTVR session: ${ls.system}`};}
    if(ls?.found&&PROFILES[ls.leftProfile]?.[1])return {id:PROFILES[ls.leftProfile][1],strong:true,evidence:`last GoTVR session: ${profileName(ls.leftProfile)}`};
    for(const d of devs){const id=nameToId(d.name);if(id&&id!=='psvr2')return {id,evidence:`connected (by name): ${d.name}`};}
    if((raw?.services||[]).includes('virtualdesktop'))return {id:'quest3',evidence:'Virtual Desktop streamer running (a Meta headset over Wi-Fi; Quest 3 assumed)'};
    if((raw?.services||[]).includes('steamvr')&&raw?.steamvrLog?.model&&(raw.steamvrLog.ageSec==null||raw.steamvrLog.ageSec<3600)){const id=nameToId(raw.steamvrLog.model);if(id)return {id,evidence:`SteamVR (running) reports ${raw.steamvrLog.model}`};}
    return null;
  }
  async function detectNow(announce){
    try{detRaw=await N.call('detectHeadset');}catch{return;}
    const d=decide(detRaw),changed=(d?.id||'')!==(det?.id||'');det=d;
    if(changed&&announce&&headsetChoice()==='auto'){
      notify(d?`${HS[d.id].name} detected: controls and resolution steps now follow it.`:'No headset detected.');
      if(!(page==='settings'&&category===RAW)&&!$('#dialog').open)render();
    }
  }
  function runtimeLabel(){const c=rtScan?.runtime?.choices?.[draft.vr_runtime||'auto'];return !rtScan?'checking…':c?.present?(c.name||'found'):'not installed';}
  function headsetLabel(){const h=headset();if(!h)return detRaw?'not detected':'checking…';return h.name+(headsetChoice()==='auto'?' (detected)':' (chosen)');}
  async function rescan(){try{rtScan=await N.call('scanRuntime');comps=await N.call('companions');await detectNow(false);render();notify('Runtimes, headset and companions checked again.');}catch(e){failModal('Scan failed',e);}}
  async function probeHeadset(){
    probing=true;render();
    try{probeRes=await N.call('probeHeadset',{runtime:draft.vr_runtime||'auto'});}
    catch(e){probeRes={error:e.message};}
    probing=false;det=decide(detRaw);render();
    notify(probeRes.headset?`Headset found: ${probeRes.headset}.`:'No headset reported: '+(probeRes.error||'unknown reason'));
  }
  function headsetPanel(){
    const devs=detRaw?.devices||[],svc=detRaw?.services||[];
    return `<section class="report-files runtime-panel"><div class="section-heading"><h3>Headset</h3><button data-action="rescan">Scan again</button></div>
      <dl class="facts"><dt>Using</dt><dd>${esc(headsetLabel())}</dd><dt>Why</dt><dd>${esc(headsetChoice()==='auto'?(det?.evidence||'nothing detected yet'):'chosen by you on the Play page')}</dd>
      <dt>VR devices Windows sees</dt><dd>${devs.length?devs.map(d=>esc(d.name)).join('<br>'):'none'}</dd><dt>VR software running</dt><dd>${svc.length?svc.map(esc).join(', '):'none'}</dd></dl>
      <p class="report-help">Checked every few seconds while the launcher is open: plug in or wake a headset and the controller guide and resolution steps follow it.</p></section>`;
  }
  function runtimePanel(){
    if(!rtScan)return '<p class="note">Looking for OpenXR runtimes…</p>';
    const r=rtScan.runtime,ls=rtScan.lastSession,ch=r.choices;
    const row=(k,label)=>{const c=ch[k]||{};return `<div class="report-file"><span>${label}${k===(draft.vr_runtime||'auto')?' <span class="badge">SELECTED FOR GOTVR</span>':''}<small class="path">${esc(c.manifest||'no manifest path')}</small></span><span class="file-state ${c.present?'ok-text':'bad-text'}">${c.present?esc(c.name||'Installed'):'Not found'}</span></div>`;};
    const layers=(r.implicitLayers||[]).filter(l=>l.present&&!l.disabled);
    return `<section class="report-files runtime-panel"><div class="section-heading"><h3>VR runtime and headset</h3><button data-action="rescan">Scan again</button></div>
      <dl class="facts"><dt>Windows OpenXR runtime</dt><dd>${r.active.present?esc(r.active.name||r.active.manifest):'none set'}</dd>
      <dt>Last GoTVR session</dt><dd>${ls?.found?`${esc(ls.system||'headset not reported')} · ${esc(ls.runtime||'runtime not reported')} · ${esc(profileName(ls.leftProfile))}<br><small>${esc(ls.modified)} · ${esc(ls.host)}</small>`:'GoTVRHost has not run yet'}</dd>
      <dt>Headset check</dt><dd>${probing?'Asking the runtime…':probeRes?(probeRes.error?`<span class="bad-text">${esc(probeRes.error)}</span>`:`${esc(probeRes.headset)} · ${esc(probeRes.runtime||'')} ${esc(probeRes.runtimeVersion||'')}${probeRes.maxWidth?` · up to ${probeRes.maxWidth}×${probeRes.maxHeight} per eye`:''}`):'Not run yet'}</dd></dl>
      ${row('auto','System default')}${row('steamvr','SteamVR')}${row('virtualdesktop','Virtual Desktop (VDXR)')}${row('oculus','Meta / Oculus')}${(draft.vr_runtime==='custom')?row('custom','Custom manifest'):''}
      <div class="setup-actions"><button data-action="probe" ${probing||inst?.gameRunning?'disabled':''}>${probing?'Asking the runtime…':'Check headset now'}</button></div>
      <p class="report-help">Asks the runtime selected for GoTVR which headset is connected, from a separate process: no game, no picture. SteamVR may start when asked.</p>
      ${layers.length?`<div class="section-heading" style="margin-top:18px"><h3>OpenXR layers every VR app loads</h3></div>${layers.map(l=>`<div class="report-file"><span>${esc(l.name||'unnamed layer')}<small class="path">${esc(l.manifest)}</small></span><span class="file-state">${esc(l.scope)}</span></div>`).join('')}<p class="report-help">GoTVRHost switches OFXR's own global layer off for itself and loads its private copy in GoTVR\\OFXR instead.</p>`:''}</section>`;
  }

  // ---------------------------------------------------------------- companions from their GitHub releases
  window.addEventListener('gotvr-progress',e=>{prog=e.detail;const el=$('#companion-progress-'+prog.package);if(el)el.innerHTML=progressHtml();});
  function progressHtml(){if(!prog)return '';const pct=prog.total?Math.min(100,Math.round(prog.got*100/prog.total)):0;const label={download:'Downloading',verify:'Checking the SHA-256 checksum',unpack:'Unpacking',install:'Installing'}[prog.phase]||prog.phase;return `<p class="busy-line">${label}${prog.phase==='download'&&prog.total?` · ${kb(prog.got)} of ${kb(prog.total)}`:''}</p><div class="progress-track"><span style="width:${prog.phase==='download'?pct:100}%"></span></div>`;}
  const COMP={ofxr:{name:'OFXR Bridge',what:'Frame generation inside GoTVRHost (vr_frame_generation). Works only in native same-frame stereo.',ini:'ofxr'},cheeky:{name:'Cheeky Foveated DLSS',what:'Foveated DLSS super resolution in the game (foveated_dlss). Needs DLSS.',ini:'cheeky',pin:'v0.6.3',pinWhy:'Pinned to v0.6.3, the version the patch for GoT is built on. Newer Cheeky releases are not offered until GoTVR is updated for them.'}};
  function companionState(id){const c=comps?.[id];if(!comps)return 'CHECKING';if(!c?.installed)return 'NOT INSTALLED';return 'INSTALLED'+(c.version?' · '+c.version:'');}
  function companionCard(id){
    const c=comps?.[id],m=COMP[id],r=rel[id];
    const facts=!c?'':id==='ofxr'?`${c.filesPresent} of ${c.filesExpected} runtime files in GoTVR\\OFXR${c.settings?' · ofxr_bridge.ini present':''}`:c.installed?`${c.gotvrNativeBuild?'GoTVR build: the sharp region follows each eye in AFW, native stereo and alternate-eye. ':c.gotvrAfwBuild?'Older GoTVR build: foveated DLSS does not run with it (every frame falls back to full DLSS) and it knows AFW only - update the patch. ':''}${c.loader?'Loader in the game folder: '+c.loader+'. ':'Started by GoTVR (no loader). '}${c.version?'Version '+c.version+' '+c.versionSource+'.':''}`:'';
    const list=!r?'':r.releases.length?r.releases.map((x,i)=>`<div class="release-row"><div><b>${esc(x.title||x.tag)}</b> <span class="badge">${esc(x.tag)}</span>${x.prerelease?' <span class="badge">PRE-RELEASE</span>':''}${id==='ofxr'&&x.tag==='0.3.3-nightly-v994'?' <span class="badge">GOTVR CHECKED</span>':''}<small>${esc((x.published||'').slice(0,10))} · ${esc(x.asset.name)} · ${kb(x.asset.size)}${x.asset.sha256?'':' · no checksum published, cannot install'}</small>${x.notes?`<details><summary>Release notes</summary><pre class="notes">${esc(x.notes)}</pre></details>`:''}</div><button ${i===0?'class="primary"':''} data-action="comp-install" data-id="${id}" data-tag="${esc(x.tag)}" ${prog||!x.asset.sha256||inst?.gameRunning?'disabled':''}>${c?.installed?'Install this version':'Install'}</button></div>`).join(''):`<p class="report-help">${r.pinned?`The pinned release ${esc(r.pinned)} on github.com/${esc(r.repo)} has no Standalone ZIP.`:`No Windows archive for GoTVR was found in the latest releases of github.com/${esc(r.repo)}.`}</p>`;
    return `<section class="update-card companion"><span class="badge">${esc(companionState(id))}</span><h2>${m.name}</h2><p>${m.what}</p>${m.pinWhy?`<p class="report-help">${esc(m.pinWhy)}</p>`:''}${facts?`<p class="report-help">${esc(facts)}</p>`:''}
      <div class="update-actions"><button data-action="comp-check" data-id="${id}" ${relBusy[id]?'disabled':''}>${relBusy[id]?'Asking GitHub…':m.pin?`Get ${m.pin} from GitHub`:'Check GitHub releases'}</button><button data-action="comp-restore" data-id="${id}" ${prog?'disabled':''}>Restore previous files</button>${id==='cheeky'?`<button data-action="cheeky-patch" ${!c?.installed||c?.gotvrNativeBuild||prog||inst?.gameRunning?'disabled':''} ${c?.gotvrNativeBuild?'title="Already patched for GoT: the sharp region follows each eye in every rendering mode."':''}>${c?.gotvrNativeBuild?'Patched for GoT':c?.gotvrAfwBuild?'Update the patch for GoT':'Patch for GoT'}</button><button data-action="cheeky-setup">Run Cheeky OpenXR setup</button>`:''}<button data-action="ini-open" data-file="${m.ini}" ${c?.installed?'':'disabled'}>Edit its INI</button></div>
      <div id="companion-progress-${id}">${prog?.package===id?progressHtml():''}</div>${list}</section>`;
  }
  async function compCheck(id){relBusy[id]=true;render();try{rel[id]=await N.call('companionReleases',{id});}catch(e){failModal('GitHub not reached',e);}relBusy[id]=false;render();}
  async function compInstall(id,tag,confirmed){
    const r=rel[id]?.releases.find(x=>x.tag===tag),c=comps?.[id];if(!r)return;
    if(!confirmed){
      const warn=id==='cheeky'&&c?.gotvrAfwBuild?'<p class="note">Your installed Cheeky runtime is the GoTVR build. It lets GoTVR tell Cheeky each eye\'s projection, in AFW and in native stereo; the GitHub release does not include it. GoTVR keeps working without it, but Cheeky\'s sharp region then sits on the image centre instead of where each eye looks straight ahead. <b>Restore previous files</b> puts the current build back.</p>':'';
      const where=id==='ofxr'?'The runtime DLLs from the release\'s ofxr folder go into GoTVR\\OFXR, and GoTVR\'s private layer manifest is updated to this version. ofxr_bridge.ini and the profiles are kept. Nothing is registered system-wide and the OFXR tray is not installed.':'The CheekyFoveatedDLSS folder in the game folder is updated. CheekyFoveatedDLSS.ini and its Vulkan folder are kept. An existing Cheeky loader (dxgi.dll) is updated; no loader is added and another mod\'s loader is never touched.';
      modal(`Install ${esc(r.title||tag)}?`,`<dl class="facts"><dt>Source</dt><dd>github.com/${esc(rel[id].repo)} · ${esc(tag)}</dd><dt>File</dt><dd>${esc(r.asset.name)} · ${kb(r.asset.size)}</dd><dt>SHA-256</dt><dd>${esc(r.asset.sha256)}</dd></dl><p>${where}</p><p>The download must match GitHub's published SHA-256. Every file it replaces is copied to GoTVR\\backups first. Your gotvr.ini is not changed. OFXR v994 has passed the native-stereo integration check for this build. Cheeky stays pinned to 0.6.3. Other OFXR versions remain available; headset results can differ.</p>${warn}`,'Download and install',()=>compInstall(id,tag,true));
      return;
    }
    prog={package:id,phase:'download',got:0,total:r.asset.size};render();
    try{
      const res=await N.call('installCompanion',{id,tag,confirmReplaceGotvrBuild:!!c?.gotvrAfwBuild});
      prog=null;comps=await N.call('companions');iniList=null;await loadSettingsFiles();render();
      modal(`${esc(r.title||tag)} installed`,`<dl class="facts"><dt>Written</dt><dd>${res.written.length} file${res.written.length===1?'':'s'}</dd><dt>Already identical</dt><dd>${res.unchanged.length}</dd>${res.backupDir?`<dt>Backups</dt><dd>${esc(res.backupDir)}</dd>`:''}</dl>${res.notes.length?`<ul class="plain">${res.notes.map(n=>`<li>${esc(n)}</li>`).join('')}</ul>`:''}${res.cheekySetupReady?'<p>Cheeky needs its OpenXR layer for stereo alignment. Use <b>Run Cheeky OpenXR setup</b> on its card (Windows asks for permission).</p>':''}`);
    }catch(e){prog=null;render();failModal('Not installed',e);}
  }
  function compRestore(id){modal('Restore previous files?',`<p>Puts back the ${esc(COMP[id].name)} files from the most recent launcher backup in GoTVR\\backups. The files being replaced are backed up again first. Settings files are not touched.</p>`,'Restore',async()=>{try{const r=await N.call('restoreCompanion',{id});comps=await N.call('companions');render();modal('Restored',`<p>${r.written.length} file${r.written.length===1?'':'s'} restored from</p><p class="path">${esc(r.restoredFrom)}</p>`);}catch(e){failModal('Not restored',e);}});}
  // Patches the installed Cheeky v0.6.3 (or an older GoTVR build of it) with GoTVR's extension for AFW and native stereo.
  function cheekyPatch(){modal('Patch Cheeky for GoT?','<p>Patches the installed Cheeky Foveated DLSS v0.6.3 with GoTVR\'s extension, so Cheeky\'s sharp region sits where each eye looks straight ahead - in AFW and in native stereo. An older GoTVR build of it (AFW only) is updated the same way. Files it replaces are copied to GoTVR\\backups first; <b>Restore previous files</b> puts them back.</p>','Patch Cheeky',async()=>{try{const r=await N.call('patchCheeky');if(r?.state)comps={...comps,cheeky:r.state};render();notify('Cheeky patched for GoT.');}catch(e){failModal('Cheeky not patched',e);}});}
  function cheekySetup(){modal('Run Cheeky OpenXR setup?','<p>Runs CheekyOpenXRSetup.exe from the Cheeky release this launcher downloaded and verified. It installs Cheeky\'s shared OpenXR layer for all OpenXR games, which Cheeky needs for stereo alignment and eye calibration. Windows will ask for permission.</p>','Run setup',async()=>{try{await N.call('runCheekySetup');notify('Cheeky\'s OpenXR setup was started.');}catch(e){failModal('Setup not started',e);}});}

  // ---------------------------------------------------------------- every INI file, every key
  const CAL=/^(grip_base_|fp_hand_|cbt_rec_)/i;
  const rawKey=e=>e.section+'::'+e.key;
  async function loadIniList(){iniList=await N.call('listIni');if(!iniList.find(f=>f.id===iniId&&f.exists))iniId=(iniList.find(f=>f.exists)||{}).id||'gotvr';}
  async function loadIni(id,keepDraft){iniData[id]=await N.call('readIni',{id});if(!keepDraft||!rawDraft[id])rawDraft[id]={};}
  async function openRaw(id){try{if(!iniList)await loadIniList();if(id)iniId=id;if(!iniData[iniId])await loadIni(iniId);}catch(e){failModal('Could not read the INI files',e);}render();}
  function rawChanges(id){const d=rawDraft[id]||{},data=iniData[id];if(!data?.entries)return[];return data.entries.filter(e=>rawKey(e)in d&&d[rawKey(e)]!==e.value).map(e=>({section:e.section,key:e.key,value:d[rawKey(e)]}));}
  function iniEditor(){
    if(!iniList)return '<p class="busy-line">Reading the INI files…</p>';
    const files=iniList.filter(f=>f.exists),data=iniData[iniId];
    const tabs=`<div class="tabs file-tabs" aria-label="INI files">${files.map(f=>`<button data-ini="${f.id}" aria-pressed="${f.id===iniId}">${esc(f.label)}${rawChanges(f.id).length?' ●':''}</button>`).join('')}</div>`;
    if(!data)return tabs+'<p class="busy-line">Reading…</p>';
    if(!data.exists)return tabs+`<p class="note">${esc(data.path)} does not exist.</p>`;
    const q=query.toLowerCase(),d=rawDraft[iniId]||{};
    const groups=[];let g=null;
    for(const e of data.entries){
      const v=rawKey(e)in d?d[rawKey(e)]:e.value;
      if(q&&!`${e.key} ${v} ${e.comment} ${e.topic} ${e.section}`.toLowerCase().includes(q))continue;
      const t=`[${e.section}]${e.topic?' · '+e.topic:''}`;
      if(!g||g.t!==t){g={t,rows:[]};groups.push(g);}g.rows.push(e);
    }
    const row=e=>{const k=rawKey(e),v=k in d?d[k]:e.value,changed=k in d&&d[k]!==e.value,dup=e.count>1;
      return `<div class="ini-row${changed?' changed':''}"><div><label class="ini-key" for="ini-${esc(k)}">${esc(e.key)}</label>${e.comment?`<p class="ini-help">${esc(e.comment)}</p>`:''}${dup?`<p class="bad-text ini-help">Listed ${e.count} times in [${esc(e.section)}]; the first is used. Remove the extra lines by hand to edit it here.</p>`:''}${CAL.test(e.key)?'<span class="key">saved calibration / recording · change with care</span>':''}</div><input type="text" class="ini-input" id="ini-${esc(k)}" data-ini-key="${esc(k)}" value="${esc(v)}" spellcheck="false" autocomplete="off" ${dup?'disabled':''}></div>`;};
    const body=groups.length?groups.map((gr,i)=>`<details class="ini-group" ${q||groups.length<4||i===0?'open':''}><summary>${esc(gr.t)} <small>${gr.rows.length} key${gr.rows.length===1?'':'s'}</small></summary>${gr.rows.map(row).join('')}</details>`).join(''):'<p class="empty">No matching keys.</p>';
    return `${tabs}<p class="note"><span class="path">${esc(data.path)}</span><br>Every key in this file with the comment written above it, grouped by the file's own headings. Saving changes only the values you edit: comments, order and every other line stay exactly as they are, and the previous file is kept as a .bak beside it.</p>${body}${iniSavebar()}`;
  }
  function iniSavebar(){const n=rawChanges(iniId).length,block=dirtyFiles().has(iniId),label=(iniList?.find(f=>f.id===iniId)||{}).label||'';return `<div class="savebar" id="ini-savebar"><p><strong>${n?`${n} unsaved change${n>1?'s':''} · ${esc(label)}`:'No changes'}</strong>${block?'Save or discard the settings changed on the other tabs first.':busy?esc(busy):'Changes apply on next launch.'}</p><button data-action="ini-discard" ${!n?'disabled':''}>Discard</button><button data-action="ini-review" ${!n?'disabled':''}>Review</button><button class="primary" data-action="ini-save" ${!n||block||busy?'disabled':''}>Save file</button></div>`;}
  async function iniSave(){
    const ch=rawChanges(iniId),bad=ch.find(c=>/[^\x20-\x7e]/.test(c.value)||/^\s|\s$/.test(c.value));
    if(bad){modal('Value not accepted',`<p>${esc(bad.key)}: values must be plain ASCII text without spaces at the start or end.</p>`);return;}
    try{
      const r=await withBusy('Saving…',()=>N.call('saveIni',{id:iniId,changes:ch,revision:iniData[iniId].revision}));
      iniData[iniId]=r.file;rawDraft[iniId]={};
      if(SETTING_FILES.includes(iniId))applyConfig();
      render();notify(`Saved ${ch.length} value${ch.length>1?'s':''}. The previous file was kept as a backup beside it.`);
    }catch(e){if(e.code==='changed')modal('File changed',`<p>${esc(e.message)}</p><p>Reloading discards the unsaved values for this file.</p>`,'Reload the file',async()=>{await loadIni(iniId);render();});else failModal('Not saved',e);}
  }
  async function save(){
    if(!fileOk('gotvr')){modal('No settings file','<p>GoTVR\\gotvr.ini was not found, so there is nothing to save into. It is created when GoTVR is installed.</p>');return false;}
    if(draft.vr_runtime==='custom'&&!String(draft.xr_runtime_json||'').trim()){modal('Choose a runtime manifest','<p>Custom runtime needs a JSON manifest path. Add it under Settings → System, or choose System default.</p>');return false;}
    const bad=patchList().find(p=>/[^\x20-\x7e]/.test(p.value)||/^\s|\s$/.test(p.value));
    if(bad){modal('Value not accepted',`<p>${esc(bad.key)}: values must be plain text without spaces at the start or end.</p>`);return false;}
    for(const p of patchList()){const d=def(p.id);if(d?.type==='number'&&(isNaN(+p.value)||(d.min!==undefined&&+p.value<d.min)||(d.max!==undefined&&+p.value>d.max))){modal('Value out of range',`<p>${esc(d.label)} must be a number from ${d.min} to ${d.max}.</p>`);return false;}}
    const byFile={};for(const p of patchList())(byFile[p.file]??=[]).push({section:p.section,key:p.key,value:p.value});
    const blocked=Object.keys(byFile).find(f=>rawChanges(f).length);
    if(blocked){modal('Unsaved edits in All INI files',`<p>${esc(FILE_LABEL[blocked])} also has unsaved edits under Settings → All INI files. Save or discard those first.</p>`);return false;}
    const done=[];
    try{
      // A saved DLSS/FSR choice also updates its native startup values. Save
      // ordinary game graphics first so their revision is not made stale by it.
      await withBusy('Saving…',async()=>{for(const f of Object.keys(byFile).sort((a,b)=>a==='game'?-1:b==='game'?1:0)){
        await N.call('saveIni',{id:f,changes:byFile[f],revision:iniData[f].revision});done.push(f);
      }await loadSettingsFiles();});render();
      const n=Object.values(byFile).reduce((a,c)=>a+c.length,0);
      notify(`Saved ${n} value${n>1?'s':''} to ${done.map(f=>FILE_LABEL[f]).join(', ')}. ${done.includes('game')?'The previous game graphics values were backed up in %LOCALAPPDATA%\\GoTVR\\Launcher\\backups. ':''}${done.some(f=>f!=='game')?'Each previous INI was kept as a backup beside it.':''}`);
      return true;
    }catch(e){
      const savedNote=done.length?`<p>Already saved: ${done.map(f=>esc(FILE_LABEL[f])).join(', ')}.</p>`:'';
      if(e.code==='changed')modal('A settings file changed',`<p>${esc(e.message)}</p>${savedNote}<p>Reload to see the files as they are now. Your other unsaved changes in this window will be discarded.</p>`,'Reload the files',async()=>{try{await loadSettingsFiles(false);render();notify('Settings reloaded.');}catch(err){failModal('Could not reload',err);}});
      else {modal('Settings not saved',`<p>${esc(e.message)}</p>${savedNote}`);if(done.length){await loadSettingsFiles();render();}}
      return false;
    }
  }
  // AFW does its own frame warping, so the runtime's reprojection must be off or the two warps fight (double images, wobble).
  // None of these can be switched from here: Virtual Desktop's SSW is a setting in the headset app, Meta's ASW lives in the
  // Meta runtime, SteamVR's Motion Smoothing and Pimax's Smart Smoothing in their own settings, so the launcher warns instead.
  const afwOn=()=>draft.mode==='afw'||(draft.mode==='custom'&&draft.vr_afw==='1');
  let sswAcked=false;
  const SSW_BODY=`<p>AFW warps frames itself. Turn off your runtime's own reprojection before playing, or the two warps fight (double images, wobble):</p>
    <ul><li><b>Virtual Desktop</b>: in the headset app, Streaming tab → Synchronous Spacewarp → <b>Disabled</b>.</li>
    <li><b>Meta Quest Link / Air Link</b>: Asynchronous Spacewarp (ASW) → <b>Disabled</b> in the Oculus Debug Tool (it resets when the Meta runtime restarts).</li>
    <li><b>SteamVR</b> (Index, Steam Frame, PS VR2, Pimax through SteamVR): Settings → Video → <b>Motion Smoothing off</b>, globally or for Ghost of Tsushima.</li>
    <li><b>Pimax Play</b>: <b>Smart Smoothing off</b>.</li></ul>
    <p>The launcher cannot change these for you.</p>`;
  function sswWarning(then){modal('Turn off SSW / ASW / Motion Smoothing',SSW_BODY,then?'They are off · launch':'',()=>{sswAcked=true;then?.();});}
  async function launch(){
    if(afwOn()&&!sswAcked){sswWarning(launch);return;}
    syncHandSet();   // the hand values of the headset in use (a detected headset can differ from last time)
    if(dirty()&&!(await save()))return;
    try{const sv=(draft.vr_runtime||'')==='steamvr';const r=await withBusy(sv?'Starting SteamVR if it is not running, then asking Steam…':'Asking Steam…',()=>N.call('launch'));
      notify((r&&r.steamvr==='started'?'SteamVR was started first. ':r&&r.steamvr==='timeout'?'SteamVR was asked to start but was not seen running yet. ':r&&r.steamvr==='failed'?'SteamVR could not be started from here. ':'')+'Launch requested through Steam. GoTVR starts with the game.');}
    catch(e){failModal('Could not launch',e);}
  }

  // ---------------------------------------------------------------- the launcher's own updates
  const modBehind=()=>{const i=inst?.installation;return !!(i?.modInstalled&&!i.matchesPackage&&inst?.payload?.complete);};
  // A test build of the mod reads GoTVR-vr-test and nothing else; the native side then loads and saves every settings file there (profile.h).
  const testBuild=()=>!!inst?.installation?.testBuild;
  // The mod only switches on for the game build it was made for; with another version the game starts flat (the mod's log says UNSUPPORTED BUILD).
  const otherGameBuild=()=>inst?.installation?.gameBuild==='other';
  // DLSS (and DLSS frame generation) only run on NVIDIA RTX cards, and GoTVR's starting settings use DLSS.
  const noDlssGpu=()=>!!(inst?.gpu?.known&&!inst.gpu.dlss&&draft&&(draft.vr_aa||'').toUpperCase()==='DLSS'&&(draft.play_mode||'')!=='flat');
  const profileDir=()=>inst?.installation?.profile||'GoTVR';
  const relName=x=>x?.tag?esc(x.tag)+(x.commit?' · '+esc(x.commit.slice(0,7)):''):'';
  async function checkUpdate(manual){
    if(!N.available||updChecking)return;
    updChecking=true;if(manual)render();
    try{upd=await N.call('checkUpdate');updErr='';if(manual){updLater=false;if(!upd.updateAvailable)notify(upd.releaseOlder?'This launcher is newer than the newest release on GitHub.':'This launcher is the newest release.');}}
    catch(e){updErr=e.message;if(manual)notify(e.message);}
    updChecking=false;render();
  }
  window.addEventListener('gotvr-update-progress',e=>{updProg=e.detail;$$('.upd-progress').forEach(el=>{el.innerHTML=updProgressHtml();});});
  function updProgressHtml(){if(!updProg)return updBusy?'<p class="busy-line">Asking GitHub…</p>':'';const pct=updProg.total?Math.min(100,Math.round(updProg.got*100/updProg.total)):0;const label={download:'Downloading the new launcher',verify:'Checking its SHA-256 checksum',install:'Putting it in place'}[updProg.phase]||updProg.phase;return `<p class="busy-line">${esc(label)}${updProg.phase==='download'?` · ${pct}% of ${kb(updProg.total)}`:''}…</p>`;}
  function applyUpdate(){
    if(updBusy||!upd?.canUpdate)return;
    if(dirty()||Object.keys(iniData).some(id=>rawChanges(id).length)){modal('Save your settings first','<p>You have settings changes that are not saved. Save or discard them, then update: the launcher restarts when the update is in place.</p>');return;}
    modal('Update the launcher?',`<p>Downloads GoTVRLauncher.exe <b>${relName(upd.latest)}</b> (${kb(upd.latest.size)}) from the GoTVR releases on GitHub, checks it against the release's SHA-256 checksum, puts it in this launcher's place and restarts.</p><p>Your game folder and settings are not touched. After the restart the launcher offers the new mod files.</p>`,'Update and restart',async()=>{
      updBusy=true;updProg=null;render();
      try{await N.call('applyUpdate');notify('Updated. Restarting…');}
      catch(e){updBusy=false;updProg=null;render();failModal('Launcher not updated',e);}
    });
  }
  function notices(){
    if(booting)return '';
    let h='';
    if(externalChanges.size)h+=`<div class="report-status notice-bar"><div><h2>Saved settings changed</h2><p>${[...externalChanges].map(f=>esc(FILE_LABEL[f]||f)).join(', ')} changed outside the launcher. Your unsaved edits are still here.</p><button data-action="settings-reload">Reload saved settings</button></div></div>`;
    if(otherGameBuild()&&!buildLater)h+=`<div class="report-status notice-bar"><span class="report-symbol" aria-hidden="true">!</span><div><h2>This version of the game is not the one GoTVR supports</h2><p>GoTVR switches on only for the game build it was made for. The GhostOfTsushima.exe in your game folder is a different version, so the mod stays off: the game starts on your monitor with nothing in the headset, and its log says UNSUPPORTED BUILD. Check Updates for a GoTVR release made for your version of the game.</p><div class="setup-actions"><button data-action="build-later">OK</button></div></div></div>`;
    if(installed()&&noDlssGpu()&&!gpuLater)h+=`<div class="report-status notice-bar"><span class="report-symbol" aria-hidden="true">!</span><div><h2>DLSS needs an NVIDIA RTX graphics card</h2><p>Windows reports ${esc((inst.gpu.adapters||[]).map(a=>a.name).join(', ')||'no RTX card')}. Anti-aliasing is set to NVIDIA DLSS, which this card cannot run, so the picture would not be what GoTVR expects. AMD FSR 3 upscales on every card; TAA renders at full size${draft.vr_frame_generation==='2'?'. DLSS frame generation is switched off with either':''}.</p><div class="setup-actions"><button class="primary" data-action="gpu-fsr">Switch to FSR</button><button data-action="gpu-taa">Switch to TAA</button><button data-action="gpu-later">Keep DLSS</button></div></div></div>`;
    if(upd?.updateAvailable&&(!updLater||updBusy))h+=`<div class="report-status notice-bar"><span class="report-symbol" aria-hidden="true">↻</span><div><h2>A new GoTVR release is out</h2><p>${relName(upd.latest)}${upd.latest.title?' — '+esc(upd.latest.title):''}${upd.latest.published?' · '+esc(upd.latest.published.slice(0,10)):''}</p>${upd.canUpdate?'':`<p>This is the folder version of the launcher, which does not replace itself. Get the new GoTVRLauncher.exe from <span class="path">${esc(upd.page)}</span>.</p>`}<div class="upd-progress">${updProgressHtml()}</div><div class="setup-actions">${upd.canUpdate?`<button class="primary" data-action="upd-apply" ${updBusy?'disabled':''}>${updBusy?'Updating…':'Update now'}</button>`:''}<button data-action="upd-later" ${updBusy?'disabled':''}>Later</button></div></div></div>`;
    else if(testBuild()&&!modLater&&page!=='setup')h+=`<div class="report-status notice-bar"><span class="report-symbol" aria-hidden="true">◇</span><div><h2>A test build of the mod is installed</h2><p>This build reads its settings from <span class="path">${esc(profileDir())}</span>, so that is the folder this launcher now shows and saves to (gotvr.ini and the OFXR profile). The release build inside this launcher uses <span class="path">GoTVR</span> instead: installing it from Setup replaces the test build and switches to those settings.</p><div class="setup-actions"><button data-action="mod-later">OK</button></div></div></div>`;
    else if(modBehind()&&!modLater&&page!=='setup')h+=`<div class="report-status notice-bar"><span class="report-symbol" aria-hidden="true">◇</span><div><h2>Your game folder has a different GoTVR build</h2><p>The mod files in the game folder are not the ones in this launcher. Install this launcher's files to update the mod; the files they replace are kept in GoTVR\\backups and your settings stay as they are.</p><div class="setup-actions"><button class="primary" data-action="install" ${busy||inst?.gameRunning?'disabled':''}>${busy?esc(busy):inst?.gameRunning?'Close the game first':'Install this launcher’s mod'}</button><button data-action="mod-later">Not now</button></div></div></div>`;
    return h;
  }
  function selfCard(){
    const c=upd?.current,l=upd?.latest;
    const mine=c?(c.tag?`This launcher: <b>${relName(c)}</b>`:'This launcher: a build that is not a GitHub release')+(c.singleFile?'':' (folder version)'):'';
    const state=!N.available?'':updChecking?'Asking GitHub…':updErr?esc(updErr):!upd?'Not checked yet.':upd.updateAvailable?`Newest release: <b>${relName(l)}</b>${l.title?' — '+esc(l.title):''} · ${esc((l.published||'').slice(0,10))} · ${kb(l.size)}`:upd.releaseOlder?`This launcher is newer than the newest release on GitHub (<b>${relName(l)}</b> · ${esc((l.published||'').slice(0,10))}), so nothing is offered.`:'This is the newest release.';
    return `<section class="update-card"><span class="badge">${upd?.updateAvailable?'UPDATE AVAILABLE':'GOTVR'}</span><h2>GoTVR itself</h2><p>The launcher carries the mod. A new release replaces the launcher, and the launcher then offers its mod files for your game folder.</p>${mine?`<p class="report-help">${mine}</p>`:''}<p class="report-help">${state}</p>${testBuild()?`<p class="report-help">A test build of the mod is in your game folder; its settings are in ${esc(profileDir())}.</p>`:modBehind()?'<p class="report-help">The mod files in your game folder are not the ones in this launcher.</p>':''}<div class="upd-progress">${updProgressHtml()}</div>
      <div class="update-actions"><button data-action="upd-check" ${updChecking||updBusy?'disabled':''}>Check for updates</button>${upd?.canUpdate?`<button class="primary" data-action="upd-apply" ${updBusy?'disabled':''}>${updBusy?'Updating…':'Update now'}</button>`:''}${modBehind()?`<button data-action="install" ${busy||inst?.gameRunning?'disabled':''}>Install this launcher’s mod</button>`:''}</div></section>`;
  }

  // ---------------------------------------------------------------- setup: choose the game folder, install
  function setup(){
    const i=inst?.installation, p=inst?.payload, run=inst?.gameRunning;
    const cands=(inst?.candidates||[]).filter(c=>!i||c.dir.toLowerCase()!==i.dir.toLowerCase());
    let status;
    if(bootError)status=`<div class="report-status problem"><span class="report-symbol" aria-hidden="true">◇</span><div><h2>Launcher service not connected</h2><p>${esc(bootError)}</p></div></div>`;
    else if(!i)status=`<div class="report-status"><span class="report-symbol" aria-hidden="true">◇</span><div><h2>Choose your game folder</h2><p>Ghost of Tsushima DIRECTOR’S CUT was not found automatically. Choose the folder that contains <b>GhostOfTsushima.exe</b>.</p></div></div>`;
    else status=`<div class="report-status ${i.modInstalled?'ready':''}"><span class="report-symbol" aria-hidden="true">${i.modInstalled?'◆':'◇'}</span><div><h2>${i.modInstalled?'GoTVR is installed here':'Game folder'}</h2><p class="path">${esc(i.dir)}</p><p>${i.source==='steam'?'Found through your Steam library.':i.source==='saved'?'The folder you chose last time.':i.source==='registry'?'Found through Windows.':'The folder you chose.'} <span class="ok-text">GhostOfTsushima.exe found.</span></p></div></div>`;
    const files=(p?.files||[]).map(f=>`<div class="report-file"><span>${esc(f.path)}<small>${/^GoTVR\\/i.test(f.path)?'Into the GoTVR folder beside the game':'Into the game folder, next to GhostOfTsushima.exe'}</small></span><span class="file-state">${kb(f.size)}</span></div>`).join('');
    const iniState=!i?'Chosen after the folder':i.ini?.present?'Kept exactly as it is':'Owner profile written';
    const reasons=[];
    if(bootError)reasons.push('The launcher service is not connected.');
    if(!i)reasons.push('Choose your game folder first.');
    if(run)reasons.push('Close Ghost of Tsushima and GoTVRHost first.');
    if(p&&!p.complete)reasons.push('This launcher package has no mod files (payload folder), so it cannot install.');
    if(i&&!i.ini?.present&&p&&!p.ownerDefaults)reasons.push('The owner settings profile is missing from this package.');
    const canInstall=!reasons.length&&!busy;
    return header('BEGIN THE JOURNEY','Where does your Tsushima lie?','Choose the folder where Ghost of Tsushima DIRECTOR’S CUT is installed. GoTVR places its files beside the game.')+`<div class="page-body"><div class="report-layout"><section>${status}
      <div class="setup-actions">${i&&!i.modInstalled?`<button class="primary" data-action="install" ${canInstall?'':'disabled'}>${busy?esc(busy):'Install GoTVR here'} <span aria-hidden="true">↗</span></button>`:''}${i?.modInstalled&&modBehind()?`<button class="primary" data-action="install" ${canInstall?'':'disabled'}>${busy?esc(busy):'Install this launcher’s mod'} <span aria-hidden="true">↗</span></button>`:''}${i?.modInstalled?`<button ${modBehind()?'':'class="primary"'} data-action="continue">Continue to Play ↗</button>`:''}<button ${i?'':'class="primary"'} data-action="pick" ${busy||bootError?'disabled':''}>${i?'Choose a different folder…':'Choose game folder…'}</button></div>
      ${testBuild()?`<p class="report-help">A test build of the mod is in this game folder. It reads <span class="path">${esc(profileDir())}</span>, and this launcher saves there. Installing this launcher's files replaces it with the release build, which reads <span class="path">GoTVR</span> (its own gotvr.ini and OFXR profile); the files replaced go to ${esc(profileDir())}\\backups.</p>`:modBehind()?'<p class="report-help">The mod files in this game folder are not the ones in this launcher. Installing replaces them (the old ones go to GoTVR\\backups) and keeps your settings.</p>':''}
      ${reasons.length&&i&&(!i.modInstalled||modBehind())?`<p class="report-help">${reasons.map(esc).join(' ')}</p>`:''}
      ${cands.length?`<section class="report-files"><div class="section-heading"><h3>Also found on this PC</h3></div>${cands.map(c=>`<div class="candidate"><span class="path">${esc(c.dir)}<small>${c.modInstalled?'GoTVR installed':'GoTVR not installed'}</small></span><button data-action="use" data-dir="${esc(c.dir)}">Use this folder</button></div>`).join('')}</section>`:''}
      <section class="report-files"><div class="section-heading"><h3>${i?.modInstalled?'Reinstall would place':'What will be installed'}</h3><span class="badge">${p?.complete?'FROM THIS LAUNCHER':'NO MOD FILES IN PACKAGE'}</span></div>${files||'<div class="report-file"><span>Mod files<small>None packaged with this launcher</small></span><span class="file-state">Missing</span></div>'}
      <div class="report-file"><span>Your settings<small>GoTVR\\gotvr.ini · settings, grips and calibration</small></span><span class="file-state">${iniState}</span></div></section>
</section>
      <aside><section class="paper-panel report-paper"><div class="eyebrow" style="color:#8b3427">BEFORE YOU BEGIN</div><h3>Close the game.<br>Keep a way back.</h3><p>Any file the installer replaces is copied to GoTVR\\backups first. An existing gotvr.ini is never overwritten.</p></section>
      <section class="report-guide"><h3>Three steps</h3><ol><li>Choose the folder that contains GhostOfTsushima.exe.</li><li>Install GoTVR.</li><li>Enter Tsushima from the Play page.</li></ol><p>Steam usually keeps it in steamapps\\common\\Ghost of Tsushima DIRECTOR’S CUT.</p></section></aside></div></div>`;
  }
  async function pick(){
    try{
      const r=await N.call('pickFolder');
      if(r.cancelled)return;
      if(!r.valid){modal('Not a Ghost of Tsushima folder',`<p class="path">${esc(r.dir)}</p><p>${esc(r.reason)}</p>`);return;}
      await useFolder(r.dir);
    }catch(e){failModal('Folder not chosen',e);}
  }
  async function useFolder(dir){
    try{const r=await N.call('useFolder',{dir});inst={...inst,...r};comps=null;rtScan=null;det=null;iniList=null;iniData={};rawDraft={};if(installed())await loadSettingsFiles(false);render();loadDetections();}
    catch(e){failModal('Folder not used',e);}
  }
  async function install(){
    try{
      const r=await withBusy('Installing…',()=>N.call('install'));
      await refresh();loadDetections();
      const changed=r.files.filter(f=>!f.unchanged).length;
      modal('GoTVR is installed',`<dl class="facts"><dt>Game folder</dt><dd>${esc(r.dir)}</dd><dt>Files</dt><dd>${changed} written${r.files.length-changed?`, ${r.files.length-changed} already identical`:''}</dd><dt>Settings</dt><dd>${r.ini==='created'?'gotvr.ini created from the owner profile':'Your existing gotvr.ini was kept unchanged'}</dd>${r.backupDir?`<dt>Backups</dt><dd>${esc(r.backupDir)}</dd>`:''}</dl>`,'Continue to Play',()=>{location.hash='play';go();});
      render();
    }catch(e){failModal('Not installed',e);try{await refresh();}catch{}render();}
  }

  // ---------------------------------------------------------------- pages
  function savebar(){return `<div class="savebar"><p><strong>${dirty()?'Unsaved changes':'Settings'}</strong>${busy?esc(busy):'Changes apply on next launch.'}</p><button data-action="discard" ${!dirty()||busy?'disabled':''}>Discard</button><button data-action="review">Review changes</button><button class="primary" data-action="save" ${!dirty()||busy?'disabled':''}>Save settings</button></div>`;}
  function statusStrip(){
    const i=inst?.installation,g=iniData.gotvr;
    const item=(ready,label,value,title='')=>`<span class="${ready?'ready':''}" title="${esc(title)}"><b>${ready?'◆':'◇'}</b> ${label} · ${esc(value)}</span>`;
    return `<div class="status-strip">${item(!!i,'Game',i?shortPath(i.dir):'not found',i?.dir)}${item(installed(),'GoTVR',installed()?'installed':'not installed')}${item(!!g?.exists,'Settings',g?.exists?'gotvr.ini loaded':'no gotvr.ini',g?.path)}${item(!!rtScan?.runtime?.choices?.[draft.vr_runtime||'auto']?.present,'Runtime',runtimeLabel())}${item(!!headset(),'Headset',headsetLabel(),det?.evidence)}<button class="link-button" data-action="details">Setup details ↗</button></div>`;
  }
  function headsetItems(){return [['auto',`Auto-detect · ${det?HS[det.id].name:'nothing detected yet'}`],...HS_ORDER.map(k=>[k,HS[k].name])];}
  function headsetField(help){return field('headset','Headset',headsetItems(),headsetChoice(),help);}
  function play(){const flat=draft.play_mode==='flat',d=draft;return `
    <section class="hero" aria-label="Tsushima at dusk"><div class="hero-copy"><div class="eyebrow">A NEW WAY TO WALK THE ISLAND</div><h1><span>GHOST OF</span>TSUSHIMA</h1><p class="subhead">Step beyond the screen.</p><p class="description">The wind in the grass. Steel in your hands.<br>Tsushima, from where you stand.</p><button class="primary play-button" data-action="launch" ${busy||inst?.gameRunning?'disabled':''}>${busy?esc(busy):inst?.gameRunning?'Game is running':dirty()?'Save & play':flat?'Play on flat screen':'Enter Tsushima'} <span>↗</span></button><span class="play-caption">${flat?'Flat screen':'Virtual reality'} &nbsp; / &nbsp; ${flat?'Original game controls':esc(saved.mode==='custom'&&d.mode==='custom'?'Custom rendering':modes[d.mode].label)}${headset()&&!flat?' &nbsp; / &nbsp; '+esc(headset().name):''}</span></div><div class="hero-tag">WIND • STEEL • STILLNESS</div></section>
    <div class="body-content"><div class="section-heading"><div><h2>Prepare for the journey</h2><p>Your essentials, before you step inside.</p></div><button class="link-button" data-action="settings">All settings ↗</button></div>
    <div class="setup-grid"><div class="field"><label>Play experience</label><div class="segmented" role="group" aria-label="Play experience"><button data-experience="vr" aria-pressed="${!flat}">Virtual reality</button><button data-experience="flat" aria-pressed="${flat}">Flat screen</button></div><small>${flat?'VR choices are kept for your next VR session.':'Motion controls and headset tracking.'}</small></div>
    ${field('mode','VR rendering',modeItems(),d.mode,d.mode==='afw'?'Experimental · visual artifacts may occur.':d.mode==='custom'?'Your INI uses a combination outside these presets. It is kept unless you pick one.':'How the two eye images are drawn.',flat)}
    ${headsetField(det&&headsetChoice()==='auto'?esc(det.evidence):'Controls and resolution steps follow it.')}
    <div class="field"><label for="f-render_size">Resolution · per eye</label>${input(def('render_size'),flat)}<small>${headset()?.panel?`Steps of the ${esc(headset().name)} panel (${headset().panel.join(' × ')} per eye).`:'Choose your headset for its own steps.'}</small></div>
    ${field('quick_dlss','Upscaling',[['off','Off · use TAA'],...def('dlss_quality').options.map(([v,l])=>['dlss:'+v,'DLSS · '+l]),...def('fsr_quality').options.map(([v,l])=>['fsr:'+v,'FSR · '+l])],d.vr_aa==='FSR'?'fsr:'+(d.fsr_quality||'quality'):d.vr_aa==='TAA'?'off':'dlss:'+d.dlss_quality,'DLSS needs an NVIDIA RTX card; FSR runs on every card.',flat)}
    <div class="field"><label for="f-vr_runtime">OpenXR runtime</label>${input(def('vr_runtime'),flat)}<small>For this game only.</small></div>
    </div>
    ${d.vr_runtime==='custom'&&!flat?'<p class="note">Custom runtime selected. Add its manifest under <a class="inline-link" href="#settings" data-system>Settings → System</a>.</p>':''}
    <details class="addons"><summary>Frame generation and foveated DLSS <small>OFXR &amp; CheekyDLSS · optional</small></summary><div class="addon-grid">
    <section class="addon-card"><h3>OFXR <span class="status">${esc(companionState('ofxr'))}</span></h3><p>Generated frames in the VR host. Native same-frame stereo only.${!ofxrOn()&&comps?` Not installed: your INI value <b>vr_frame_generation=${esc(d.vr_frame_generation)}</b> is kept.`:''}</p><label class="eyebrow" for="f-vr_frame_generation">FRAME GENERATION</label>${input(def('vr_frame_generation'),flat)}<label class="eyebrow" for="f-ofxr_multiplier">MULTIPLIER</label>${input(def('ofxr_multiplier'),flat)}${ofxrOn()&&d.mode!=='native'&&!flat?'<small>Choose Native stereo to use frame generation.</small>':''}<button data-action="companions">${ofxrOn()?'Updates and files':'Install from GitHub'}</button></section>
    <section class="addon-card"><h3>CheekyDLSS <span class="status">${esc(companionState('cheeky'))}</span></h3><p>Full DLSS where you look, lighter at the edges. GoTVR keeps Cheeky's own frame generator off.${!cheekyOn()&&comps?` Not installed: your INI value <b>foveated_dlss=${esc(d.foveated_dlss)}</b> is kept.`:''}</p><label class="checkline">${input(def('foveated_dlss'),flat)} Enable foveated DLSS</label><button data-action="settings-picture">Fovea size and more</button> <button data-action="companions">${cheekyOn()?'Updates and files':'Install from GitHub'}</button></section></div></details>
    ${statusStrip()}${dirty()?savebar():''}</div>`;}
  function settingRow(s){
    const lock=lockOf(s),warn=s.warn?s.warn(ctx()):'',missing=s.composite?!ofxrTargets().length:(s.file&&!fileOk(s.file));
    const where=s.composite?'triple_frame_gen · OFXR settings':`${s.key} · ${FILE_LABEL[s.file]}${s.file!=='gotvr'?' ['+s.section+']':''}`;
    const notes=[];
    if(s.pending)notes.push('saved for a coming build: the mod does not read it yet');
    if(s.calibration)notes.push('your calibration · change with care');
    if(inherited.has(s.id)&&!s.pending&&s.file==='game')notes.push('not in your game settings yet');
    else if(inherited.has(s.id)&&!s.pending)notes.push(`not in your INI yet${s.fallback!==undefined?`: the mod's built-in value is ${s.fallback}`:''}`);
    if(missing)notes.push(`${FILE_LABEL[s.file]||'its file'} not found`);
    return `<div class="setting-row"><div><label for="f-${s.id}">${s.label}</label><p id="help-${s.id}">${s.help}</p>${lock?`<p class="lock-note">${esc(lock)}</p>`:''}${warn?`<p class="lock-note">${esc(warn)}</p>`:''}<span class="key">${esc(where)}${notes.length?` <span class="inherited">· ${esc(notes.join(' · '))}</span>`:''}</span></div>${input(s)}</div>`;
  }
  function rowsHtml(rows){
    let html='',grp=null;
    for(const s of rows){const g=query?s.category:(s.group||'');if(g!==grp){grp=g;if(g)html+=`<h3 class="setting-group">${esc(g)}</h3>`;}html+=settingRow(s);}
    return html;
  }
  function settingRows(){
    if(category===RAW)return iniEditor();
    const q=query.toLowerCase();
    const rows=schema.filter(s=>s.hidden?false:q?`${s.label} ${s.key||''} ${s.help} ${s.category} ${s.group||''}`.toLowerCase().includes(q):s.category===category);
    const gx=iniData.game,gNote=`<p class="note">The game's own graphics settings, read from where the game saves them (${esc(gx?.path||'the registry')}). These are your current values; only what you change is written, when you press Save, with the game closed. The previous values are backed up first.${inst?.gameRunning?' <b>The game is running: close it before saving, or it writes its own values back when it exits.</b>':''}${gx&&!gx.exists?' <b>Not found: start the game once and open its Graphics menu.</b>':''}</p>`;
    const panel=!q&&category==='System'?headsetPanel()+runtimePanel():'';
    if(!q&&category==='Graphics')return gNote+rowsHtml(rows);
    if(!rows.length)return panel+'<p class="empty">No matching settings. Try “DLSS”, “hands”, or “runtime”.</p>';
    return rowsHtml(rows)+panel;
  }
  function settings(){
    const g=iniData.gotvr;
    const dups=Object.entries(iniData).flatMap(([f,d])=>(d?.entries||[]).filter(e=>e.count>1).map(e=>`${e.key} (${FILE_LABEL[f]||f})`));
    const dup=dups.length?`<p class="note">These are listed more than once in their file and cannot be saved here until the extra lines are removed: ${dups.slice(0,8).map(esc).join(', ')}${dups.length>8?'…':''}.</p>`:'';
    const src=g?.exists?`<p class="note">Showing your live settings from gotvr.ini, Cheeky's and OFXR's settings files. Saving changes only the values you edit; everything else in each file stays exactly as it is.</p>`:'<p class="note">No gotvr.ini was found, so these are the owner profile values. Install GoTVR to create the file.</p>';
    return header('MAKE IT YOUR OWN','Your way through Tsushima.','Player settings, with room to breathe. Search by name or INI key; every key of every settings file is under All INI files.')+`<div class="page-body">${src}${dup}<div class="toolbar"><input class="search" id="search" aria-label="Search settings" placeholder="${category===RAW?'Search keys, values and comments…':'Search settings or INI keys…'}" value="${esc(query)}"><span class="badge">NEXT-LAUNCH SETTINGS</span></div><div class="tabs" aria-label="Setting categories">${[...window.GOTVR_CATEGORIES,RAW].map(c=>`<button data-category="${c}" aria-pressed="${c===category&&(!query||c===RAW)}">${c}</button>`).join('')}</div><div id="setting-rows">${settingRows()}</div>${category===RAW?'':savebar()}</div>`;}

  // ---------------------------------------------------------------- controls
  const DIAGRAM_JOBS={LX:'Heal · item wheel',LY:'Chain assassinate',LM:'Pause menu',RA:'Jump',RB:'Dodge',LT:'Focus · standoff',RT:'Interact · heavy attack',LG:'Grab (bow, sheath)',RG:'Grab (katana, arrows)',LS:'Move · click: sprint',RS:'Turn · click: crouch'};
  function controllerDiagram(sc){
    const L=sc.labels;
    const ctl=(x,mirror)=>`<g transform="translate(${x} 70)${mirror?' scale(-1 1) translate(-150 0)':''}"><ellipse cx="75" cy="70" rx="70" ry="74" stroke="#bcb79b" stroke-width="3" fill="none"/><path d="M33 88 Q22 66 40 51 Q70 32 108 55 Q124 74 112 99 L100 245 Q78 278 52 250Z" fill="url(#cg)" stroke="#a0ad8c" stroke-width="1.4"/><ellipse cx="68" cy="80" rx="18" ry="20" fill="#111b15" stroke="#a0ad8c"/><circle cx="96" cy="112" r="9" fill="#1b251d" stroke="#a0ad8c"/><circle cx="66" cy="126" r="9" fill="#1b251d" stroke="#a0ad8c"/><rect x="40" y="56" width="10" height="6" rx="3" fill="#1b251d" stroke="#a0ad8c"/><path d="M44 155L50 212M104 150L99 192" stroke="#c7b784" stroke-width="4"/></g>`;
    // feature points of the art (left controller at x 170; the right one mirrored at 440): [x, y, control]
    const left=[[215,129,'LM'],[238,150,'LS'],[266,182,'LY'],[236,196,'LX'],[271,241,'LG'],[217,253,'LT']];
    const right=[[522,150,'RS'],[494,182,'RB'],[524,196,'RA'],[489,241,'RG'],[543,253,'RT']];
    const call=(side)=>([x,y,k],i,arr)=>{const ty=78+i*(270/(arr.length-1||1)),tx=side?744:16,ex=side?604:156,a=side?'end':'start';
      return `<path d="M${x} ${y} L${ex} ${ty}" stroke="#c8af7a" stroke-width="1" opacity=".75"/><circle cx="${x}" cy="${y}" r="4" fill="#c8af7a"/><text x="${tx}" y="${ty-3}" text-anchor="${a}" class="d-key">${esc(L[k].replace(/ \(.*\)$/,''))}</text><text x="${tx}" y="${ty+13}" text-anchor="${a}" class="d-job">${esc(DIAGRAM_JOBS[k])}</text>`;};
    return `<svg viewBox="0 0 760 400" class="ctl-diagram" role="img" aria-label="${esc(sc.name)}: ${Object.keys(DIAGRAM_JOBS).map(k=>esc(L[k]+' '+DIAGRAM_JOBS[k])).join(', ')}"><defs><linearGradient id="cg" x2="1" y2="1"><stop stop-color="#53604b"/><stop offset="1" stop-color="#1b261e"/></linearGradient></defs>${ctl(170,false)}${ctl(440,true)}${left.map(call(false)).join('')}${right.map(call(true)).join('')}<text x="245" y="392" text-anchor="middle" class="d-hand">LEFT HAND</text><text x="515" y="392" text-anchor="middle" class="d-hand">RIGHT HAND</text></svg>`;
  }
  function fill(text,sc){return esc(text).replace(/\{([A-Z]+)\}/g,(m,k)=>sc.labels[k]?`<kbd>${esc(sc.labels[k])}</kbd>`:m);}
  function controls(){
    const h=headset(),sc=scheme(),hostOld=sc.needsNewHost&&inst?.installation&&!inst.installation.hostFrameLayout;
    const jobs=Object.entries(window.GOTVR_BUTTON_JOBS).map(([k,j])=>`<div class="control-row"><p><kbd>${esc(sc.labels[k])}</kbd></p><p>${esc(j)}</p></div>`).join('')+`<div class="control-row"><p><kbd>${esc(sc.labels.LSC)}</kbd> + <kbd>${esc(sc.labels.RSC)}</kbd></p><p>Ghost Stance (when the meter is full)</p></div>`;
    const sections=window.GOTVR_CONTROLS.map(sec=>`<details class="addons guide" ${sec.id==='basics'?'open':''}><summary>${esc(sec.title)} <small>${sec.items.length} ${sec.items.length===1?'move':'moves'}</small></summary>${sec.intro?`<p class="guide-intro">${esc(sec.intro)}</p>`:''}${sec.items.map(([t,d])=>{const st=/^Pause menu by button hold/.test(t)?` <span class="badge">${(draft.menu_gesture||'0')==='1'?'ON IN YOUR INI':'OFF'}</span>`:'';return `<div class="control-row guide-row"><p><b>${esc(t)}</b>${st}</p><p>${fill(d,sc)}</p></div>`;}).join('')}</details>`).join('');
    return header('LEARN THE WAY','Let instinct become movement.','Every control in GoTVR, shown with the buttons of your own headset.')+`<div class="page-body"><div class="toolbar">${headsetField('')}<span class="badge">${esc(sc.name.toUpperCase())}</span>${headsetChoice()==='auto'&&det?`<span class="badge" title="${esc(det.evidence)}">DETECTED</span>`:''}</div>
      ${h?'':'<p class="note">No headset detected yet. Showing the Meta Touch layout; choose your headset above.</p>'}
      <p class="note">${esc(sc.note)}</p>${hostOld?'<p class="note warn">Your installed GoTVRHost predates this layout. Until the next mod build is installed, SteamVR\'s own mapping applies: the Index trackpad press does not open the menu yet, and the Steam Frame controller works through SteamVR\'s Touch emulation.</p>':''}
      <div class="controller-layout single"><div class="controller-art"><span class="eyebrow">${esc(h?h.name.toUpperCase():'META TOUCH')}</span>${controllerDiagram(sc)}</div></div>
      <section class="paper-panel"><div class="eyebrow" style="color:#8b3427">EVERY BUTTON</div><h3>What each control does</h3><div class="jobs">${jobs}</div></section>
      ${sections}</div>`;
  }
  function updates(){const i=inst?.installation;const f=x=>x?.present?`modified ${esc(x.modified)} · ${kb(x.size)}${x.sha256?' · sha256 '+esc(x.sha256.slice(0,12)):''}`:'not found';return header('KEEP YOUR JOURNEY MOVING','News from the island.','Review new releases, manage optional companions, and keep a way back.')+`<div class="page-body"><div class="updates-grid"><div class="companion-stack">${selfCard()}${companionCard('ofxr')}${companionCard('cheeky')}</div><aside class="support-grid"><section><h3>Your installation</h3><dl class="facts"><dt>Game folder</dt><dd>${esc(i?.dir||'not found')}</dd><dt>Mod (xinput1_4.dll)</dt><dd>${f(i?.dll)}</dd><dt>VR host</dt><dd>${f(i?.host)}</dd></dl><button data-action="details">Installation details</button> <button data-action="open-mod" ${installed()?'':'disabled'}>Open GoTVR folder</button></section><section><h3>A way back</h3><p>Every file the launcher replaces is kept in GoTVR\\backups, and every saved INI keeps a .bak beside it. Companions have <b>Restore previous files</b> on their cards.</p><button data-action="open-mod" ${installed()?'':'disabled'}>Open GoTVR folder</button></section></aside></div></div>`;}
  function loading(){return header('THE ISLAND AWAITS','Finding your way…','Looking for Ghost of Tsushima and GoTVR on this PC.')+'<div class="page-body"><p class="busy-line">Checking your Steam libraries…</p></div>';}
  function detailsModal(){
    const i=inst?.installation;
    if(!i){modal('Installation details','<p>No Ghost of Tsushima folder has been found or chosen yet.</p>','Choose game folder',()=>{location.hash='setup';});return;}
    const f=x=>x?.present?`${esc(x.modified)} · ${kb(x.size)}${x.sha256?`<br>sha256 ${esc(x.sha256)}`:''}`:'<span class="bad-text">not found</span>';
    modal('Installation details',`<dl class="facts"><dt>Game folder</dt><dd>${esc(i.dir)}</dd><dt>Found by</dt><dd>${esc(i.source)}</dd><dt>xinput1_4.dll</dt><dd>${f(i.dll)}</dd><dt>GoTVRHost.exe</dt><dd>${f(i.host)}${i.host?.present?`<br>${i.hostFrameLayout?'has':'predates'} the Steam Frame / Index menu controller layout`:''}</dd><dt>openxr_loader.dll</dt><dd>${f(i.loader)}</dd><dt>gotvr.ini</dt><dd>${i.ini?.present?esc(i.ini.modified)+(iniData.gotvr?.exists?` · ${iniData.gotvr.entries.length} settings`:''):'<span class="bad-text">not found</span>'}</dd><dt>Game running</dt><dd>${inst.gameRunning?'yes':'no'}</dd></dl><dl class="facts"><dt>VR runtime</dt><dd>${esc(runtimeLabel())}</dd><dt>Headset</dt><dd>${esc(headsetLabel())}</dd><dt>OFXR</dt><dd>${esc(companionState('ofxr').toLowerCase())}</dd><dt>Cheeky</dt><dd>${esc(companionState('cheeky').toLowerCase())}</dd></dl>`,'Change game folder',()=>{location.hash='setup';});
  }

  // ---------------------------------------------------------------- routing / rendering
  function render(){
    const samePage=renderedPage===page,openD=samePage?$$('details').map(d=>d.open):null,focusKey=samePage&&document.activeElement?.dataset?.key,focusAction=samePage&&document.activeElement?.dataset?.action;
    const renderers={play,settings,controls,updates,setup,crash:window.renderCrashReport};
    $('#content').innerHTML=booting?loading():notices()+renderers[page]();renderedPage=page;
    if(!samePage)window.scrollTo(0,0);   // a different page starts at its top
    if(openD)$$('details').forEach((d,i)=>{if(i<openD.length)d.open=openD[i];});
    if(focusKey)$(`[data-key="${focusKey}"]`)?.focus({preventScroll:true});else if(focusAction)$(`[data-action="${focusAction}"]`)?.focus({preventScroll:true});
    $('#breadcrumb').textContent=page.toUpperCase();
    $$('nav a').forEach(a=>{if(a.dataset.page===page||(page==='setup'&&a.dataset.page==='play'))a.setAttribute('aria-current','page');else a.removeAttribute('aria-current');});
    $$('[data-key]').forEach(el=>{if($('#help-'+el.dataset.key))el.setAttribute('aria-describedby','help-'+el.dataset.key);});
  }
  function go(){
    const next=location.hash.slice(1);
    page=['play','settings','controls','updates','crash','setup'].includes(next)?next:'play';
    if(!booting&&!installed()&&['play','settings','updates'].includes(page))page='setup';
    clearTimeout(toastTimer);$('#toast').classList.remove('visible');render();
    if(page==='crash')loadReport();   // fresh every time the page is opened: the logs change with every session
    syncSettings();
  }
  // ---------------------------------------------------------------- the Report page (crash-report.js draws it; report.h does the work)
  const R=window.GOTVR_REPORT;
  async function loadReport(){
    if(!N.available||R.loading)return;
    R.loading=true;R.error='';if(page==='crash')render();
    try{R.session=await N.call('reportSession');}catch(err){R.session=null;R.error=err.message;}
    R.loading=false;if(page==='crash')render();
  }
  async function createReport(){
    if(R.busy)return;
    R.busy=true;R.result=null;render();
    try{R.result=await N.call('createReport',{description:R.description,includeSettings:!!R.includeSettings});notify('Report saved.');}
    catch(err){if(err.code!=='cancelled')failModal('Report not saved',err);}
    R.busy=false;if(page==='crash')render();
  }
  document.addEventListener('change',e=>{if(e.target.id==='report-settings'){R.includeSettings=e.target.checked;if(page==='crash')render();}});
  // GoTVRHost saw the game end badly and started the launcher again: an open launcher is told so and turns to the Report page
  window.addEventListener('gotvr-crash',()=>{R.result=null;if(location.hash==='#crash'){go();}else location.hash='crash';});
  window.addEventListener('hashchange',go);
  function applyChange(key,value){
    if(key==='headset'){setPref('headset',value);const how=syncHandSet();render();const hn=(headset()||HS.quest3).name;
      const hand=how==='saved'?` Hand placement: your saved values for ${hn} are loaded.`:how==='start'?` Hand placement: starting values for ${hn} are set (from the Quest 3 calibration${(HAND_DELTA[(headset()||HS.quest3).scheme]||[]).some(x=>x)?', adjusted for these controllers':''}); adjust them in the headset with F1–F3 / Ctrl+F1–F3 and they are kept for this headset.`:'';
      if(value!=='auto'||hand)notify(`${hn}: controls and resolution steps follow it.${hand}${hand?' Saved when you press Play or Save.':''}`);return;}
    let message='';
    if(key==='quick_dlss'){const [up,q]=value.split(':');draft.vr_aa=up==='fsr'?'FSR':up==='dlss'?'DLSS':'TAA';if(up==='dlss')draft.dlss_quality=q;if(up==='fsr')draft.fsr_quality=q;}else draft[key]=value;
    if((key==='mode'&&value!=='native')||(key==='play_mode'&&value==='flat')){if(draft.vr_frame_generation!=='0'){message='Frame generation turned off for this mode.';draft.vr_frame_generation='0';}}
    if(leavesDlss(key,value))draft.foveated_dlss='0';
    render();if(message)notify(message);
    if(key==='mode'&&value==='afw')sswWarning();
  }
  const leavesDlss=(key,value)=>(key==='quick_dlss'&&!value.startsWith('dlss:'))||(key==='vr_aa'&&value!=='DLSS');   // Cheeky's foveated DLSS needs DLSS
  function change(key,value){
    const disablesFG=((key==='mode'&&value!=='native')||(key==='play_mode'&&value==='flat'))&&draft.vr_frame_generation!=='0'&&ofxrOn();
    const disablesCheeky=leavesDlss(key,value)&&draft.foveated_dlss!=='0'&&cheekyOn();
    if(disablesFG||disablesCheeky){render();modal('Review related setting change','<p>This selection also turns off '+(disablesFG?'OFXR frame generation (vr_frame_generation=0)':'Cheeky foveated DLSS (foveated_dlss=0)')+'. Nothing is written until you save. Apply both changes?</p>','Apply both changes',()=>applyChange(key,value));return;}
    applyChange(key,value);
  }
  document.addEventListener('change',e=>{const el=e.target;if(el.dataset.key)change(el.dataset.key,el.type==='checkbox'?(el.checked?'1':'0'):el.value.trim());});
  document.addEventListener('input',e=>{
    const k=e.target.dataset?.iniKey;
    if(k!==undefined){(rawDraft[iniId]??={})[k]=e.target.value;const orig=iniData[iniId]?.entries.find(x=>rawKey(x)===k)?.value;e.target.closest('.ini-row')?.classList.toggle('changed',e.target.value!==orig);const sb=$('#ini-savebar');if(sb)sb.outerHTML=iniSavebar();return;}
    if(e.target.id==='search'){query=e.target.value;$('#setting-rows').innerHTML=settingRows();$$('[data-category]').forEach(b=>b.setAttribute('aria-pressed',String(b.dataset.category===category&&(!query||category===RAW))));}});
  document.addEventListener('click',e=>{const el=e.target.closest('button,a');if(!el)return;
    if(el.dataset.experience){change('play_mode',el.dataset.experience);return;}
    if(el.dataset.category){category=el.dataset.category;query='';render();window.scrollTo(0,0);if(category===RAW)openRaw();return;}
    if(el.dataset.ini){iniId=el.dataset.ini;if(!iniData[iniId]?.entries)openRaw(iniId);else render();return;}
    if(el.hasAttribute('data-system')){category='System';query='';}
    const action=el.dataset.action;if(!action)return;
    if(action==='settings-reload'){modal('Reload saved settings?','<p>This discards your unsaved edits and reads the current game and mod settings.</p>','Reload',async()=>{try{await loadSettingsFiles(false);render();syncSettings();}catch(err){failModal('Could not reload',err);}});return;}
    if(action==='pick'){pick();return;}
    if(action==='upd-check'){checkUpdate(true);return;}
    if(action==='upd-apply'){applyUpdate();return;}
    if(action==='upd-later'){updLater=true;render();return;}
    if(action==='mod-later'){modLater=true;render();return;}
    if(action==='build-later'){buildLater=true;render();return;}
    if(action==='gpu-later'){gpuLater=true;render();return;}
    if(action==='gpu-taa'||action==='gpu-fsr'){const fg=draft.vr_frame_generation==='2',to=action==='gpu-fsr'?'FSR':'TAA';applyChange('vr_aa',to);if(fg)draft.vr_frame_generation='0';render();notify('Anti-aliasing set to '+(to==='FSR'?'AMD FSR 3 ('+(draft.fsr_quality||'quality')+')':'TAA')+(fg?', DLSS frame generation off':'')+'. Saved when you press Play or Save.');return;}
    if(action==='rescan'){rescan();return;}
    if(action==='probe'){probeHeadset();return;}
    if(action==='companions'){location.hash='updates';return;}
    if(action==='settings-picture'){category='Picture';query='';location.hash='settings';return;}
    if(action==='comp-check'){compCheck(el.dataset.id);return;}
    if(action==='comp-install'){compInstall(el.dataset.id,el.dataset.tag,false);return;}
    if(action==='comp-restore'){compRestore(el.dataset.id);return;}
    if(action==='cheeky-setup'){cheekySetup();return;}
    if(action==='cheeky-patch'){cheekyPatch();return;}
    if(action==='ini-open'){category=RAW;query='';location.hash='settings';openRaw(el.dataset.file);return;}
    if(action==='ini-save'){iniSave();return;}
    if(action==='ini-discard'){modal('Discard changes?','<p>Return to the values in the file. The file is unchanged.</p>','Discard changes',()=>{rawDraft[iniId]={};render();});return;}
    if(action==='ini-review'){const lines=rawChanges(iniId).map(c=>`[${c.section}] ${c.key}=${c.value}`).join('\n');modal('Review changes',`<p>Saving changes only these values. Every other line stays exactly as it is.</p><pre>${esc(lines)}</pre>`);return;}
    if(action==='use'){useFolder(el.dataset.dir);return;}
    if(action==='install'){install();return;}
    if(action==='continue'){location.hash='play';go();return;}
    if(action==='details'){detailsModal();return;}
    if(action==='open-mod'){N.call('openFolder',{which:'mod'}).catch(err=>failModal('Folder not opened',err));return;}
    if(action==='create-report'){createReport();return;}
    if(action==='report-reveal'){N.call('revealReport').catch(err=>failModal('File not shown',err));return;}
    if(action==='report-issues'){N.call('openIssues').catch(err=>failModal('GitHub not opened',err));return;}
    if(action==='settings'){location.hash='settings';return;}
    if(action==='save'){save();return;}
    if(action==='discard'){modal('Discard changes?','<p>Return to the values in your settings files. Nothing is changed.</p>','Discard changes',()=>{draft={...saved};render();});return;}
    if(action==='review'){const p=patchList(),byFile={};for(const x of p)(byFile[x.file]??=[]).push(`[${x.section}] ${x.key}=${x.value}`);modal('Review changes',p.length?`<p>Saving changes only these lines. Every other line, comment and calibration stays exactly as it is, and each previous file is kept as a backup.</p>${Object.entries(byFile).map(([f,l])=>`<h3>${esc(FILE_LABEL[f])}</h3><pre>${esc(l.join('\n'))}</pre>`).join('')}`:'<p>No changes. Your settings files match what is shown.</p>');return;}
    if(action==='launch'){launch();return;}
  });
  window.addEventListener('beforeunload',e=>{if(dirty()||Object.keys(iniData).some(id=>rawChanges(id).length)){e.preventDefault();e.returnValue='';}});
  window.addEventListener('focus',syncSettings);
  document.addEventListener('visibilitychange',()=>{if(!document.hidden)syncSettings();});

  // ---------------------------------------------------------------- start: read-only inspection, zero writes
  applyConfig();
  go();
  (async()=>{
    try{await refresh();}catch(e){bootError=e.message;}
    booting=false;go();
    checkUpdate(false);   // one request to GitHub for the newest release's description; nothing is downloaded until you ask
    await loadDetections();
    // Watch for a headset being plugged in / switched (read-only, every 5 s while the window is visible).
    setInterval(()=>{syncSettings();if(installed()&&!document.hidden&&!probing)detectNow(true);},5000);
  })();
})();

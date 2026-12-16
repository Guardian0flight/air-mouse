// The phone page served by the board (macro editor + first-time Wi-Fi setup).
#pragma once
#include <pgmspace.h>

static const char WEB_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Shire Air Mouse - Workshop</title>
<style>
:root{--parch:#F4E4BC;--parch2:#E6CF96;--green:#3F6B2A;--green2:#2A4A1B;--brown:#6B4423;--brown2:#8C6A43;--gold:#D4AF37;--red:#8B2E1F}
*{box-sizing:border-box}
body{margin:0;background:var(--parch);color:var(--brown);font:16px/1.5 Georgia,'Times New Roman',serif}
main{max-width:560px;margin:0 auto;padding:16px}
h1{color:var(--green2);font-size:26px;margin:4px 0 2px;text-align:center}
.sub{text-align:center;color:var(--brown2);margin:0 0 10px}
hr{border:0;border-top:2px solid var(--gold);width:50%;margin:10px auto 16px}
h2{color:var(--green2);font-size:19px;margin:18px 0 8px}
.card{background:var(--parch2);border:2px solid var(--brown);border-radius:14px;padding:10px;margin:10px 0}
.row{display:flex;gap:6px;align-items:center;margin:4px 0}
input,select{font:inherit;color:var(--brown);background:var(--parch);border:1.5px solid var(--brown2);border-radius:8px;padding:6px 8px;min-width:0}
input.grow,select.grow{flex:1}
button{font:inherit;border-radius:10px;border:2px solid var(--brown);background:var(--parch);color:var(--brown);padding:6px 10px;cursor:pointer}
button.go{background:var(--green);color:var(--parch);border-color:var(--gold)}
button.sm{padding:3px 8px;font-size:14px}
button.warn{color:var(--red);border-color:var(--red)}
.msg{min-height:1.5em;margin:8px 0;font-style:italic}
.msg.err{color:var(--red)}.msg.ok{color:var(--green2)}
.hidden{display:none}
.help{font-size:14px;color:var(--brown2)}
code{background:var(--parch);padding:0 4px;border-radius:4px}
.bar{position:sticky;bottom:0;background:var(--parch);padding:10px 0;border-top:2px solid var(--gold);display:flex;gap:8px;flex-wrap:wrap}
</style></head>
<body><main>
<h1>Shire Air Mouse</h1>
<p class="sub">~ the workshop ~</p><hr>

<section id="lock" class="card hidden">
  <p>Enter the 6-digit PIN shown on the remote's <b>Workshop</b> page.</p>
  <div class="row"><input id="pin" class="grow" inputmode="numeric" maxlength="6" placeholder="PIN">
  <button class="go" onclick="unlock()">Open</button></div>
  <div id="lockmsg" class="msg err"></div>
</section>

<div id="app" class="hidden">
<section id="wifi" class="card hidden">
  <h2 style="margin-top:0">Join your home Wi-Fi</h2>
  <p class="help">The remote will remember it. Next time, open <b>http://airmouse.local</b> while your phone is on your home Wi-Fi. (2.4 GHz networks only.)</p>
  <div class="row"><select id="ssidSel" class="grow" onchange="pickNet()"><option value="">Scanning...</option></select>
  <button class="sm" onclick="scan()">Rescan</button></div>
  <div class="row"><input id="ssid" class="grow" placeholder="Network name"></div>
  <div class="row"><input id="pass" class="grow" type="password" placeholder="Wi-Fi password"></div>
  <div class="row"><button class="go" onclick="saveWifi()">Save and join</button></div>
  <div id="wifimsg" class="msg"></div>
</section>

<h2>Macros</h2>
<div id="list"></div>
<div class="row"><button onclick="addMacro()">+ Add macro</button></div>

<details class="card help"><summary>How to write steps</summary>
<p><b>key</b>: a key or combo, joined with <code>+</code>. e.g. <code>f</code>, <code>ctrl+c</code>, <code>alt+f4</code>, <code>super</code>, <code>ctrl+alt+t</code>.<br>
Modifiers: <code>ctrl shift alt super</code>. Named keys: <code>enter esc backspace tab space up down left right home end pageup pagedown insert delete menu f1</code>...<code>f12</code>.</p>
<p><b>media</b>: play/pause, volume and track keys.</p>
<p><b>text</b>: types the words exactly as written.</p>
<p><b>delay</b>: waits, in milliseconds (1000 = 1 second).</p>
<p>A macro with just one key or media step acts like a real key: hold it to repeat.</p>
</details>

<div class="bar">
  <button class="go" onclick="save()">Save to remote</button>
  <button onclick="load()">Undo changes</button>
  <button class="warn" onclick="resetDefaults()">Reset to defaults</button>
  <button class="warn" onclick="forgetWifi()">Forget Wi-Fi</button>
</div>
<div id="msg" class="msg"></div>
</div>
</main>
<script>
const MEDIA=['play_pause','next','prev','stop','fast_forward','rewind','vol_up','vol_down','mute'];
const MEDIA_LABEL={play_pause:'Play / pause',next:'Next track',prev:'Previous track',stop:'Stop',fast_forward:'Fast forward',rewind:'Rewind',vol_up:'Volume up',vol_down:'Volume down',mute:'Mute'};
const TYPES=['key','media','text','delay'];
let pin=sessionStorage.getItem('pin')||'';
let macros=[];
let dirty=false;
const $=id=>document.getElementById(id);
const esc=s=>String(s).replace(/&/g,'&amp;').replace(/"/g,'&quot;').replace(/</g,'&lt;');

function say(el,text,kind){el.textContent=text;el.className='msg '+(kind||'');}
function lock(text){$('app').classList.add('hidden');$('lock').classList.remove('hidden');say($('lockmsg'),text||'','err');}
async function api(path,opt){
  opt=opt||{};opt.headers=Object.assign({'X-Pin':pin,'Content-Type':'application/json'},opt.headers||{});
  const r=await fetch(path,opt);
  if(r.status===401){sessionStorage.removeItem('pin');lock('That PIN didn\'t match. Check the remote\'s screen.');throw new Error('pin');}
  const t=await r.text();let j={};try{j=JSON.parse(t);}catch(e){}
  if(!r.ok)throw new Error(j.error||t||('error '+r.status));
  return j;
}
function unlock(){pin=$('pin').value.trim();sessionStorage.setItem('pin',pin);load();}

async function load(){
  if(!pin){lock();return;}
  try{
    const st=await (await fetch('/api/status')).json();
    const m=await api('/api/macros');
    macros=(m.macros||[]).map(x=>({name:x.name,steps:(x.do||[]).slice()}));
    dirty=false;
    $('lock').classList.add('hidden');$('app').classList.remove('hidden');
    if(st.mode==='setup'){$('wifi').classList.remove('hidden');scan();}
    render();say($('msg'),'');
  }catch(e){if(e.message!=='pin')say($('lockmsg'),e.message,'err');}
}

function split(step){const i=step.indexOf(':');return i<0?['key',step]:[step.slice(0,i),step.slice(i+1)];}
function stepHtml(i,j,step){
  const [type,val]=split(step);
  let opts=TYPES.map(t=>`<option ${t===type?'selected':''}>${t}</option>`).join('');
  let field;
  if(type==='media'){
    field=`<select class="grow" onchange="setVal(${i},${j},this.value)">`+MEDIA.map(m=>`<option value="${m}" ${m===val?'selected':''}>${MEDIA_LABEL[m]}</option>`).join('')+'</select>';
  }else{
    const ph={key:'e.g. ctrl+c',text:'words to type',delay:'ms'}[type]||'';
    const tp=type==='delay'?'number':'text';
    field=`<input class="grow" type="${tp}" value="${esc(val)}" placeholder="${ph}" oninput="setVal(${i},${j},this.value)">`;
  }
  return `<div class="row"><select onchange="setType(${i},${j},this.value)">${opts}</select>${field}<button class="sm" title="Remove step" onclick="delStep(${i},${j})">&#10005;</button></div>`;
}
function render(){
  $('list').innerHTML=macros.map((m,i)=>`<div class="card">
    <div class="row"><input class="grow" maxlength="16" value="${esc(m.name)}" placeholder="Button name" oninput="setName(${i},this.value)">
    <button class="sm" title="Move up" onclick="move(${i},-1)">&#9650;</button><button class="sm" title="Move down" onclick="move(${i},1)">&#9660;</button>
    <button class="sm warn" title="Delete macro" onclick="delMacro(${i})">&#10005;</button></div>
    ${m.steps.map((s,j)=>stepHtml(i,j,s)).join('')}
    <div class="row"><button class="sm" onclick="addStep(${i})">+ step</button><button class="sm go" onclick="test(${i})">Test</button></div>
  </div>`).join('')||'<p class="help">No macros yet.</p>';
}
function touch(){dirty=true;say($('msg'),'Unsaved changes','');}
function setName(i,v){macros[i].name=v;touch();}
function setVal(i,j,v){macros[i].steps[j]=split(macros[i].steps[j])[0]+':'+v;touch();}
function setType(i,j,t){macros[i].steps[j]=t+':'+(t==='media'?'play_pause':t==='delay'?'200':'');touch();render();}
function delStep(i,j){macros[i].steps.splice(j,1);touch();render();}
function addStep(i){macros[i].steps.push('key:');touch();render();}
function addMacro(){macros.push({name:'New',steps:['key:']});touch();render();window.scrollTo(0,document.body.scrollHeight);}
function delMacro(i){if(confirm('Delete "'+macros[i].name+'"?')){macros.splice(i,1);touch();render();}}
function move(i,d){const k=i+d;if(k<0||k>=macros.length)return;[macros[i],macros[k]]=[macros[k],macros[i]];touch();render();}

async function save(){
  try{
    await api('/api/macros',{method:'POST',body:JSON.stringify({macros:macros.map(m=>({name:m.name.trim(),do:m.steps}))})});
    dirty=false;say($('msg'),'Saved. The remote has the new buttons.','ok');return true;
  }catch(e){if(e.message!=='pin')say($('msg'),'Not saved: '+e.message,'err');return false;}
}
async function test(i){
  if(dirty&&!(await save()))return;
  try{await api('/api/run?i='+i,{method:'POST'});say($('msg'),'Sent "'+macros[i].name+'" to the PC.','ok');}
  catch(e){if(e.message!=='pin')say($('msg'),e.message,'err');}
}
async function resetDefaults(){
  if(!confirm('Replace all macros with the starter set?'))return;
  try{await api('/api/reset',{method:'POST'});await load();say($('msg'),'Starter macros restored.','ok');}
  catch(e){if(e.message!=='pin')say($('msg'),e.message,'err');}
}
async function forgetWifi(){
  if(!confirm('Forget your home Wi-Fi? Next time the remote will make its own setup network again.'))return;
  try{await api('/api/forget',{method:'POST'});say($('msg'),'Forgotten. The remote is switching to its setup network.','ok');}
  catch(e){if(e.message!=='pin')say($('msg'),e.message,'err');}
}

async function scan(){
  const sel=$('ssidSel');sel.innerHTML='<option value="">Scanning...</option>';
  try{
    const r=await api('/api/scan');
    sel.innerHTML='<option value="">Pick your network</option>'+r.networks.map(n=>`<option>${esc(n)}</option>`).join('');
  }catch(e){if(e.message!=='pin')sel.innerHTML='<option value="">Scan failed - type the name below</option>';}
}
function pickNet(){if($('ssidSel').value)$('ssid').value=$('ssidSel').value;}
async function saveWifi(){
  const ssid=$('ssid').value.trim();
  if(!ssid){say($('wifimsg'),'Enter or pick your network name first.','err');return;}
  try{
    await api('/api/wifi',{method:'POST',body:JSON.stringify({ssid:ssid,pass:$('pass').value})});
    $('pass').value='';
    say($('wifimsg'),'Saved. The remote is joining "'+ssid+'" now. Switch your phone back to your home Wi-Fi, then open http://airmouse.local and use the same PIN (the remote\'s screen also shows its address).','ok');
  }catch(e){if(e.message!=='pin')say($('wifimsg'),e.message,'err');}
}
window.addEventListener('beforeunload',e=>{if(dirty){e.preventDefault();e.returnValue='';}});
load();
</script>
</body></html>)HTML";

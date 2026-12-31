#pragma once
#include <pgmspace.h>

// Pages contain no user-facing text: it comes from strings_pl.h or strings_en.h through data-t.

// The logo from assets/, with colors that follow the light or dark theme.
#define RINGO_LOGO R"SVG(<svg class="logo" role="img" aria-label="Ringo" viewBox="-8 8 288 124" fill="none" stroke="currentColor" stroke-width="13" stroke-linecap="round" stroke-linejoin="round"><path d="M0 88V40M0 62a22 22 0 0 1 22-22M48 88V40"/><circle cx="48" cy="19" r="7.5" fill="currentColor" stroke="none"/><path class="arch" d="M78 88V62a22 22 0 0 1 44 0V88"/><circle class="ball" cx="100" cy="107" r="8.5" stroke="none"/><circle cx="172" cy="64" r="24"/><path d="M196 40V94a24 24 0 0 1-44 13"/><circle cx="248" cy="64" r="24"/></svg>)SVG"

// Same as assets/icon.svg.
const char kIcon[] PROGMEM = R"SVG(<svg xmlns="http://www.w3.org/2000/svg" role="img" aria-label="ringo" viewBox="0 0 100 100" width="64" height="64" fill="none" stroke="#2B3FF2" stroke-width="11" stroke-linecap="round" stroke-linejoin="round"><path d="M12 68H28V40a22 22 0 0 1 44 0V68H88"></path><circle cx="50" cy="85" r="7.5" fill="#FF5A36" stroke="none"></circle></svg>)SVG";

const char kStyle[] PROGMEM = R"CSS(
:root{--bg:#f3f4fc;--card:#fff;--field:#f3f4fc;--text:#12152b;--soft:#5b6078;--line:#e1e4f2;--edge:#8a90ad;--main:#2b3ff2;--tint:#e8eaff;--on:#fff;--dot:#ff5a36;--ok:#177a45;--bad:#b3261e;color-scheme:light dark}
@media(prefers-color-scheme:dark){:root{--bg:#12152b;--card:#1b1f3d;--field:#12152b;--text:#f1f2fb;--soft:#b0b5d0;--line:#2c3157;--edge:#6f77a6;--main:#8e9bff;--tint:#2a3063;--on:#12152b;--ok:#6fdca0;--bad:#ff9a8b}}
*{box-sizing:border-box}[hidden]{display:none!important}
html{-webkit-text-size-adjust:100%}
/* Only main scrolls. If the page did, Safari would fold its toolbar and take the first tap on the menu. */
body{margin:0;height:100vh;height:100dvh;overflow:hidden;display:flex;flex-direction:column;background:var(--bg);color:var(--text);font:16px/1.5 system-ui,sans-serif;-webkit-tap-highlight-color:transparent}
main{flex:1;min-height:0;overflow-y:auto;overscroll-behavior:contain;padding:max(20px,env(safe-area-inset-top)) max(16px,calc(50% - 264px)) 28px}
header{display:flex;align-items:center;justify-content:space-between;gap:12px;margin-bottom:20px}
.logo{display:block;height:44px;width:auto;color:var(--text)}
.logo .arch{stroke:var(--main)}.logo .ball{fill:var(--dot)}
.intro .logo{height:76px;margin:28px auto 32px}
h1{font-size:28px;line-height:1.2;letter-spacing:-.02em;margin:0 0 8px;overflow-wrap:anywhere}
h2{font-size:19px;letter-spacing:-.01em;margin:0 0 12px}
.card{background:var(--card);border:1px solid var(--line);border-radius:22px;padding:20px;margin:0 0 14px}
p{margin:0 0 12px}.card>:last-child{margin-bottom:0}
.soft{color:var(--soft);font-size:14px}.bad{color:var(--bad);font-weight:600}
.state{display:inline-flex;align-items:center;gap:8px;margin-bottom:18px;color:var(--soft);font-weight:600;font-size:15px}
.state::before{content:"";flex:none;width:10px;height:10px;border-radius:50%;background:var(--edge)}
.state.good{color:var(--ok)}.state.good::before{background:var(--ok)}
.state.bad{color:var(--bad)}.state.bad::before{background:var(--bad)}
label{display:block;margin:0 0 16px}label>span{display:block;margin-bottom:6px;font-weight:600;font-size:15px}
label>.soft{font-weight:400;font-size:14px;margin:6px 0 0}
input,select,button{font:inherit;min-height:50px;border-radius:14px;padding:10px 14px;max-width:100%}
input,select{width:100%;border:1px solid var(--edge);background:var(--field);color:var(--text)}
input[type=file]{padding:12px}
/* iOS gives date fields its own width and centered text unless the native look is off. */
input[type=date]{-webkit-appearance:none;appearance:none;display:block;min-width:0}
input::-webkit-date-and-time-value{text-align:left;min-height:1.5em}
.check{display:flex;align-items:center;gap:12px;min-height:44px}.check input{flex:none;width:24px;height:24px;min-height:0;margin:0;accent-color:var(--main)}.check span{margin:0;font-weight:400}
button{border:0;background:var(--main);color:var(--on);font-weight:650;cursor:pointer}
form>button,#anyCallerOff>button,#anyCallerOn>button,.wide{width:100%}
button.plain{background:var(--tint);color:var(--main);min-height:44px}
button:active{transform:scale(.98)}button:disabled{opacity:.5}
:focus-visible{outline:3px solid var(--main);outline-offset:2px}
ul{list-style:none;margin:0;padding:0}
li{display:flex;align-items:center;justify-content:space-between;gap:10px;padding:12px 0;border-top:1px solid var(--line)}
li:first-child{border-top:0;padding-top:0}li:last-child{padding-bottom:0}
li>div:first-child{min-width:0;overflow-wrap:anywhere;font-weight:600}li .soft{font-weight:400}
li .acts{display:flex;gap:6px;flex:none}li button.plain{padding:8px 12px;font-size:14px;flex:none}
#nets{margin-bottom:16px}#nets li{padding:0 0 8px;border:0}#nets button{width:100%;text-align:left;font-size:16px;min-height:50px}
nav{flex:none;display:flex;justify-content:center;padding:6px 6px calc(6px + env(safe-area-inset-bottom));background:var(--card);border-top:1px solid var(--line)}
nav button{flex:1 1 0;min-width:0;max-width:112px;min-height:56px;padding:6px 0;display:flex;flex-direction:column;align-items:center;gap:3px;background:none;color:var(--soft);font-size:12px;border-radius:12px}
nav svg{width:24px;height:24px;fill:none;stroke:currentColor;stroke-width:2;stroke-linecap:round;stroke-linejoin:round}
nav [aria-current=true]{color:var(--main)}nav [aria-current=true]::after{content:"";width:6px;height:6px;margin:-1px 0 -3px;border-radius:50%;background:var(--dot)}
#msg{position:fixed;z-index:2;left:16px;right:16px;bottom:calc(86px + env(safe-area-inset-bottom));max-width:528px;margin:0 auto;padding:14px 18px;border-radius:16px;background:var(--text);color:var(--bg);font-weight:600}
.intro #msg{position:static}
@media(prefers-reduced-motion:reduce){button:active{transform:none}}
)CSS";

const char kPortalPage[] PROGMEM = R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><link rel="icon" type="image/svg+xml" href="/icon.svg"><title>Ringo</title>
<link rel="stylesheet" href="/style.css"></head><body class="intro"><main>
)HTML" RINGO_LOGO R"HTML(
<h1 id="head" data-t="portalTitle"></h1><p id="intro" data-t="portalIntro"></p>
<div id="done" class="card" hidden><p data-t="portalDone"></p><p><b>http://ringo.local</b></p><p id="ip" class="soft"></p></div>
<form id="f" class="card">
<p id="scan" class="soft" role="status"></p>
<label><span data-t="network"></span><input id="ssid" list="list" maxlength="32" required autocomplete="off" autocapitalize="none"></label>
<datalist id="list"></datalist>
<ul id="nets"></ul>
<label><span data-t="wifiPassword"></span><input id="pass" type="password" maxlength="64" autocomplete="off"></label>
<button id="go" data-t="connect"></button></form>
<p id="msg" role="status" hidden></p></main>
<script src="/strings.js"></script><script>
const $=i=>document.getElementById(i);
document.documentElement.lang=T.lang;
document.querySelectorAll('[data-t]').forEach(e=>e.textContent=T[e.dataset.t]);
const say=t=>{$('msg').textContent=t;$('msg').hidden=false};
$('scan').textContent=T.scanning;
async function scan(){
 try{const d=await(await fetch('/api/wifi')).json();
  if(d.scanning)return setTimeout(scan,1500);
  $('scan').textContent=T.scanDone;
  for(const n of new Set(d.networks)){const l=document.createElement('li'),b=document.createElement('button');
   b.type='button';b.className='plain';b.textContent=n;b.onclick=()=>{$('ssid').value=n;$('pass').focus()};l.append(b);$('nets').append(l)}
 }catch(e){setTimeout(scan,3000)}}
const wait=ms=>new Promise(r=>setTimeout(r,ms));
async function joinStatus(){try{return await(await fetch('/api/wifi/status')).json()}catch(e){}}
function done(s){$('f').hidden=$('intro').hidden=$('msg').hidden=true;$('head').textContent=T.portalDoneTitle;$('ip').textContent='http://'+s.ip;$('done').hidden=false}
// Checking may move the access point to another channel, so lost replies are normal.
async function follow(){
 $('go').disabled=true;say(T.checking);
 for(const end=Date.now()+50000;Date.now()<end;){
  await wait(1500);const s=await joinStatus();
  if(!s||s.state=='connecting')continue;
  // Loading a page makes the phone repeat its internet check.
  if(s.state=='connected')return location.replace('/?done');
  $('go').disabled=false;return say(T.errors[s.error]||T.errors.wifi_failed)}
 $('go').disabled=false;say(T.portalLost)}
$('f').onsubmit=async e=>{e.preventDefault();$('go').disabled=true;
 try{const r=await fetch('/api/wifi',{method:'POST',headers:{'X-Ringo':'1','Content-Type':'application/json'},
  body:JSON.stringify({ssid:$('ssid').value,password:$('pass').value})});
  if(!r.ok){const c=(await r.json()).error;$('go').disabled=false;return say(T.errors[c]||T.errorOther+' '+c)}
 }catch(e){}
 follow()};
joinStatus().then(s=>{if(s&&s.state=='connected')return done(s);if(s&&s.state=='connecting')follow();scan()});
</script></body></html>)HTML";

const char kPanelPage[] PROGMEM = R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><link rel="icon" type="image/svg+xml" href="/icon.svg"><title>Ringo</title>
<link rel="stylesheet" href="/style.css"></head><body class="intro"><main>
<header id="top" hidden>)HTML" RINGO_LOGO R"HTML(<button id="logout" class="plain" data-t="logout" ></button></header>
<div id="hero">)HTML" RINGO_LOGO R"HTML(</div>

<form id="auth" class="card" hidden><h2 id="authTitle"></h2><p id="authIntro" class="soft" data-t="setupIntro"></p>
<label><span data-t="password"></span><input id="authPass" name="password" type="password" maxlength="100" required></label>
<label id="authAgain"><span data-t="repeatPassword"></span><input id="authPass2" name="password2" type="password" maxlength="100" autocomplete="new-password" required></label>
<label class="check" id="stay"><input id="remember" type="checkbox"><span data-t="remember"></span></label>
<button id="authGo"></button></form>

<div id="app" hidden>
<h1 id="title">Ringo</h1><p id="sip" class="state" role="status"></p><p id="warn" class="bad" role="status" hidden></p>

<section id="numbers">
<form id="numForm" class="card"><h2 data-t="addNumber"></h2>
<label><span data-t="number"></span><input id="nNumber" type="tel" required placeholder="+48600100200"></label>
<label><span data-t="name"></span><input id="nName" maxlength="40"></label>
<label><span data-t="expires"></span><input id="nExpires" type="date"></label>
<button data-t="save"></button></form>
<div class="card"><p id="numEmpty" data-t="noNumbers" hidden></p><ul id="numList"></ul></div>
<div class="card"><h2 data-t="anyCaller"></h2><p class="soft" data-t="anyCallerIntro"></p>
<div id="anyCallerOff"><label><span data-t="anyCallerTime"></span><select id="anyCallerTime"></select></label><button id="anyCallerStart" data-t="anyCallerStart"></button></div>
<div id="anyCallerOn" hidden><p id="anyCallerLeft"></p><button id="anyCallerStop" data-t="anyCallerStop"></button></div></div>
</section>

<section id="calls" hidden><div class="card"><p class="soft" data-t="callsIntro"></p>
<p id="callEmpty" data-t="noCalls" hidden></p><ul id="callList"></ul></div></section>

<section id="sipTab" hidden><form class="card settings">
<label><span data-t="sipServer"></span><input name="sip_server" maxlength="100" autocapitalize="none"></label>
<label><span data-t="sipPort"></span><input name="sip_port" type="number" min="1" max="65535" required></label>
<label><span data-t="sipUser"></span><input name="sip_user" maxlength="64" autocomplete="off" autocapitalize="none"></label>
<label><span data-t="sipPass"></span><input name="sip_pass" type="password" maxlength="100" autocomplete="new-password"></label>
<button data-t="saveConnect"></button></form></section>

<section id="output" hidden><form class="card settings">
<label><span data-t="deviceName"></span><input name="device_name" maxlength="30" required></label>
<label><span data-t="ringTime"></span><input name="ring_ms" type="number" min="1000" max="15000" step="100" required><span class="soft" data-t="ringHint"></span></label>
<label><span data-t="endMode"></span><select name="end_mode" data-o="endModes"></select></label>
<label><span data-t="pulse"></span><input name="pulse_ms" type="number" min="200" max="3000" step="50" required><span class="soft" data-t="pulseHint"></span></label>
<label><span data-t="lockout"></span><input name="lockout_ms" type="number" min="2000" max="30000" step="100" required><span class="soft" data-t="lockoutHint"></span></label>
<label><span data-t="pin"></span><select name="output_pin"><option value="5">D1 (GPIO5)</option><option value="4">D2 (GPIO4)</option></select></label>
<label><span data-t="level"></span><select name="output_level" data-o="levels"></select></label>
<p class="soft" data-t="pinWarning"></p><button data-t="save"></button></form>
<div class="card"><button id="trigger" class="wide" data-t="trigger"></button></div></section>

<section id="system" hidden>
<div class="card"><h2 data-t="info"></h2><ul id="info"></ul><p></p><button id="reboot" class="plain" data-t="reboot"></button></div>
<div class="card"><label><span data-t="language"></span><select id="language" data-o="languages"></select></label></div>
<form id="passForm" class="card"><h2 data-t="changePassword"></h2>
<label><span data-t="oldPassword"></span><input id="oldPass" type="password" autocomplete="current-password" required></label>
<label><span data-t="newPassword"></span><input id="newPass" type="password" minlength="10" maxlength="100" autocomplete="new-password" required></label>
<label><span data-t="repeatPassword"></span><input id="newPass2" type="password" maxlength="100" autocomplete="new-password" required></label>
<button data-t="changePassword"></button></form>
<div class="card"><h2 data-t="backup"></h2><p><button id="export" class="plain" data-t="exportNumbers"></button></p>
<label><span data-t="importNumbers"></span><input id="import" type="file" accept=".json,application/json"></label></div>
<form id="updForm" class="card"><h2 data-t="update"></h2><p id="version"></p>
<label><span class="soft" data-t="updateHint"></span><input id="firmware" type="file" accept=".bin" required></label><button id="updGo" data-t="updateSend"></button></form>
<form id="facForm" class="card"><h2 data-t="factory"></h2><p class="soft" data-t="factoryHint"></p>
<label><span data-t="password"></span><input id="facPass" type="password" autocomplete="current-password" required></label><button data-t="factory"></button></form>
</section></div>
<p id="msg" role="status" hidden></p></main>
<nav id="tabs" hidden></nav>
<script src="/strings.js"></script><script>
const $=i=>document.getElementById(i),all=(s,r=document)=>r.querySelectorAll(s);
// Only for the first setup. Removed when signing in: with two password fields Safari sees a new account and fills nothing.
const again=$('authAgain');
document.documentElement.lang=T.lang;
let setup=false,timer=0,hide=0,callsText='';
all('[data-t]').forEach(e=>e.textContent=T[e.dataset.t]);
all('[data-o]').forEach(e=>{for(const k in T[e.dataset.o])e.add(new Option(T[e.dataset.o][k],k))});
for(const h of [1,3,6,12])$('anyCallerTime').add(new Option(T['hours'+h],h*60));
function say(t,keep){$('msg').textContent=t;$('msg').hidden=false;clearTimeout(hide);if(!keep)hide=setTimeout(()=>$('msg').hidden=true,6000)}
function el(tag,text,cls){const e=document.createElement(tag);if(text)e.textContent=text;if(cls)e.className=cls;return e}
function button(text,click){const b=el('button',text,'plain');b.type='button';b.onclick=click;return b}
// Resolves to the reply, or undefined after showing the error.
async function api(path,body,quiet){
 let r,d;
 try{r=await fetch('/api/'+path,body===undefined?{}:{method:'POST',headers:{'X-Ringo':'1','Content-Type':'application/json'},body:JSON.stringify(body)});d=await r.json()}
 catch(e){say(T.noConnection);return}
 if(r.ok)return d;
 if(r.status==401)showAuth();
 if(!quiet)say((T.errors[d.error]||T.errorOther+' '+d.error)+(d.field?': '+d.field:''));
}
function showAuth(){clearInterval(timer);document.body.className='intro';$('app').hidden=$('top').hidden=$('tabs').hidden=true;$('auth').hidden=$('hero').hidden=false;
 $('authTitle').textContent=setup?T.setupTitle:T.loginTitle;$('authGo').textContent=setup?T.setPassword:T.login;
 $('authIntro').hidden=!setup;$('authPass').autocomplete=setup?'new-password':'current-password';$('authPass').minLength=setup?10:0;$('stay').hidden=setup;if(!setup)again.remove()}
async function start(){const s=await api('state');if(!s)return setTimeout(start,5000);setup=s.setup;s.signed_in?showApp():showAuth()}
$('auth').onsubmit=async e=>{e.preventDefault();
 if(setup&&$('authPass').value!=$('authPass2').value)return say(T.passwordsDiffer);
 if(await api(setup?'setup':'login',{password:$('authPass').value,remember:$('remember').checked}))location.reload()};
$('logout').onclick=async()=>{if(await api('logout',{}))showAuth()};
function showApp(){document.body.className='';$('auth').hidden=$('hero').hidden=true;$('app').hidden=$('top').hidden=$('tabs').hidden=false;tab('numbers');refresh();clearInterval(timer);timer=setInterval(refresh,5000)}

const tabs={numbers:T.tabNumbers,calls:T.tabCalls,sipTab:T.tabSip,output:T.tabOutput,system:T.tabSystem};
const icons={numbers:'<circle cx="9" cy="8" r="4"/><path d="M2 20c0-4 3-6 7-6s7 2 7 6M19 8v6M16 11h6"/>',
calls:'<path d="M5 3h4l2 5-3 2a12 12 0 0 0 6 6l2-3 5 2v4a2 2 0 0 1-2 2A17 17 0 0 1 3 5a2 2 0 0 1 2-2z"/>',
sipTab:'<path d="M2 9a15 15 0 0 1 20 0M5.500 13a10 10 0 0 1 13 0M9 16.500a5 5 0 0 1 6 0"/><circle cx="12" cy="20" r=".5"/>',
output:'<path d="M12 3v9M6.500 6.500a8 8 0 1 0 11 0"/>',
system:'<path d="M4 7h9M19 7h1M4 17h1M11 17h9"/><circle cx="16" cy="7" r="3"/><circle cx="8" cy="17" r="3"/>'};
for(const id in tabs){const b=el('button');b.type='button';b.onclick=()=>{tab(id);document.querySelector('main').scrollTop=0};b.innerHTML='<svg viewBox="0 0 24 24" aria-hidden="true">'+icons[id]+'</svg>';b.append(el('span',tabs[id]));b.dataset.id=id;$('tabs').append(b)}
function tab(id){for(const t in tabs)$(t).hidden=t!=id;
 all('button',$('tabs')).forEach(b=>{const on=b.dataset.id==id;b.setAttribute('aria-current',on)});
 if(id=='numbers')numbers();if(id=='calls'){callsText='';calls()}if(id=='sipTab'||id=='output'||id=='system')settings()}

async function refresh(){const s=await api('status',undefined,true);if(!s)return;
 $('title').textContent=document.title=s.device_name;
 const e=s.sip_error,x=e.startsWith('rejected_')?T.sipRejected+' '+e.slice(9):T.sipErrors[e]||e;
 $('sip').textContent=T.sipStates[s.sip_state]+(e?': '+x:'');$('sip').className='state '+({failed:'bad',registered:'good'}[s.sip_state]||'');
 $('version').textContent=T.version+' '+s.version+(s.version_modified?' '+T.versionModified:'');
 $('warn').textContent=s.output_enabled?T.rebootNeeded:T.outputOff;$('warn').hidden=s.output_enabled&&!s.reboot_needed;
 $('anyCallerOn').hidden=!s.any_caller_seconds;$('anyCallerOff').hidden=!!s.any_caller_seconds;$('anyCallerLeft').textContent=T.anyCallerLeft+' '+Math.ceil(s.any_caller_seconds/60);
 $('info').replaceChildren(...[[T.address,s.ip],[T.signal,s.rssi+' dBm'],[T.uptime,(s.uptime_seconds/3600).toFixed(1)],[T.memory,s.free_heap]]
  .map(([k,v])=>{const l=el('li');l.append(el('div',k),el('div',String(v)));return l}));
 if(!$('calls').hidden)calls()}

function editNumber(n){tab('numbers');$('nNumber').value=n.number;$('nName').value=n.name||'';$('nExpires').value=n.expires||'';$('nName').focus()}
async function numbers(){const list=await api('numbers');if(!list)return;$('numEmpty').hidden=list.length>0;
 const d=new Date(),today=[d.getFullYear(),String(d.getMonth()+1).padStart(2,0),String(d.getDate()).padStart(2,0)].join('-');
 $('numList').replaceChildren(...list.map(n=>{const l=el('li'),t=el('div'),a=el('div','','acts');
  t.append(el('div',n.name||n.number),el('div',(n.name?n.number:'')+(n.expires?' '+(n.expires<today?T.expired:T.until)+' '+n.expires:''),'soft'));
  a.append(button(T.edit,()=>editNumber(n)),button(T.remove,async()=>{if(confirm(T.removeAsk+' '+n.number)&&await api('numbers/delete',{number:n.number}))numbers()}));
  l.append(t,a);return l}))}
$('numForm').onsubmit=async e=>{e.preventDefault();
 if(await api('numbers',{number:$('nNumber').value,name:$('nName').value.trim(),expires:$('nExpires').value})){e.target.reset();say(T.saved);numbers()}};
$('anyCallerStart').onclick=async()=>{if(await api('any_caller',{minutes:+$('anyCallerTime').value}))refresh()};
$('anyCallerStop').onclick=async()=>{if(await api('any_caller',{minutes:0}))refresh()};

async function calls(){const list=await api('calls',undefined,true);if(!list)return;
 const text=JSON.stringify(list);if(text==callsText)return;callsText=text;$('callEmpty').hidden=list.length>0;
 $('callList').replaceChildren(...list.map(c=>{const l=el('li'),t=el('div');
  t.append(el('div',c.name||c.number||(c.result=='manual'?T.panel:T.hiddenNumber)));if(c.name)t.append(el('div',c.number,'soft'));
  t.append(el('div',(c.time?new Date(c.time*1000).toLocaleString(T.locale):T.timeUnknown)+', '+(T.results[c.result]||c.result),'soft'));
  l.append(t);if((c.result=='unknown'||c.result=='any_caller')&&c.name===undefined)l.append(button(T.addThis,()=>editNumber(c)));return l}))}

async function settings(){const s=await api('settings');if(!s)return;$('language').value=s.language;
 all('.settings [name]').forEach(i=>{if(i.name=='sip_pass'){i.value='';i.placeholder=s.sip_pass_set?T.sipPassSet:T.sipPassEmpty}else i.value=s[i.name]})}
all('.settings').forEach(f=>f.onsubmit=async e=>{e.preventDefault();const d={};
 all('[name]',f).forEach(i=>{if(i.name!='sip_pass'||i.value)d[i.name]=i.value});
 if(await api('settings',d)){say(T.saved);settings();refresh()}});
$('language').onchange=async e=>{if(await api('settings',{language:e.target.value}))location.reload()};
$('trigger').onclick=async()=>{if(confirm(T.triggerAsk)&&await api('trigger',{}))say(T.triggered)};

const wait=ms=>new Promise(r=>setTimeout(r,ms));
// Loads the page again once the restarted device answers.
async function comeBack(text){
 clearInterval(timer);say(text,true);$('app').inert=$('tabs').inert=true;
 await wait(5000);
 for(let left=28,signIn=5;left>0;left--){
  const c=new AbortController(),k=setTimeout(()=>c.abort(),3000);let s;
  try{s=await(await fetch('/api/state',{signal:c.signal})).json()}catch(e){}
  clearTimeout(k);
  // A remembered device is recognized only after the clock is set, so give it a moment.
  if(s&&(s.signed_in||--signIn<=0))return location.reload();
  await wait(2000)}
 $('app').inert=$('tabs').inert=false;say(T.notBack,true)}
$('reboot').onclick=async()=>{if(await api('reboot',{}))comeBack(T.rebooting)};
$('passForm').onsubmit=async e=>{e.preventDefault();
 if($('newPass').value!=$('newPass2').value)return say(T.passwordsDiffer);
 if(await api('password',{old:$('oldPass').value,new:$('newPass').value})){e.target.reset();say(T.saved)}};
$('export').onclick=async()=>{const n=await api('numbers');if(!n)return;const a=el('a');
 a.href=URL.createObjectURL(new Blob([JSON.stringify(n,null,1)],{type:'application/json'}));a.download='ringo-numbers.json';a.click();URL.revokeObjectURL(a.href)};
$('import').onchange=async e=>{const f=e.target.files[0];if(!f)return;let list;
 try{list=JSON.parse(await f.text())}catch(x){}
 e.target.value='';if(!Array.isArray(list))return say(T.importBad);
 let good=0,bad=0;for(const n of list){n&&await api('numbers',{number:String(n.number||''),name:String(n.name||''),expires:String(n.expires||'')},true)?good++:bad++}
 say(T.importDone+' '+good+(bad?', '+T.importFailed+' '+bad:''))};
$('updForm').onsubmit=async e=>{e.preventDefault();const d=new FormData();d.append('firmware',$('firmware').files[0]);
 $('updGo').disabled=true;clearInterval(timer);say(T.updating,true);
 try{const r=await fetch('/api/update',{method:'POST',headers:{'X-Ringo':'1'},body:d}),j=await r.json();if(r.ok)return comeBack(T.updated);say(T.errors[j.error]||T.errorOther+' '+j.error)}
 catch(x){say(T.noConnection)}
 $('updGo').disabled=false;timer=setInterval(refresh,5000)};
$('facForm').onsubmit=async e=>{e.preventDefault();if(confirm(T.factoryAsk)&&await api('factory_reset',{password:$('facPass').value}))say(T.rebooting)};
start();
</script></body></html>)HTML";

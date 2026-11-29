// webpage.h - local control page for the Smart Pill Dispenser v4
// Kept in a .h file so the Arduino IDE does not mistake the JavaScript functions for C++ functions.
#pragma once
#include <Arduino.h>

const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Pill Dispenser</title>
<style>
:root{--bg:#f2f5f1;--card:#fff;--ink:#17302b;--mute:#5d6f6a;--line:#d9dfd8;--ok:#0f6e56;--okbg:#dff2ea;--warn:#a86a10;--warnbg:#f8ebd2;--bad:#b3382c;--badbg:#f7dcd8}
@media(prefers-color-scheme:dark){:root{--bg:#0e1816;--card:#16231f;--ink:#e6efeb;--mute:#9bb0a9;--line:#2a3d37;--ok:#6fd1ae;--okbg:#17382e;--warn:#e3b15f;--warnbg:#3a2e14;--bad:#f08b80;--badbg:#42201c}}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.45 system-ui,Arial,sans-serif}
header{display:flex;justify-content:space-between;align-items:center;gap:10px;max-width:560px;margin:0 auto;padding:16px 14px 8px}
main{max-width:560px;margin:0 auto;padding:6px 14px 50px}h1{font-size:22px;margin:0}h2{font-size:17px;margin:0 0 10px}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:16px;margin-bottom:12px}
.clock{font:700 44px/1.1 ui-monospace,Menlo,monospace;letter-spacing:1px}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:12px;margin-top:14px}.grid small{display:block;color:var(--mute);font-size:13px}.grid b{word-break:break-word}
.pill{padding:4px 12px;border-radius:99px;font-weight:700;font-size:14px;white-space:nowrap}.pill.ok{background:var(--okbg);color:var(--ok)}.pill.warn{background:var(--warnbg);color:var(--warn)}.pill.bad{background:var(--badbg);color:var(--bad)}
label{display:block;font-size:14px;color:var(--mute);margin:12px 0 4px}label.chk{display:flex;gap:8px;align-items:center;margin:8px 0}
input[type=text],input[type=password],input[type=number]{width:100%;padding:11px 12px;font-size:17px;border:1px solid var(--line);border-radius:10px;background:var(--bg);color:var(--ink)}
:focus-visible{outline:3px solid var(--ok);outline-offset:2px}
.btn{width:100%;padding:13px;margin-top:8px;border:0;border-radius:10px;font:700 16px system-ui,Arial;cursor:pointer;background:var(--okbg);color:var(--ok)}
.btn.main{background:var(--ok);color:var(--bg)}.btn.red{background:var(--badbg);color:var(--bad)}.btn:disabled{opacity:.6}
.two{display:grid;grid-template-columns:1fr 1fr;gap:8px}.chips{display:flex;gap:8px;margin-top:8px}
.chip{flex:1;padding:8px;border:1px solid var(--line);border-radius:99px;background:none;color:var(--ink);font-size:14px;cursor:pointer}
.row{display:flex;gap:12px;align-items:baseline;padding:8px 0;border-top:1px solid var(--line)}.row:first-child{border-top:0}
.row b{font-variant-numeric:tabular-nums}.row span{flex:1}.row small{color:var(--mute)}
.nets{display:grid;gap:6px;margin:8px 0}.net{display:flex;justify-content:space-between;gap:8px;padding:10px 12px;border:1px solid var(--line);border-radius:10px;background:none;color:var(--ink);font-size:16px;cursor:pointer;text-align:left}
.net small{color:var(--mute)}.mute{color:var(--mute)}.small{font-size:13px}
.link{background:none;border:0;color:var(--mute);text-decoration:underline;padding:10px 0;cursor:pointer;font-size:14px}
#toast{position:fixed;left:50%;bottom:18px;transform:translate(-50%,80px);background:var(--ink);color:var(--bg);padding:11px 18px;border-radius:10px;font-weight:700;transition:.25s;max-width:90%;opacity:0;pointer-events:none}
#toast.show{transform:translate(-50%,0);opacity:1}#toast.bad{background:#b3382c;color:#fff}
</style></head><body>
<header><h1>Pill Dispenser</h1><span id="state" class="pill">...</span></header>
<main>
<section class="card"><div id="time" class="clock">--:--:--</div><div id="date" class="mute">Clock not set yet</div>
<div class="grid"><div><small>Wi-Fi</small><b id="wifi">-</b></div><div><small>IP address</small><b id="ip">-</b></div>
<div><small>Server</small><b id="srv">-</b></div><div><small>Next dose</small><b id="next">-</b></div></div></section>
<section class="card"><h2>Schedule</h2><div id="sched"><p class="mute">Loading...</p></div></section>
<section class="card"><h2>Motor control</h2>
<label for="steps">Steps (1 to 4096, 4096 = one full turn)</label><input id="steps" type="number" inputmode="numeric" min="1" max="4096" value="2048">
<div class="chips"><button class="chip" onclick="setSteps(1024)">1/4 turn</button><button class="chip" onclick="setSteps(2048)">1/2 turn</button><button class="chip" onclick="setSteps(4096)">Full turn</button></div>
<div class="two"><button class="btn" onclick="mv(1)">Rotate forward</button><button class="btn" onclick="mv(-1)">Rotate reverse</button></div>
<div class="two"><button class="btn red" onclick="act('/stop')">Stop motor</button><button class="btn main" onclick="act('/taken')">Pills taken</button></div></section>
<section class="card"><h2>Wi-Fi settings</h2>
<p class="mute">Connected network: <b id="cur">-</b></p>
<button class="btn" id="scanBtn" onclick="scan()">Scan for networks</button><div id="nets" class="nets"></div>
<form onsubmit="save(event)"><label for="ssid">Network name (SSID)</label><input id="ssid" type="text" maxlength="32" autocomplete="off" autocapitalize="off" required>
<label for="pass">Password</label><input id="pass" type="password" maxlength="63" autocomplete="new-password" placeholder="Leave empty for an open network">
<label class="chk"><input type="checkbox" onchange="$('pass').type=this.checked?'text':'password'"> Show password</label>
<button class="btn main">Save and connect</button></form>
<button class="link" onclick="forget()">Use the built-in default network</button>
<p class="mute small">2.4 GHz networks only. If the connection fails, this page stays available on the PillDispenser Wi-Fi, so you can try again.</p></section>
</main><div id="toast" role="status"></div>
<script>
const $=id=>document.getElementById(id),D=['Su','Mo','Tu','We','Th','Fr','Sa'];
const esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
let last=null;
function toast(m,bad){const t=$('toast');t.textContent=m;t.className='show'+(bad?' bad':'');clearTimeout(toast.h);toast.h=setTimeout(()=>t.className='',3500)}
async function call(u,o){const r=await fetch(u,o),x=await r.text();if(!r.ok)throw new Error(x||'Request failed');return x}
async function act(u){try{toast(await call(u))}catch(e){toast(e.message,1)}}
function setSteps(n){$('steps').value=n}
function mv(d){const s=+$('steps').value;if(!Number.isInteger(s)||s<1||s>4096){toast('Steps must be 1 to 4096',1);return}act('/move?steps='+s+'&dir='+d)}
async function up(){try{const d=await(await fetch('/status')).json();last=d;
 $('time').textContent=d.time?d.time.slice(11):'--:--:--';$('date').textContent=d.time?d.time.slice(0,10):'Clock not set yet';
 const s=$('state');s.textContent=d.alert?'Take: '+d.dose:d.status;s.className='pill '+(d.alert||d.moving?'warn':'ok');
 const w=d.wifi;$('wifi').textContent=w.connected?w.ssid+' ('+w.rssi+' dBm)':'Not connected';$('ip').textContent=w.connected?w.ip:'-';
 $('cur').textContent=w.connected?w.ssid:'none (trying '+w.saved+')';$('srv').textContent=d.server;$('next').textContent=d.next||'Nothing more today'}
 catch(e){const s=$('state');s.textContent='Offline';s.className='pill bad'}}
async function sched(){try{const d=await(await fetch('/schedule')).json();
 $('sched').innerHTML=d.length?d.map(x=>'<div class="row"><b>'+x.time+'</b><span>'+esc(x.name)+'</span><small>'+(x.days==127?'Every day':D.filter((_,i)=>x.days>>i&1).join(' '))+'</small></div>').join(''):'<p class="mute">No doses downloaded yet.</p>'}catch(e){}}
async function scan(){const b=$('scanBtn');b.disabled=true;$('nets').innerHTML='<p class="mute">Scanning...</p>';
 try{for(let i=0;i<10;i++){const d=await(await fetch('/scan')).json();if(d.networks){show(d.networks);b.disabled=false;return}await new Promise(r=>setTimeout(r,1200))}}catch(e){}
 $('nets').innerHTML='<p class="mute">Scan failed. Try again.</p>';b.disabled=false}
function show(n){const m={};n.forEach(x=>{if(x.ssid&&(!m[x.ssid]||x.rssi>m[x.ssid].rssi))m[x.ssid]=x});
 const l=Object.values(m).sort((a,b)=>b.rssi-a.rssi);
 $('nets').innerHTML=l.length?l.map(x=>'<button type="button" class="net" data-s="'+esc(x.ssid)+'">'+esc(x.ssid)+'<small>'+x.rssi+' dBm'+(x.open?'':' secured')+'</small></button>').join(''):'<p class="mute">No networks found.</p>'}
$('nets').onclick=e=>{const b=e.target.closest('button');if(b){$('ssid').value=b.dataset.s;$('pass').focus()}};
async function save(e){e.preventDefault();const ssid=$('ssid').value.trim(),pw=$('pass').value;
 if(pw&&pw.length<8){toast('Password must be 8 or more characters',1);return}
 try{await call('/wifi',{method:'POST',body:new URLSearchParams({ssid:ssid,pass:pw})})}catch(x){toast(x.message,1);return}
 toast('Saved. Connecting...');$('pass').value='';
 for(let i=0;i<10;i++){await new Promise(r=>setTimeout(r,2000));await up();if(last&&last.wifi.connected&&last.wifi.ssid===ssid){toast('Connected to '+ssid);return}}
 toast('Not connected yet. Check the name and password.',1)}
async function forget(){if(!confirm('Forget the saved network and use the built-in default?'))return;try{toast(await call('/wifi/forget',{method:'POST'}))}catch(e){toast(e.message,1)}}
up();sched();setInterval(up,1500);setInterval(sched,30000);
</script></body></html>
)rawliteral";

// Settings page served by the ESP32 in setup mode.
#pragma once
#include <Arduino.h>

static const char PORTAL_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="cs"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>E-ink dashboard</title>
<style>
body{font-family:system-ui,sans-serif;margin:0;padding:16px;background:#f4f4f4;color:#111;max-width:720px;margin:auto}
h1{font-size:22px}h2{font-size:17px;margin:24px 0 8px}
section{background:#fff;border-radius:10px;padding:12px 14px;margin-bottom:12px}
label{display:block;font-size:13px;color:#555;margin-top:8px}
input,select{width:100%;box-sizing:border-box;padding:9px;font-size:16px;border:1px solid #bbb;border-radius:6px}
.row{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.board{border-top:1px solid #ddd;padding-top:8px;margin-top:10px}
.board:first-of-type{border-top:0;margin-top:0;padding-top:0}
.b4{display:grid;grid-template-columns:2fr 1fr 1fr auto;gap:6px;align-items:end}
button{padding:10px 14px;font-size:15px;border:0;border-radius:6px;background:#111;color:#fff}
button.sec{background:#ddd;color:#111}
.opts button{display:block;width:100%;text-align:left;margin-top:6px;background:#eef;color:#111}
.hint{font-size:13px;color:#666}
#msg{position:sticky;bottom:0;background:#111;color:#fff;padding:10px;border-radius:6px;display:none}
</style></head><body>
<h1>E-ink dashboard – nastavení</h1>

<section><h2>Wi-Fi</h2>
<label>Síť</label><input id="wifiSsid" list="nets" autocomplete="off"><datalist id="nets"></datalist>
<label>Heslo</label><input id="wifiPass" type="password" autocomplete="off">
<p class="hint" id="passHint"></p>
</section>

<section><h2>Počasí</h2>
<label>Název místa</label><input id="place">
<div class="row"><div><label>Zeměpisná šířka</label><input id="lat" inputmode="decimal"></div>
<div><label>Zeměpisná délka</label><input id="lon" inputmode="decimal"></div></div>
</section>

<section><h2>Časy</h2>
<div class="row">
<div><label>Obnovovat každých (min)</label><input id="refreshMin" type="number" min="1" max="120"></div>
<div><label>Ranní spoje Po–Pá do (hod.)</label><input id="morningEndHour" type="number" min="0" max="24"></div>
<div><label>Noční pauza od (hod.)</label><input id="nightStartHour" type="number" min="0" max="23"></div>
<div><label>Noční pauza do (hod.)</label><input id="nightEndHour" type="number" min="0" max="23"></div>
<div><label>Plný refresh nejpozději po (částečných)</label><input id="maxPartial" type="number" min="0" max="60"></div>
<div><label><input id="showClock" type="checkbox" style="width:auto"> Hodiny (překreslují se každou minutu)</label></div>
<div><label>Vzhled</label><select id="look"><option value="0">Klasický</option><option value="1">Widgety</option><option value="2">Časová osa</option></select></div>
</div>
<p class="hint">Kratší interval = aktuálnější odjezdy, ale baterie vydrží méně.</p>
</section>

<section><h2>Ranní spoje (pracovní dny)</h2><div id="morning"></div></section>
<section><h2>Odpoledne, večer a víkend</h2><div id="other"></div></section>
<p class="hint">Zastávka: název jako v IDOS (např. „Vlhká“). Nástupiště: číslo sloupku, 0 = všechna.
Linky: čárkou oddělené, prázdné = všechny. „Najít“ ukáže nástupiště a linky (funguje, když je zařízení připojené k Wi-Fi).</p>

<button onclick="save()">Uložit a restartovat</button>
<div id="msg"></div>

<script>
const N=3;
function boardHtml(group,i){return `<div class="board">
<label>Nadpis (např. Vlhká → Hlavní nádraží)</label><input id="${group}${i}title">
<div class="b4"><div><label>Zastávka</label><input id="${group}${i}stop"></div>
<div><label>Nástupiště</label><input id="${group}${i}platform" type="number" min="0"></div>
<div><label>Linky</label><input id="${group}${i}lines"></div>
<button class="sec" onclick="lookup('${group}',${i})">Najít</button></div>
<div class="opts" id="${group}${i}opts"></div></div>`}
for(const g of ['morning','other']){let h='';for(let i=0;i<N;i++)h+=boardHtml(g,i);document.getElementById(g).innerHTML=h}
const $=id=>document.getElementById(id);
function msg(t){$('msg').textContent=t;$('msg').style.display='block'}
async function load(){
 const s=await (await fetch('/api/settings')).json();
 for(const k of ['wifiSsid','place','lat','lon','refreshMin','morningEndHour','nightStartHour','nightEndHour','maxPartial'])$(k).value=s[k];
 $('showClock').checked=s.showClock;
 $('look').value=String(s.look||0);
 $('passHint').textContent=s.wifiPassSet?'Heslo je uložené. Nech pole prázdné, pokud ho nechceš měnit.':'';
 for(const g of ['morning','other'])for(let i=0;i<N;i++){const b=(s[g]||[])[i]||{};
  for(const f of ['title','stop','platform','lines'])$(g+i+f).value=b[f]??''}
 try{const n=await (await fetch('/api/scan')).json();$('nets').innerHTML=n.map(x=>`<option value="${x}">`).join('')}catch(e){}
}
async function lookup(g,i){
 const stop=$(g+i+'stop').value.trim();if(!stop)return;
 const box=$(g+i+'opts');box.textContent='Hledám…';
 try{const r=await (await fetch('/api/lookup?stop='+encodeURIComponent(stop))).json();
  if(r.error){box.textContent=r.error;return}
  box.innerHTML='';
  for(const st of r)for(const sg of st.signs){const b=document.createElement('button');
   b.textContent=`${st.name} · nástupiště ${sg.number} ${sg.description} · linky ${sg.lines.join(', ')}`;
   b.onclick=()=>{$(g+i+'stop').value=st.name.replace(/^Brno, /,'');$(g+i+'platform').value=sg.number;box.innerHTML=''};
   box.appendChild(b)}
  if(!box.children.length)box.textContent='Nic nenalezeno (v noci nemusí být vidět všechna nástupiště).';
 }catch(e){box.textContent='Hledání selhalo.'}
}
async function save(){
 const s={};for(const k of ['wifiSsid','wifiPass','place'])s[k]=$(k).value;
 for(const k of ['lat','lon'])s[k]=parseFloat($(k).value.replace(',','.'));
 for(const k of ['refreshMin','morningEndHour','nightStartHour','nightEndHour','maxPartial'])s[k]=parseInt($(k).value);
 s.showClock=$('showClock').checked;
 s.look=parseInt($('look').value);
 for(const g of ['morning','other']){s[g]=[];for(let i=0;i<N;i++)s[g].push({title:$(g+i+'title').value,stop:$(g+i+'stop').value,
  platform:parseInt($(g+i+'platform').value)||0,lines:$(g+i+'lines').value})}
 const r=await fetch('/api/settings',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(s)});
 msg(r.ok?'Uloženo. Displej se za chvíli restartuje a načte odjezdy.':'Uložení selhalo.');
}
load();
</script></body></html>)HTML";

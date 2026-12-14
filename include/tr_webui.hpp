#pragma once

namespace tr {

// ============================================================================
// ONE-SCHEMA OFFLINE WEB DASHBOARD (< 4 KB RAW, ZERO EXTERNAL CDN NEEDED)
// Served by ESP32 at http://192.168.4.1 — auto-syncs browser RTC clock on load
// ============================================================================
static const char TR_WEBUI_HTML[] = R"HTML(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Tiny Rabbit : Nano v3.1</title>
<style>
:root{--bg:#0d1117;--card:#161b22;--bd:#30363d;--fg:#e6edf3;--mut:#8b949e;--acc:#58a6ff;--ok:#3fb950}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--fg);font:15px/1.5 system-ui,sans-serif;display:flex;flex-direction:column;height:100vh}
header{padding:10px 16px;background:var(--card);border-bottom:1px solid var(--bd);display:flex;justify-content:space-between;align-items:center}
.badge{font-size:12px;padding:3px 8px;border-radius:12px;background:#1f6feb33;color:var(--acc);border:1px solid #1f6feb66}
main{flex:1;overflow-y:auto;padding:14px;max-width:860px;width:100%;margin:0 auto}
.msg{margin:8px 0;padding:10px 14px;border-radius:12px;background:var(--card);border:1px solid var(--bd)}
.msg.u{background:#1f6feb22;border-color:#1f6feb55;margin-left:15%}
.meta{font-size:12px;color:var(--mut);margin-bottom:4px}
footer{padding:10px;background:var(--card);border-top:1px solid var(--bd);display:flex;gap:8px;max-width:860px;width:100%;margin:0 auto}
input,select,button{background:var(--bg);color:var(--fg);border:1px solid var(--bd);border-radius:8px;padding:9px 12px;font:inherit}
input{flex:1}button{background:var(--acc);color:#000;font-weight:600;cursor:pointer;border:none}
#panel{display:none;padding:12px 16px;background:var(--card);border-bottom:1px solid var(--bd);gap:10px;flex-wrap:wrap}
#panel.open{display:flex}
</style></head><body>
<header>
  <div><b>Tiny Rabbit : Nano</b> <span class="badge" id="st">v3.1 Offline</span></div>
  <button onclick="document.getElementById('panel').classList.toggle('open')">Settings</button>
</header>
<div id="panel">
  <label>Style <select id="style"><option value="0">Buddy</option><option value="1">Engineer</option><option value="2">Teacher</option></select></label>
  <label>Quant <select id="quant"><option value="2">1.58-bit Turbo</option><option value="4">4-bit Balanced</option><option value="8">8-bit Precision</option></select></label>
  <button onclick="syncSettings()">Save</button>
  <button onclick="mcpCall('memory.rollback')" style="background:#f85149;color:#fff">Rollback Epoch</button>
</div>
<main id="chat"><div class="msg"><div class="meta">Tiny Rabbit : Nano (AKM)</div>Ready offline. Ask math, teach facts (<code>learn key = value</code>), or test TINY-MCP.</div></main>
<footer>
  <input id="q" placeholder="Ask anything (English / Hinglish)..." onkeydown="if(event.key==='Enter')send()">
  <button onclick="send()">Send</button>
</footer>
<script>
const chat=document.getElementById('chat');
function add(cls,meta,txt){const d=document.createElement('div');d.className='msg '+cls;d.innerHTML='<div class="meta">'+meta+'</div>'+txt.replace(/</g,'&lt;');chat.appendChild(d);chat.scrollTop=chat.scrollHeight;}
async function send(){const i=document.getElementById('q'),v=i.value.trim();if(!v)return;i.value='';add('u','You',v);
  const r=await fetch('/api/ask',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({query:v})});
  const j=await r.json();const m='Gear '+j.gear+(j.enhanced?' • Understood as: '+j.cleaned:'');add('',m,j.reply);}
async function mcpCall(m){const r=await fetch('/mcp',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({jsonrpc:'2.0',method:m,id:1})});add('','TINY-MCP '+m,await r.text());}
async function syncSettings(){await fetch('/api/settings',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({style:+document.getElementById('style').value,quant:+document.getElementById('quant').value})});add('','System','Settings updated.');}
fetch('/api/time',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({unix:Math.floor(Date.now()/1000)})}).catch(()=>{});
</script></body></html>)HTML";

} // namespace tr

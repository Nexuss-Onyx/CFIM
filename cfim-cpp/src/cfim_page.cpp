// cfim_page.cpp — the demo page embedded as a C string (single binary, no external
// assets: the sandboxed preview iframe must work with zero network access).
#include <string>

// Single-page app. Pure vanilla JS + inline CSS + inline SVG; no external calls
// except this server's own /api/cf.
const char* CFIM_PAGE_HTML = R"HTML(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>CFIM — Counterfactual Decision Engine</title>
<style>
:root{--bg:#0b1220;--card:#121b2e;--card2:#0e1626;--ink:#e8eefc;--mut:#8fa3c8;--acc:#5ac8fa;--ok:#39d98a;--warn:#ffb84d;--line:#233250}
*{box-sizing:border-box}
body{margin:0;font:16px/1.55 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;background:var(--bg);color:var(--ink)}
.wrap{max-width:1000px;margin:0 auto;padding:28px 20px 80px}
header{display:flex;flex-wrap:wrap;align-items:baseline;gap:14px;margin-bottom:6px}
h1{font-size:26px;margin:0;letter-spacing:-.5px}
h1 .b{color:var(--acc)}
.sub{color:var(--mut);font-size:14px}
.badge{display:inline-flex;align-items:center;gap:6px;background:rgba(57,217,138,.12);border:1px solid rgba(57,217,138,.4);color:var(--ok);font-size:12.5px;padding:3px 10px;border-radius:999px;font-weight:600}
.badge .dot{width:7px;height:7px;border-radius:50%;background:var(--ok);box-shadow:0 0 8px var(--ok)}
.grid{display:grid;grid-template-columns:340px 1fr;gap:18px;margin-top:18px}
@media(max-width:860px){.grid{grid-template-columns:1fr}}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:18px}
label{display:block;font-size:13px;color:var(--mut);margin:14px 0 6px;font-weight:600;text-transform:uppercase;letter-spacing:.4px}
input[type=number],select{width:100%;padding:10px 12px;border-radius:10px;border:1px solid var(--line);background:var(--card2);color:var(--ink);font-size:15px}
input[type=number]:focus,select:focus{outline:2px solid var(--acc);border-color:transparent}
.row{display:grid;grid-template-columns:1fr 1fr;gap:10px}
button{width:100%;margin-top:18px;padding:13px;border:0;border-radius:10px;background:linear-gradient(135deg,#37a6e8,#5ac8fa);color:#04121f;font-size:16px;font-weight:700;cursor:pointer;transition:filter .15s}
button:hover{filter:brightness(1.1)}
.preset{margin-top:16px;display:grid;gap:8px}
.preset button{margin:0;padding:9px;font-size:13px;background:var(--card2);color:var(--mut);border:1px solid var(--line);font-weight:600;text-align:left}
.preset button:hover{color:var(--ink);border-color:var(--acc)}
.res-head{display:flex;justify-content:space-between;align-items:baseline;flex-wrap:wrap;gap:8px}
.big{font-size:30px;font-weight:800;letter-spacing:-.5px}
.big .u{font-size:15px;color:var(--mut);font-weight:600}
.range{color:var(--acc);font-weight:700}
.chips{display:flex;flex-wrap:wrap;gap:8px;margin:12px 0}
.chip{background:var(--card2);border:1px solid var(--line);border-radius:9px;padding:6px 11px;font-size:13px}
.chip b{color:var(--ink)}
.chip span{color:var(--mut)}
svg{display:block;margin-top:14px}
.n{color:var(--mut);font-size:13.5px}
.warnbox{border-color:rgba(255,184,77,.45);background:rgba(255,184,77,.07);border-radius:12px;padding:12px 14px;margin-top:14px;font-size:14px}
.warnbox b{color:var(--warn)}
.footer{margin-top:26px;color:var(--mut);font-size:13px;line-height:1.6}
.ans{min-height:420px}
.placeholder{color:var(--mut);font-size:14.5px;padding-top:120px;text-align:center}
.spin{opacity:.55;pointer-events:none}
</style>
</head>
<body>
<div class="wrap">
<header>
  <h1>CFIM <span class="b">Decision Engine</span></h1>
  <span class="badge"><span class="dot"></span> certified engine · measured error ≤ %%CERT%% units (95% of queries)</span>
</header>
<div class="sub">Ask &ldquo;what would have happened&rdquo; questions and get certified answers in microseconds — from the exact theory, compiled to C++.</div>

<div class="grid">
  <div>
    <div class="card">
      <label>Question type</label>
      <select id="mode">
        <option value="0" selected>This exact segment — full evidence (market, price, revenue observed)</option>
        <option value="1">This segment — partial evidence (market observed, price &amp; revenue unknown)</option>
        <option value="2">A whole population — planning question</option>
      </select>

      <label>What we observed</label>
      <div class="row">
        <div><label style="text-transform:none">Market index (Z)</label><input type="number" id="z" value="0.4" step="0.05"></div>
        <div><label style="text-transform:none">Price set (X)</label><input type="number" id="x" value="0.75" step="0.05"></div>
      </div>
      <div class="row">
        <div><label style="text-transform:none">Revenue (Y)</label><input type="number" id="y" value="1.1" step="0.05"></div>
      </div>

      <label>What we ask</label>
      <div class="row">
        <div>
          <select id="ivar">
            <option value="1" selected>Change price (X) to</option>
            <option value="0">Change market (Z) to</option>
          </select>
        </div>
        <div><input type="number" id="a" value="1.8" step="0.05"></div>
      </div>

      <button onclick="ask()">Answer the what-if</button>

      <div class="preset">
        <button onclick="fill(0.4,0.75,1.1,1,1.8,0)">&bull; Would a 10% higher price have lifted this segment?</button>
        <button onclick="fill(-1.2,0.75,1.1,1,1.8,0)">&bull; The recession scenario: market crashes to −1.2</button>
        <button onclick="fill(0.4,0.75,1.1,0,1.4,0)">&bull; Booming market: Z rises to 1.4 — same segment</button>
        <button onclick="fill(1.2,0.5,1.0,1,6.5,0)">&bull; Extreme ask: charge 6.5 — far outside anything observed</button>
        <button onclick="fill(-1.2,0.0,1.5,1,2.9,2)">&bull; Planning: recession market, premium reprice</button>
      </div>
    </div>
  </div>

  <div class="card ans" id="anscard">
    <div class="placeholder" id="ph">Set up a question on the left and press<br>&ldquo;Answer the what-if&rdquo;.</div>
  </div>
</div>

<div class="footer">
CFIM = Causal Flow Identification &amp; Intervention Model. The engine answers counterfactual queries by
abduction–action–prediction on a certified structural model; answers inside the support region carry a
measured error guarantee, answers outside it are flagged as extrapolations rather than silently returned.
This page is served by a single dependency-free C++ binary (<code>cfim_server</code>).
</div>
</div>

<script>
function fill(z,x,y,ivar,a,mode){document.getElementById('z').value=z;document.getElementById('x').value=x;
document.getElementById('y').value=y;document.getElementById('ivar').value=ivar;
document.getElementById('a').value=a;document.getElementById('mode').value=mode;ask();}
function esc(s){return String(s).replace(/&/g,'&amp;').replace(/</g,'&lt;');}
function histSVG(h,lo,hi,q05,q95,fac){
  var W=560,H=170,L=46,R=12,T=14,B=30;
  var w=W-L-R,hh=H-T-B;
  var mn=Math.min(lo,q05,fac),mx=Math.max(hi,q95,fac);
  var pad=(mx-mn)*0.08+1e-9;mn-=pad;mx+=pad;
  function X(v){return L+w*(v-mn)/(mx-mn);}
  var n=h.length,mxh=Math.max.apply(null,h);
  var bars='';
  for(var i=0;i<n;i++){
    var x0=lo+(hi-lo)*i/n,x1=lo+(hi-lo)*(i+1)/n;
    var bh=hh*h[i]/(mxh||1);
    bars+='<rect x="'+X(x0).toFixed(1)+'" y="'+(T+hh-bh).toFixed(1)+'" width="'+Math.max(0,X(x1)-X(x0)-1.5).toFixed(1)+'" height="'+bh.toFixed(1)+'" fill="rgba(90,200,250,.45)"/>';
  }
  var s='<svg width="'+W+'" height="'+H+'" viewBox="0 0 '+W+' '+H+'">';
  s+=bars;
  // 90% interval band
  s+='<rect x="'+X(q05).toFixed(1)+'" y="'+T+'" width="'+(X(q95)-X(q05)).toFixed(1)+'" height="'+hh+'" fill="rgba(57,217,138,.10)"/>';
  s+='<line x1="'+X(q05).toFixed(1)+'" y1="'+T+'" x2="'+X(q05).toFixed(1)+'" y2="'+(T+hh)+'" stroke="#39d98a" stroke-dasharray="4 3"/>';
  s+='<line x1="'+X(q95).toFixed(1)+'" y1="'+T+'" x2="'+X(q95).toFixed(1)+'" y2="'+(T+hh)+'" stroke="#39d98a" stroke-dasharray="4 3"/>';
  // factual reference
  s+='<line x1="'+X(fac).toFixed(1)+'" y1="'+T+'" x2="'+X(fac).toFixed(1)+'" y2="'+(T+hh)+'" stroke="#ffb84d" stroke-width="2"/>';
  s+='<text x="'+X(fac).toFixed(1)+'" y="'+(T-2)+'" fill="#ffb84d" font-size="11" text-anchor="middle">factual</text>';
  // axes labels
  s+='<text x="'+L+'" y="'+(H-8)+'" fill="#8fa3c8" font-size="11">'+mn.toFixed(2)+'</text>';
  s+='<text x="'+(W-R)+'" y="'+(H-8)+'" fill="#8fa3c8" font-size="11" text-anchor="end">'+mx.toFixed(2)+'</text>';
  s+='<text x="'+(W/2)+'" y="'+(H-8)+'" fill="#8fa3c8" font-size="11" text-anchor="middle">revenue (Y)</text>';
  return s+'</svg>';
}
function ask(){
  var g=function(id){return document.getElementById(id).value;};
  var url='/api/cf?mode='+g('mode')+'&z='+g('z')+'&x='+g('x')+'&y='+g('y')+'&ivar='+g('ivar')+'&a='+g('a');
  var card=document.getElementById('anscard');
  card.innerHTML='<div class="placeholder">computing…</div>';
  fetch(url).then(function(r){return r.json();}).then(function(j){render(j);})
  .catch(function(e){card.innerHTML='<div class="placeholder">server unreachable</div>';});
}
function render(j){
  var card=document.getElementById('anscard');
  if(!j.ok){
    var m=esc(j.message||'query rejected');
    card.innerHTML='<div class="warnbox"><b>Out of certified territory.</b><br>'+m+
      '<div class="n" style="margin-top:8px">The engine refuses to invent an answer outside the region where it was validated. '+
      'The certified territory spans roughly &minus;4 to +4 on each observed quantity; bring the scenario back into that region for a certified answer.</div></div>';
    return;
  }
  var q=j.mode===2?'the whole population':'this exact segment';
  var head='<div class="res-head"><div><div class="n">'+(j.regime||'')+'</div>'+
    '<div class="big">'+j.q50.toFixed(3)+' <span class="u">units</span></div>'+
    '<div>likely range <span class="range">'+j.q05.toFixed(2)+' – '+j.q95.toFixed(2)+'</span> (90%)</div></div>'+
    '<div class="chip"><span>answered in</span> <b>'+(j.latency_us<1000?j.latency_us.toFixed(1)+' &micro;s':(j.latency_us/1000).toFixed(1)+' ms')+'</b></div></div>';
  var chips='<div class="chips">'+
    chip('mean',j.mean.toFixed(3))+chip('median',j.q50.toFixed(3))+
    chip('best case (95th)',j.q95.toFixed(3))+chip('worst case (5th)',j.q05.toFixed(3))+
    chip('certified error &le;',j.cert.toFixed?j.cert.toFixed(3):j.cert)+
    chip('particles',j.n_particles)+'</div>';
  var svg=histSVG(j.hist,j.hist_lo,j.hist_hi,j.q05,j.q95,j.factual_y);
  var warn='';
  if(!j.in_support){
    warn='<div class="warnbox"><b>Extrapolation outside certified support.</b> The numbers above are the model&rsquo;s honest best guess, '+
    'but this scenario sits outside the data region where the engine&rsquo;s guarantees were measured. Use for exploration, not for commitments.</div>';
  }
  card.innerHTML=head+chips+svg+warn;
}
function chip(k,v){return '<div class="chip"><span>'+k+'</span> <b>'+v+'</b></div>';}
</script>
</body>
</html>)HTML";

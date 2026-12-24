#include "relay.h"

static const char* kLoginHtml1 = R"HTML(<!doctype html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="robots" content="noindex, nofollow">
<title>Console</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Crect width='32' height='32' rx='8' fill='%230969da'/%3E%3Cg stroke='%23ffffff' stroke-width='2.6' stroke-linecap='round' stroke-linejoin='round' fill='none'%3E%3Cpath d='M8 12.5h14m0 0-3.6-3.6m3.6 3.6-3.6 3.6'/%3E%3Cpath d='M24 19.5H10m0 0 3.6 3.6M10 19.5l3.6-3.6'/%3E%3C/g%3E%3C/svg%3E">
<style>
*{box-sizing:border-box}
html,body{height:100%}
body{margin:0;display:flex;align-items:center;justify-content:center;background:#f6f8fa;
 font-family:-apple-system,BlinkMacSystemFont,"Segoe UI","Noto Sans",Helvetica,Arial,sans-serif;
 font-size:14px;color:#1f2328}
.box{width:100%;max-width:320px;padding:24px}
h1{margin:0 0 18px;font-size:16px;font-weight:600;text-align:center;color:#24292f}
.logo{display:flex;align-items:center;justify-content:center;margin-bottom:14px}
.logo .mark{width:38px;height:38px;border-radius:10px;background:#0969da;color:#fff;display:flex;align-items:center;justify-content:center;box-shadow:0 1px 3px rgba(9,105,218,.35)}
.card{background:#fff;border:1px solid #d0d7de;border-radius:6px;padding:16px}
label{display:block;font-size:12px;font-weight:600;margin-bottom:5px}
input{width:100%;padding:5px 10px;font:inherit;font-size:14px;line-height:20px;color:#1f2328;
 background:#fff;border:1px solid #d0d7de;border-radius:6px;outline:none}
input:focus{border-color:#0969da;box-shadow:0 0 0 3px rgba(9,105,218,.3)}
button{margin-top:14px;width:100%;padding:6px 12px;font:inherit;font-size:13px;font-weight:500;
 color:#fff;background:#1f883d;border:1px solid rgba(31,35,40,.15);border-radius:6px;cursor:pointer}
button:hover{background:#1a7f37}
button:disabled{opacity:.6;cursor:default}
.err{min-height:16px;margin-top:8px;font-size:12px;color:#cf222e}
</style>
</head>
<body>
<div class="box">
  <div class="logo"><span class="mark"><svg viewBox='0 0 32 32' width='13' height='13' fill='none' stroke='currentColor' stroke-width='3.2' stroke-linecap='round' stroke-linejoin='round' aria-hidden='true'><path d='M7 12h15m0 0-4-4m4 4-4 4'/><path d='M25 20H10m0 0 4 4m-4-4 4-4'/></svg></span></div>
  <h1>Console</h1>
  <div class="card">
    <form id="lf" autocomplete="off">
      <label for="pw">密码</label>
      <input type="password" id="pw" autocomplete="current-password" autofocus>
      <button type="submit" id="go">登录</button>
    </form>
    <div class="err" id="err"></div>
  </div>
</div>
<script src="/hash.js"></script>
<script src="/login.js"></script>
</body>
</html>
)HTML";
static const char* kLoginJs1 = R"HTML((function () {
  'use strict';

  var pw = document.getElementById('pw');
  var btn = document.getElementById('go');
  var err = document.getElementById('err');

  function fail(msg) {
    err.textContent = msg || '密码错误或登录暂不可用';
    btn.disabled = false;
  }

  function submit() {
    var pass = pw.value;
    if (!pass) return;
    err.textContent = '';
    btn.disabled = true;

    fetch('/api/auth', { credentials: 'same-origin', headers: { 'Accept': 'application/json' } })
      .then(function (r) { return r.json(); })
      .then(function (a) {
        if (!a || !a.salt || !a.nonce) {
          fail('登录不可用');
          return;
        }
        var proof = sha256Hex(a.nonce + kdfHash(a.salt, pass));
        return fetch('/api/login', {
          method: 'POST',
          credentials: 'same-origin',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ nonce: a.nonce, proof: proof })
        }).then(function (r) {
          if (r.status === 200) {
            location.replace('/');
          } else {
            fail();
          }
        });
      })
      .catch(function () {
        fail('网络错误');
      });
  }

  document.getElementById('lf').addEventListener('submit', function (e) {
    e.preventDefault();
    submit();
  });
})();
)HTML";
static const char* kHashJs1 = R"HTML(/* ---------------- sha-256 / 口令派生 ---------------- */

function sha256Hex(str){
  var K=[0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
         0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
         0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
         0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
         0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
         0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
         0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
         0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2];
  var H=[0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19];
  function ror(x,n){return ((x>>>n)|(x<<(32-n)))>>>0;}
  var bytes=[];
  for(var i=0;i<str.length;i++){
    var c=str.charCodeAt(i);
    if(c<0x80) bytes.push(c);
    else if(c<0x800){ bytes.push(0xc0|(c>>6),0x80|(c&63)); }
    else if(c<0xd800||c>=0xe000){ bytes.push(0xe0|(c>>12),0x80|((c>>6)&63),0x80|(c&63)); }
    else {
      i++;
      var c2=str.charCodeAt(i);
      var cp=0x10000+((c-0xd800)<<10)+(c2-0xdc00);
      bytes.push(0xf0|(cp>>18),0x80|((cp>>12)&63),0x80|((cp>>6)&63),0x80|(cp&63));
    }
  }
  var l=bytes.length;
  bytes.push(0x80);
  while(bytes.length%64!==56) bytes.push(0);
  var hi=Math.floor(l/0x20000000), lo=(l*8)>>>0;
  bytes.push((hi>>>24)&255,(hi>>>16)&255,(hi>>>8)&255,hi&255);
  bytes.push((lo>>>24)&255,(lo>>>16)&255,(lo>>>8)&255,lo&255);
  var w=new Array(64);
  for(var off=0;off<bytes.length;off+=64){
    for(var t=0;t<16;t++){
      w[t]=((bytes[off+t*4]<<24)|(bytes[off+t*4+1]<<16)|(bytes[off+t*4+2]<<8)|bytes[off+t*4+3])>>>0;
    }
    for(var t2=16;t2<64;t2++){
      var x=w[t2-15], y=w[t2-2];
      var s0=(ror(x,7)^ror(x,18)^(x>>>3))>>>0;
      var s1=(ror(y,17)^ror(y,19)^(y>>>10))>>>0;
      w[t2]=(w[t2-16]+s0+w[t2-7]+s1)>>>0;
    }
    var a=H[0],b=H[1],c3=H[2],d=H[3],e=H[4],f=H[5],g=H[6],h=H[7];
    for(var t3=0;t3<64;t3++){
      var S1=(ror(e,6)^ror(e,11)^ror(e,25))>>>0;
      var ch=((e&f)^((~e)&g))>>>0;
      var t1=(h+S1+ch+K[t3]+w[t3])>>>0;
      var S0=(ror(a,2)^ror(a,13)^ror(a,22))>>>0;
      var mj=((a&b)^(a&c3)^(b&c3))>>>0;
      var t4=(S0+mj)>>>0;
      h=g;g=f;f=e;e=(d+t1)>>>0;d=c3;c3=b;b=a;a=(t1+t4)>>>0;
    }
    H[0]=(H[0]+a)>>>0; H[1]=(H[1]+b)>>>0; H[2]=(H[2]+c3)>>>0; H[3]=(H[3]+d)>>>0;
    H[4]=(H[4]+e)>>>0; H[5]=(H[5]+f)>>>0; H[6]=(H[6]+g)>>>0; H[7]=(H[7]+h)>>>0;
  }
  var out='';
  for(var k=0;k<8;k++) out+=('00000000'+H[k].toString(16)).slice(-8);
  return out;
}

function kdfHash(saltHex,password){
  var h=sha256Hex(saltHex+password);
  for(var i=0;i<2000;i++) h=sha256Hex(h+saltHex);
  return h;
}

)HTML";
static const char* kAdminHtml1 = R"HTML(<!doctype html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>AI Relay</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Crect width='32' height='32' rx='8' fill='%230969da'/%3E%3Cg stroke='%23ffffff' stroke-width='2.6' stroke-linecap='round' stroke-linejoin='round' fill='none'%3E%3Cpath d='M8 12.5h14m0 0-3.6-3.6m3.6 3.6-3.6 3.6'/%3E%3Cpath d='M24 19.5H10m0 0 3.6 3.6M10 19.5l3.6-3.6'/%3E%3C/g%3E%3C/svg%3E">
<style>
*{box-sizing:border-box}
:root{
 --bg:#f6f8fa; --panel:#fff; --panel2:#f6f8fa; --panel3:#f3f4f6;
 --text:#1f2328; --muted:#656d76; --border:#d0d7de; --border-soft:#eaeef2; --track:#eaeef2;
 --accent:#0969da; --accent-bg:#ddf4ff; --green:#1a7f37; --green-bg:#dafbe1;
 --red:#cf222e; --red-bg:#ffebe9;
 --primary:#1f883d; --primary-hover:#1a7f37;
 --topbar-bg:#fff; --topbar-fg:#1f2328; --topbar-border:#d0d7de; --topbar-hover:#f3f4f6;
 --on-solid:#fff;
}
:root.theme-dark{
 --bg:#0d1117; --panel:#161b22; --panel2:#1c2128; --panel3:#22272e;
 --text:#e6edf3; --muted:#8b949e; --border:#30363d; --border-soft:#21262d; --track:#30363d;
 --accent:#58a6ff; --accent-bg:#0d2d6b; --green:#3fb950; --green-bg:#0f2f1a;
 --red:#f85149; --red-bg:#3d1418;
 --primary:#238636; --primary-hover:#2ea043;
 --topbar-bg:#161b22; --topbar-fg:#e6edf3; --topbar-border:#30363d; --topbar-hover:#22272e;
 --on-solid:#fff;
}
html,body{height:100%}
body{margin:0;font-family:-apple-system,BlinkMacSystemFont,"Segoe UI","Noto Sans",Helvetica,Arial,sans-serif;
 font-size:14px;line-height:1.5;color:var(--text);background:var(--bg)}
a{color:var(--accent);text-decoration:none}
a:hover{text-decoration:underline}
code,.mono{font-family:ui-monospace,SFMono-Regular,"SF Mono",Menlo,Consolas,"Liberation Mono",monospace;font-size:12px}

.topbar{background:var(--topbar-bg);color:var(--topbar-fg);display:flex;align-items:center;height:48px;
 padding:0 16px;gap:10px;border-bottom:1px solid var(--topbar-border);
 box-shadow:0 1px 2px rgba(27,31,36,.04)}
.topbar .brand{display:flex;align-items:center;gap:8px;font-weight:600;font-size:15px;color:var(--topbar-fg)}
.topbar .mark{width:22px;height:22px;border-radius:6px;background:var(--accent);color:var(--on-solid);display:flex;
 align-items:center;justify-content:center;font-size:12px;font-weight:700}
.topbar .mark svg{display:block}
.topbar .ver{font-size:11px;line-height:16px;color:var(--muted);border:1px solid var(--topbar-border);
 border-radius:2em;padding:0 7px}
.topbar .sp{flex:1}
.topbar .stat{font-size:12px;color:var(--muted);display:flex;align-items:center;gap:6px}
.dot{width:8px;height:8px;border-radius:50%;background:var(--green);display:inline-block}
.topbar button{background:var(--panel);border:1px solid var(--topbar-border);color:var(--topbar-fg);
 border-radius:6px;padding:3px 10px;font-size:12px;cursor:pointer;font-family:inherit}
.topbar button:hover{background:var(--topbar-hover);border-color:var(--accent)}
.topbar .themebtn{display:inline-flex;align-items:center;gap:5px;min-width:62px;justify-content:center}

.tabs{display:flex;gap:2px;background:var(--panel);border-bottom:1px solid var(--border);padding:0 16px;
 overflow-x:auto;overflow-y:hidden;min-height:41px}
.tab{padding:9px 12px;font-size:14px;color:var(--text);cursor:pointer;border-bottom:2px solid transparent;
 margin-bottom:-1px;white-space:nowrap;user-select:none}
.tab:hover{border-bottom-color:var(--border)}
.tab.on{font-weight:600;border-bottom-color:#fd8c73}

.wrap{max-width:1080px;margin:0 auto;padding:24px 16px 64px}
.pagehead{display:flex;align-items:flex-start;gap:12px;margin-bottom:16px;flex-wrap:wrap}
.pagehead h2{margin:0;font-size:20px;font-weight:600}
.pagehead .sub{color:var(--muted);font-size:12px;margin-top:2px}
.pagehead .sp{flex:1}

.card{background:var(--panel);border:1px solid var(--border);border-radius:6px;margin-bottom:16px}
.card-h{display:flex;align-items:center;gap:8px;padding:11px 16px;border-bottom:1px solid var(--border);
 background:var(--panel2);border-radius:6px 6px 0 0;font-weight:600;font-size:14px}
.card-h .sp{flex:1}
.card-b{padding:16px}
.card-b.tight{padding:0}

.btn{display:inline-flex;align-items:center;gap:6px;padding:5px 12px;font-size:12px;font-weight:500;
 line-height:18px;border-radius:6px;border:1px solid rgba(31,35,40,.15);background:var(--panel2);color:var(--text);
 cursor:pointer;font-family:inherit}
.btn:hover{background:var(--panel3)}
.btn.primary{background:var(--primary);border-color:rgba(31,35,40,.15);color:#fff}
.btn.primary:hover{background:var(--primary-hover)}
.btn.danger{color:var(--red)}
.btn.danger:hover{background:var(--red);color:var(--on-solid);border-color:var(--red)}
.btn.sm{padding:3px 8px;font-size:11px}
.btn:disabled{opacity:.6;cursor:default}

table{width:100%;border-collapse:collapse}
th{text-align:left;font-weight:600;font-size:12px;color:var(--muted);padding:8px 12px;
 border-bottom:1px solid var(--border);background:var(--panel2);white-space:nowrap}
td{padding:8px 12px;border-bottom:1px solid var(--border-soft);vertical-align:middle}
tbody tr:last-child td{border-bottom:none}
tbody tr:hover{background:var(--panel2)}
.num{text-align:right;font-variant-numeric:tabular-nums}

.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(190px,1fr));gap:16px;margin-bottom:16px}
.metric{background:var(--panel);border:1px solid var(--border);border-radius:6px;padding:14px 16px}
.metric .k{font-size:12px;color:var(--muted)}
.metric .v{font-size:24px;font-weight:600;margin-top:4px;font-variant-numeric:tabular-nums}
.metric .d{font-size:12px;color:var(--muted);margin-top:2px}

.label{display:inline-block;font-size:11px;font-weight:500;line-height:16px;padding:1px 7px;border-radius:2em;
 border:1px solid var(--border);color:var(--muted);background:var(--panel)}
.label.green{color:var(--green);border-color:rgba(31,136,61,.4);background:var(--green-bg)}
.label.red{color:var(--red);border-color:rgba(207,34,46,.4);background:var(--red-bg)}
.label.blue{color:var(--accent);border-color:rgba(9,105,218,.4);background:var(--accent-bg)}
.label.gray{background:var(--panel2)}

.bar{height:6px;border-radius:3px;background:var(--track);overflow:hidden;min-width:60px;display:flex}
.bar>i{display:block;height:100%;background:var(--accent);border-radius:3px;flex:0 0 auto}
.bar.g>i{background:var(--green)}
.bar>b{display:block;height:100%;background:var(--red);flex:0 0 auto}

.tlsbox{border:1px solid var(--border);border-radius:6px;padding:10px 12px;background:var(--panel2);margin-bottom:12px}
.tlsline{font-size:13px;margin-bottom:6px}
.tlsline.ok{color:var(--green)}
.tlsline.warn{color:#9a6700}
.tlsline.bad{color:var(--red)}
.tlsrow{display:flex;gap:10px;font-size:12px;margin:3px 0}
.tlsrow>span{color:var(--muted);min-width:72px}
.pr-ed{border:1px dashed var(--border);border-radius:6px;padding:8px 10px;margin:4px 0 8px 14px;background:var(--panel2)}
.pr-ed .hint{margin:0 0 6px}
.pr-rule{display:flex;gap:8px;align-items:flex-start;margin:6px 0}
.pr-rule .pr-col{flex:1;min-width:0;display:flex;flex-direction:column;gap:3px}
.pr-rule .pr-col label{font-size:11px;color:var(--muted)}
.pr-rule textarea{width:100%;min-height:46px;font-size:12px;padding:4px 6px}
.pr-ed .pr-add{margin-top:2px}
.updnote{margin-top:8px;max-height:200px;overflow:auto;white-space:pre-wrap;font-size:12px;
 color:var(--muted);background:var(--panel);border:1px solid var(--border);border-radius:6px;padding:8px 10px}
.empty{padding:32px 16px;text-align:center;color:var(--muted);font-size:13px}

.form-row{margin-bottom:14px}
.form-row>label{display:block;font-weight:600;font-size:12px;margin-bottom:5px}
.hint{font-size:12px;color:var(--muted);margin-top:4px}
.pclamp{display:-webkit-box;-webkit-line-clamp:2;-webkit-box-orient:vertical;overflow:hidden;
 white-space:pre-wrap;word-break:break-word;cursor:zoom-in}
.pclamp.open{display:block;-webkit-line-clamp:unset;overflow:visible;cursor:zoom-out}
input[type=text],input[type=password],input[type=number],textarea,select{
 width:100%;padding:5px 10px;font-size:14px;line-height:20px;color:var(--text);background:var(--panel);
 border:1px solid var(--border);border-radius:6px;font-family:inherit;outline:none}
input:focus,textarea:focus{border-color:var(--accent);box-shadow:0 0 0 3px rgba(9,105,218,.3)}
textarea{resize:vertical;min-height:64px;font-family:ui-monospace,Consolas,monospace;font-size:12px}
.check{display:flex;align-items:center;gap:6px;font-size:13px;cursor:pointer}
.check input{width:14px;height:14px;margin:0}
.row2{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.row3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:12px}
@media(max-width:720px){.row2,.row3{grid-template-columns:1fr}}

.apibox{border:1px solid var(--border);border-radius:6px;padding:12px;margin-bottom:10px;background:var(--panel2)}
.apibox .h{display:flex;align-items:center;gap:8px;margin-bottom:10px}
.apibox .h .t{font-weight:600;font-size:12px;color:var(--muted)}
.apibox .h .sp{flex:1}

.modelbox{max-height:320px;overflow:auto;border:1px solid var(--border);border-radius:6px;padding:8px;
 background:var(--panel);margin-top:6px}
.modelbox .check{margin:3px 0;font-size:12px}
.modelbox .check .mono{font-size:12px}
.modelbox input[type=text]{font-size:12px;margin-bottom:6px}
.mrow-wrap{margin:3px 0}
.mrow{display:flex;align-items:center;gap:6px;margin:0}
.mrow label{flex:0 0 52%;overflow:hidden}
.mrow label .mono{display:inline-block;max-width:calc(100% - 20px);overflow:hidden;
 text-overflow:ellipsis;white-space:nowrap;vertical-align:bottom}
.mrow input.alias{flex:1;margin:0;padding:2px 6px;font-size:12px;min-width:80px}
.mrow select.pr-pick{flex:0 0 124px;width:124px;margin:0;padding:2px 6px;font-size:12px}
.mrow .btn.sm{flex:0 0 auto;white-space:nowrap}

.keyline{display:flex;align-items:center;gap:6px}
.keyline code{background:var(--panel2);border:1px solid var(--border);border-radius:6px;padding:1px 6px;color:var(--text)}
.keyline code.keymask{display:inline-block;cursor:pointer;user-select:all;max-width:118px;
 overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.keyline code.keymask.expanded{max-width:200px;white-space:normal;word-break:break-all}

.overlay{position:fixed;inset:0;background:rgba(27,31,36,.5);display:flex;align-items:flex-start;
 justify-content:center;padding:48px 16px;z-index:50;overflow-y:auto}
.modal{background:var(--panel);border-radius:6px;border:1px solid var(--border);width:100%;max-width:640px;
 box-shadow:0 8px 24px rgba(140,149,159,.2)}
.modal .mh{padding:12px 16px;border-bottom:1px solid var(--border);font-weight:600;display:flex;align-items:center}
.modal .mh .sp{flex:1}
.modal .mb{padding:16px;max-height:64vh;overflow-y:auto}
.modal .mf{padding:12px 16px;border-top:1px solid var(--border);display:flex;gap:8px;justify-content:flex-end;
 background:var(--panel2);border-radius:0 0 6px 6px}
)HTML";
static const char* kAdminHtml2 = R"HTML(.x{border:none;background:none;font-size:18px;line-height:1;color:var(--muted);cursor:pointer;padding:2px 4px}

.login{min-height:100vh;display:flex;align-items:center;justify-content:center;padding:24px}
.login .box{width:100%;max-width:340px}
.login .logo{display:flex;align-items:center;justify-content:center;gap:8px;font-size:20px;font-weight:600;margin-bottom:20px}
.login .logo .mark{width:28px;height:28px;border-radius:6px;background:var(--text);color:var(--on-solid);display:flex;
 align-items:center;justify-content:center;font-size:14px;font-weight:700}
.err{color:var(--red);font-size:12px;margin-top:8px;min-height:16px}

.toast{position:fixed;right:16px;bottom:16px;background:var(--text);color:var(--bg);padding:9px 14px;border-radius:6px;
 font-size:13px;z-index:100;box-shadow:0 8px 24px rgba(140,149,159,.3);opacity:0;transform:translateY(8px);
 transition:opacity .18s,transform .18s;pointer-events:none;max-width:360px}
.toast.on{opacity:1;transform:none}
.toast.bad{background:var(--red)}

.logbox{background:#0d1117;color:#c9d1d9;border-radius:6px;padding:12px;font-family:ui-monospace,Consolas,monospace;
 font-size:12px;line-height:1.6;max-height:280px;overflow-y:auto;white-space:pre-wrap;word-break:break-all}
.logbox .t{color:#8b949e}

.seg{display:inline-flex;border:1px solid var(--border);border-radius:6px;overflow:hidden;background:var(--panel)}
.segbtn{border:0;border-right:1px solid var(--border);background:var(--panel);color:var(--text);font-size:12px;
 padding:4px 10px;cursor:pointer;font-family:inherit;white-space:nowrap}
.segbtn:last-child{border-right:0}
.segbtn:hover{background:var(--panel3)}
.segbtn.on{background:var(--accent);color:var(--on-solid)}

.chart{width:100%;height:auto;display:block}
.legend{display:flex;flex-wrap:wrap;gap:12px;margin-bottom:10px;font-size:12px;color:var(--text)}
.legend .lg{display:inline-flex;align-items:center;gap:5px;cursor:pointer;user-select:none}
.legend .lg i{width:9px;height:9px;border-radius:2px;display:inline-block}
.legend .lg.off{opacity:.4}
</style>
</head>
<body>
<div id="app"></div>
<div class="toast" id="toast"></div>
<script src="/hash.js"></script>
<script src="/admin.js"></script>

</body>
</html>
)HTML";
static const char* kAdminJs1 = R"HTML(
var CFG=null, LOGS=[], TAB='overview', MODAL=null, BUSY=false, VER='', RANGE='day';
var TREND_DAYS=14, TREND_OFF=0, TREND_BUSY=false;   // 趋势窗口：7/14/30 天，可向前翻页
var THEME=(function(){ try{ return localStorage.getItem('relay.theme')==='dark'?'dark':'light'; }catch(e){ return 'light'; } })();

function applyTheme(){
  var el=document.documentElement;
  if(!el) return;
  if(THEME==='dark') el.classList.add('theme-dark'); else el.classList.remove('theme-dark');
}
function setTheme(t){
  THEME=(t==='dark')?'dark':'light';
  try{ localStorage.setItem('relay.theme',THEME); }catch(e){}
  applyTheme();
  if(CFG) render();
}
function themeLabel(){ return THEME==='dark'?'暗色':'亮色'; }
function accentHex(){ return THEME==='dark'?'#58a6ff':'#0969da'; }
function chartInk(){
  return THEME==='dark'
    ? {grid:'#30363d',text:'#8b949e',dot:'#161b22'}
    : {grid:'#eaeef2',text:'#656d76',dot:'#fff'};
}
applyTheme();
var RANGE_LABEL={day:'今日',week:'本周',all:'总计'};
var HIDDEN={};
var CHART_COLORS=['#0969da','#1a7f37','#cf222e','#8250df','#bf3989','#9a6700','#1b7c83','#6e7781',
                  '#d4a72c','#0550ae','#116329','#a40e26'];

function esc(s){return String(s==null?'':s).replace(/[&<>"']/g,function(c){
  return {'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c];});}
function fmt(n){n=Number(n||0);return n.toLocaleString('en-US');}
function trimZero(s){s=String(s);return s.indexOf('.')>=0?s.replace(/0+$/,'').replace(/\.$/,''):s;}
function fmtBig(n){
  n=Number(n||0);
  var neg=n<0; n=Math.abs(n); var out;
  if(n<1000) out=String(Math.round(n));
  else if(n<1e6) out=trimZero((n/1e3).toFixed(1))+'K';
  else if(n<1e9) out=trimZero((n/1e6).toFixed(2))+'M';
  else if(n<1e12) out=trimZero((n/1e9).toFixed(2))+'B';
  else out=trimZero((n/1e12).toFixed(2))+'T';
  return (neg?'-':'')+out;
}
function numCell(n){
  n=Number(n||0);
  return '<span title="'+fmt(n)+'">'+fmtBig(n)+'</span>';
}
function pct(x){return Number(x||0).toFixed(1)+'%';}
function clone(o){return JSON.parse(JSON.stringify(o));}
// tokens <-> M（面板按 M 输入，配置仍按 tokens 保存）
function mValue(tokens){
  var m=Number(tokens||0)/1e6;
  return trimZero(m.toFixed(6));
}
function mToTokens(text){
  var v=parseFloat(text);
  if(!isFinite(v)||v<0) v=0;
  return Math.round(v*1e6);
}

function rangeData(r){
  var br=(CFG&&CFG.usage&&CFG.usage.byRange)||{};
  return br[r]||{tokens:0,requests:0,users:[],models:[]};
}
function rangeTabs(){
  var items=[['day','今日'],['week','本周'],['all','总计']];
  return '<div class="seg">'+items.map(function(x){
    return '<button class="segbtn'+(RANGE===x[0]?' on':'')+'" data-range="'+x[0]+'">'+x[1]+'</button>';
  }).join('')+'</div>';
}

function niceMax(v){
  if(v<=0) return 1;
  var pow=Math.pow(10,Math.floor(Math.log(v)/Math.LN10));
  var steps=[1,2,2.5,5,10];
  for(var i=0;i<steps.length;i++){
    if(v<=steps[i]*pow) return steps[i]*pow;
  }
  return 10*pow;
}

function svgLineChart(labels,series,opts){
  opts=opts||{};
  var W=760,H=252,PL=58,PR=18,PT=26,PB=30;
  var iw=W-PL-PR, ih=H-PT-PB;
  var n=labels.length||1;
  var max=0;
  series.forEach(function(s){
    (s.values||[]).forEach(function(v){ if(v>max) max=v; });
  });
  var top=niceMax(max);
  function X(i){ return PL+(n<=1?iw/2:iw*i/(n-1)); }
  function Y(v){ return PT+ih-ih*(v/top); }
  var ink=chartInk();
  var svg='<svg viewBox="0 0 '+W+' '+H+'" class="chart">';
  for(var g=0;g<=4;g++){
    var gy=PT+ih*g/4;
    svg+='<line x1="'+PL+'" y1="'+gy.toFixed(1)+'" x2="'+(W-PR)+'" y2="'+gy.toFixed(1)+
      '" stroke="#eaeef2" stroke-width="1"/>';
    svg+='<text x="'+(PL-8)+'" y="'+(gy+4).toFixed(1)+'" text-anchor="end" font-size="11" fill="'+ink.text+'">'+
      fmtBig(top*(4-g)/4)+'</text>';
  }
  for(var i=0;i<n;i++){
    if(n>8&&i%2!==0&&i!==n-1) continue;
    svg+='<text x="'+X(i).toFixed(1)+'" y="'+(H-8)+'" text-anchor="middle" font-size="11" fill="'+ink.text+'">'+
      esc(String(labels[i]||'').substring(5))+'</text>';
  }
  series.forEach(function(s,si){
    var d='';
    var dots='';
    var texts='';
    var multi=series.length>1;
    var off=(si%3)*10;
    for(var k=0;k<n;k++){
      var v=(s.values&&s.values[k])||0;
      var x=X(k).toFixed(1), y=Y(v).toFixed(1);
      d+=(k?'L':'M')+x+' '+y;
      dots+='<circle cx="'+x+'" cy="'+y+'" r="3.2" fill="'+ink.dot+'" stroke="'+s.color+
        '" stroke-width="2"><title>'+esc(s.name+' · '+(labels[k]||'')+' · '+fmt(v)+' tokens')+
        '</title></circle>';
      if(v>0){
        var ly=Y(v)-7-off;
        if(ly<12) ly=Y(v)+14+off;
        texts+='<text x="'+x+'" y="'+ly.toFixed(1)+'" text-anchor="middle" font-size="'+
          (multi?9:10)+'" fill="'+s.color+'">'+fmtBig(v)+'</text>';
      }
    }
    if(opts.area&&series.length===1){
      svg+='<path d="'+d+'L'+X(n-1).toFixed(1)+' '+(PT+ih)+'L'+X(0).toFixed(1)+' '+(PT+ih)+
        'Z" fill="'+s.color+'" opacity="0.08"/>';
    }
    svg+='<path d="'+d+'" fill="none" stroke="'+s.color+'" stroke-width="2" '+
      'stroke-linejoin="round" stroke-linecap="round"/>';
    svg+=dots+texts;
  });
  svg+='</svg>';
  return svg;
}

function chartLegend(series){
  return '<div class="legend">'+series.map(function(s){
    var off=HIDDEN[s.name]?' off':'';
    return '<span class="lg'+off+'" data-series="'+esc(s.name)+'"><i style="background:'+s.color+
      '"></i>'+esc(s.name)+'</span>';
  }).join('')+'</div>';
}

function toast(msg,bad){
  var t=document.getElementById('toast');
  t.textContent=msg; t.className='toast on'+(bad?' bad':'');
  clearTimeout(t._h); t._h=setTimeout(function(){t.className='toast'+(bad?' bad':'');},2600);
}

function api(path,method,body){
  var opt={method:method||'GET',headers:{},credentials:'same-origin'};
  if(body!==undefined){opt.headers['Content-Type']='application/json';opt.body=JSON.stringify(body);}
  return fetch(path,opt).then(function(r){
    return r.text().then(function(txt){
      var j=null; try{j=JSON.parse(txt);}catch(e){}
      return {status:r.status,data:j};
    });
  });
}


/* ---------------- data ---------------- */

function loadAll(){
  return api('/api/config?days='+TREND_DAYS+'&offset='+TREND_OFF).then(function(r){
    if(r.status===404||r.status===401||!r.data||!r.data.settings){ location.replace('/'); return; }
    CFG=r.data;
    return api('/api/logs').then(function(l){ LOGS=(l.data&&l.data.logs)||[]; });
  });
}

/* ---------------- shell ---------------- */

var TABS=[['overview','概览'],['groups','模型分组'],['upstreams','模型上游'],['prompts','提示词配置'],['users','用户'],['stats','统计'],['security','安全'],['settings','设置']];
var SEC=null, SEC_LOADING=false;

function ensureSecurity(){
  if(SEC||SEC_LOADING) return;
  SEC_LOADING=true;
  api('/api/security').then(function(r){
    SEC_LOADING=false;
    if(r.status===200&&r.data){ SEC=r.data; if(TAB==='security') render(); }
  });
}

function loadUsage(){
  return api('/api/config?days='+TREND_DAYS+'&offset='+TREND_OFF).then(function(r){
    if(r.status===200&&r.data&&r.data.usage) CFG.usage=r.data.usage;
  });
}

function setTrend(days,off){
  if(TREND_BUSY) return;
  TREND_BUSY=true;
  TREND_DAYS=days;
  TREND_OFF=Math.max(0,off||0);
  render();
  loadUsage().then(function(){ TREND_BUSY=false; render(); },
                   function(){ TREND_BUSY=false; render(); });
}

function trendCtl(){
  var seg=[7,14,30].map(function(d){
    return '<button class="segbtn'+(TREND_DAYS===d?' on':'')+'" data-trend="'+d+'">'+d+' 天</button>';
  }).join('');
  return '<div class="seg">'+seg+'</div>'+
    '<button class="btn sm" data-trend-shift="1"'+(TREND_BUSY?' disabled':'')+'>‹ 更早</button>'+
    '<button class="btn sm" data-trend-shift="-1"'+(TREND_OFF===0||TREND_BUSY?' disabled':'')+
    '>更新 ›</button>';
}

function trendLabel(daily){
  var d=(daily&&daily.days)||[];
  if(!d.length) return '近 '+TREND_DAYS+' 天';
  if(TREND_OFF===0) return '近 '+d.length+' 天';
  return d[0]+' ~ '+d[d.length-1];
}

function secReload(btn){
  if(btn){ btn.disabled=true; btn.innerHTML='刷新中…'; }
  SEC=null;
  SEC_LOADING=true;
  api('/api/security').then(function(r){
    SEC_LOADING=false;
    if(r.status===200&&r.data) SEC=r.data;
    render();
  });
}

function markSvg(){
  return "<svg viewBox='0 0 32 32' width='13' height='13' fill='none' stroke='currentColor' stroke-width='3.2' stroke-linecap='round' stroke-linejoin='round' aria-hidden='true'><path d='M7 12h15m0 0-4-4m4 4-4 4'/><path d='M25 20H10m0 0 4 4m-4-4 4-4'/></svg>";
}

function render(){
  if(!CFG) return;
  var tabs=TABS.map(function(t){
    return '<div class="tab'+(TAB===t[0]?' on':'')+'" data-tab="'+t[0]+'">'+t[1]+'</div>';
  }).join('');
  var body='';
  if(TAB==='overview') body=viewOverview();
  else if(TAB==='groups') body=viewGroups();
  else if(TAB==='upstreams') body=viewUpstreams();
  else if(TAB==='prompts') body=viewPrompts();
  else if(TAB==='users') body=viewUsers();
  else if(TAB==='stats') body=viewStats();
  else if(TAB==='security'){ ensureSecurity(); body=SEC?viewSecurity():'<div class="card"><div class="empty">载入中…</div></div>'; }
  else body=viewSettings();

  document.getElementById('app').innerHTML=
   '<div class="topbar">'+
     '<div class="brand"><span class="mark">'+markSvg()+'</span><span>'+esc(CFG.settings.siteName||'AI Relay')+'</span>'+
     '<span class="ver">v'+esc(VER)+'</span></div>'+
     '<div class="sp"></div>'+
     '<div class="stat"><span class="dot"></span>运行中 · 端口 '+CFG.settings.port+'</div>'+
     '<button class="themebtn" id="themeBtn" data-theme-toggle="1" '+
       'title="切换明暗主题">'+(THEME==='dark'?'亮色':'暗色')+'</button>'+
     '<button id="logout">退出</button>'+
   '</div>'+
   '<div class="tabs">'+tabs+'</div>'+
   '<div class="wrap">'+body+'</div>';

  document.getElementById('logout').onclick=function(){
    api('/api/logout','POST',{}).then(function(){ location.replace('/'); });
  };
  var ts=document.querySelectorAll('.tab');
  for(var i=0;i<ts.length;i++){
    ts[i].onclick=function(){ TAB=this.getAttribute('data-tab'); render(); };
  }
  bindView();
  if(MODAL) renderModal();
}

/* ---------------- overview ---------------- */

function viewOverview(){
  var u=CFG.usage||{byRange:{},allTotal:0};
  var day=rangeData('day');
  var all=rangeData('all');
  var groups=(CFG.groups||[]).length;
  var users=(CFG.users||[]).length;

  var rd=rangeData(RANGE);
  var top=rd.users.filter(function(x){return x.tokens>0;})
                  .sort(function(a,b){return b.tokens-a.tokens;});
  var rows='';
  if(!top.length) rows='<tr><td colspan="3"><div class="empty">'+RANGE_LABEL[RANGE]+'暂无用量</div></td></tr>';
  for(var k=0;k<top.length;k++){
    var x=top[k];
    rows+='<tr><td>'+esc(x.name)+'</td>'+
      '<td class="num">'+numCell(x.tokens)+'</td>'+
      '<td><div style="display:flex;align-items:center;gap:8px"><div class="bar" style="flex:1"><i style="width:'+
        Math.min(100,x.share)+'%"></i></div><span class="mono" style="color:var(--muted);width:48px;text-align:right">'+
        pct(x.share)+'</span></div></td></tr>';
  }

  var logHtml='';
)HTML";
static const char* kAdminJs2 = R"HTML(  if(!LOGS.length) logHtml='<div class="empty">暂无请求记录</div>';
  else{
    logHtml='<div class="logbox">';
    var start=Math.max(0,LOGS.length-60);
    for(var q=start;q<LOGS.length;q++){
      var line=LOGS[q];
      var idx=line.indexOf('] ');
      if(idx>0) logHtml+='<span class="t">'+esc(line.substring(0,idx+1))+'</span>'+esc(line.substring(idx+1))+'\n';
      else logHtml+=esc(line)+'\n';
    }
    logHtml+='</div>';
  }

  var port=CFG.settings.port;
  return '<div class="pagehead"><div><h2>概览</h2>'+
    '<div class="sub">'+esc(u.time||'')+' · OpenAI 兼容中转服务</div></div><div class="sp"></div>'+
    '<button class="btn" onclick="refreshAll(this)">刷新</button></div>'+
   '<div class="grid">'+
     metric('用户数',fmt(users),(CFG.users||[]).filter(function(x){return x.enabled;}).length+' 个启用')+
     metric('模型分组',fmt(groups),countApis()+' 个上游')+
     metric('今日用量',fmtBig(day.tokens),'tokens',day.tokens)+
     metric('累计用量',fmtBig(all.tokens),fmt(all.requests)+' 次请求',all.tokens)+
   '</div>'+
   '<div class="card"><div class="card-h">接入信息</div><div class="card-b">'+
     '<div class="row2">'+
       '<div><div class="hint" style="margin:0 0 4px">API 基础地址</div><code>http://127.0.0.1:'+port+'/v1</code></div>'+
       '<div><div class="hint" style="margin:0 0 4px">模型列表</div><code>GET http://127.0.0.1:'+port+'/v1/models</code></div>'+
     '</div>'+
     '<div class="hint" style="margin-top:12px">请求头需携带 <code>Authorization: Bearer &lt;用户 APIKey&gt;</code>。'+
     '无效 Key 访问 /v1 时按不存在路径处理（404）。</div>'+
   '</div></div>'+
   '<div class="card"><div class="card-h">用户用量'+
     '<span class="label gray">'+RANGE_LABEL[RANGE]+'</span><div class="sp"></div>'+rangeTabs()+
     '</div><div class="card-b tight">'+
     '<table><thead><tr><th>用户</th><th class="num">用量（tokens）</th>'+
     '<th style="width:210px">占全体比</th></tr></thead><tbody>'+rows+'</tbody></table>'+
   '</div></div>'+
   '<div class="card"><div class="card-h">最近请求</div><div class="card-b">'+logHtml+'</div></div>';
}

function metric(k,v,d,raw){
  var t=(raw!==undefined&&raw!==null)?' title="'+esc(fmt(raw))+' tokens"':'';
  return '<div class="metric"><div class="k">'+esc(k)+'</div><div class="v"'+t+'>'+esc(v)+'</div>'+
    '<div class="d">'+esc(d)+'</div></div>';
}
function countApis(){
  return (CFG.upstreams||[]).length;
}

/* ---------------- groups / upstreams ---------------- */

function upById(id){
  var us=CFG.upstreams||[];
  for(var i=0;i<us.length;i++) if(us[i].id===id) return us[i];
  return null;
}
function exposedOf(gm){ return (gm&&(gm.name||gm.model))||''; }
function upStatus(u){
  var lim=CFG.failLimit||3;
  if(u.tripped) return '<span class="label red">已熔断 '+(u.fails||0)+'/'+lim+'</span>';
  if(u.fails>0) return '<span class="label gray">异常 '+(u.fails||0)+'/'+lim+'</span>';
  return '<span class="label green">正常</span>';
}
function pcById(id){
  if(!id) return null;
  var ps=CFG.promptConfigs||[];
  for(var i=0;i<ps.length;i++) if(ps[i].id===id) return ps[i];
  return null;
}
function pcRuleCount(pc){
  var n=0, rs=(pc&&pc.rules)||[];
  for(var i=0;i<rs.length;i++){ if(rs[i]&&(rs[i].find||rs[i].replace)) n++; }
  return n;
}
function promptOptions(selected){
  var ps=CFG.promptConfigs||[], out='<option value="">无提示词</option>';
  for(var i=0;i<ps.length;i++){
    out+='<option value="'+esc(ps[i].id)+'"'+(selected===ps[i].id?' selected':'')+'>'+esc(ps[i].name)+'</option>';
  }
  return out;
}

function viewGroups(){
  var gs=CFG.groups||[];
  var lim=CFG.failLimit||3;
  var html='<div class="pagehead"><div><h2>模型分组</h2>'+
    '<div class="sub">分组引用「模型上游」，勾选上游模型并设置对外名称与提示词配置；同一上游模型可加多个副本，分别设置不同名称或提示词配置。对外模型名 = 前缀 + 对外名称。'+
    '上游连续异常 '+lim+' 次后自动切到组内下一个提供该对外名称的上游，次日 0 点（北京时间）重置</div></div>'+
    '<div class="sp"></div>'+
    '<button class="btn" onclick="resetApiFails(this)">重置异常计数</button>'+
    '<button class="btn primary" onclick="editGroup(null)">新建分组</button></div>';
  if(!gs.length){
    html+='<div class="card"><div class="empty">还没有分组。新建分组，添加上游并勾选要对外提供的模型。</div></div>';
    return html;
  }
  for(var i=0;i<gs.length;i++){
    var g=gs[i];
    var uids=g.upstreamIds||[], ms=g.models||[];
    var active=upById(g.activeUpstream);
    var activeLabel = active
      ? '<span class="label green" title="组内第一个未熔断的上游">当前上游 '+esc(active.name||active.baseUrl)+'</span>'
      : '<span class="label gray">未配置上游</span>';
    var body='';
    if(!uids.length){
      body='<div class="empty" style="padding:16px">该分组未引用上游，点击「编辑」添加上游并选择模型</div>';
    }else{
      body+='<table><thead><tr><th>对外模型名</th><th>上游</th><th>上游模型</th><th>提示词</th></tr></thead><tbody>';
      for(var k=0;k<ms.length;k++){
        var gm=ms[k], u=upById(gm.upstreamId);
        if(!u) continue;
        var ex=normPrefix(g)+exposedOf(gm);
        var pc=pcById(gm.promptId);
        var cnt=pcRuleCount(pc);
        var pcell=pc
          ? '<span class="label gray">'+esc(pc.name)+'</span>'+(cnt?' <span class="hint" style="margin:0">'+cnt+' 条规则</span>':'')
          : (gm.promptId?'<span class="label red">配置已删除</span>':'<span class="hint">—</span>');
        body+='<tr><td><code>'+esc(ex)+'</code></td><td>'+esc(u.name||'-')+'</td>'+
          '<td><code>'+esc(gm.model)+'</code></td>'+
          '<td>'+pcell+'</td></tr>';
      }
      if(!ms.length) body+='<tr><td colspan="4"><div class="empty" style="padding:12px">尚未勾选模型</div></td></tr>';
      body+='</tbody></table>';
      var order=[];
      for(var z=0;z<uids.length;z++){ var uo=upById(uids[z]); order.push(uo?esc(uo.name||uo.baseUrl):'（已删除）'); }
      body+='<div class="hint" style="padding:8px 14px">上游顺序：'+order.join(' → ')+'</div>';
    }
    html+='<div class="card"><div class="card-h">'+
      '<span>'+esc(g.name)+'</span>'+
      '<span class="label blue">前缀 '+esc(normPrefix(g))+'</span>'+
      '<span class="label gray">'+uids.length+' 个上游 · '+ms.length+' 个模型</span>'+
      activeLabel+
      '<div class="sp"></div>'+
      '<button class="btn sm" onclick="editGroup('+i+')">编辑</button>'+
      '<button class="btn sm danger" onclick="delGroup('+i+')">删除</button>'+
      '</div><div class="card-b tight">'+body+'</div></div>';
  }
  return html;
}

function toggleClamp(el){ if(el) el.classList.toggle('open'); }

function viewPrompts(){
  var ps=CFG.promptConfigs||[];
  var html='<div class="pagehead"><div><h2>提示词配置</h2>'+
    '<div class="sub">新建多套 system 提示词替换配置，在「模型分组」里给每个模型绑定直接选择；'+
    '只改写 system 消息文本，tools 工具定义、tool 消息与其它角色原样转发。</div></div>'+
    '<div class="sp"></div>'+
    '<button class="btn primary" onclick="editPrompt(null)">新建配置</button></div>';
  if(!ps.length){
    html+='<div class="card"><div class="empty">还没有提示词配置。新建配置，然后在「模型分组」里给模型选择它。</div></div>';
    return html;
  }
  for(var i=0;i<ps.length;i++){
    var pc=ps[i], rs=pc.rules||[];
    var body='';
    if(!rs.length){
      body='<div class="empty" style="padding:12px">该配置还没有规则（不会改写提示词）</div>';
    }else{
      body='<table><thead><tr><th style="width:45%">查找</th><th>替换为</th></tr></thead><tbody>';
      for(var j=0;j<rs.length;j++){
        var f=rs[j].find||'', r=rs[j].replace||'';
        body+='<tr><td>'+(f?'<code class="pclamp" title="'+esc(f)+'" onclick="toggleClamp(this)">'+esc(f)+'</code>':'<span class="hint">（整段替换 system 消息）</span>')+'</td>'+
          '<td>'+(r?'<code class="pclamp" title="'+esc(r)+'" onclick="toggleClamp(this)">'+esc(r)+'</code>':'<span class="hint">'+(f?'（删除）':'（清空）')+'</span>')+'</td></tr>';
      }
      body+='</tbody></table>';
    }
    html+='<div class="card"><div class="card-h"><span>'+esc(pc.name)+'</span>'+
      '<span class="label gray">'+pcRuleCount(pc)+' 条规则</span><div class="sp"></div>'+
      '<button class="btn sm" onclick="editPrompt('+i+')">编辑</button>'+
      '<button class="btn sm danger" onclick="delPromptConfig('+i+')">删除</button>'+
      '</div><div class="card-b tight">'+body+'</div></div>';
  }
  return html;
}

function viewUpstreams(){
  var us=CFG.upstreams||[];
  var html='<div class="pagehead"><div><h2>模型上游</h2>'+
    '<div class="sub">维护上游 OpenAI 兼容接口与模型池（基础地址、APIKey、每日限额、可选模型）。'+
    '对外模型的勾选、对外名称与提示词配置在「模型分组」中设置，提示词配置在「提示词配置」页新建。</div></div>'+
    '<div class="sp"></div>'+
    '<button class="btn" onclick="resetApiFails(this)">重置异常计数</button>'+
    '<button class="btn primary" onclick="editUpstream(null)">新建上游</button></div>';
  if(!us.length){
    html+='<div class="card"><div class="empty">还没有上游。新建上游，填入地址与密钥并获取模型列表。</div></div>';
    return html;
  }
  html+='<div class="card"><div class="card-b tight">'+
    '<table><thead><tr><th>名称</th><th>地址</th><th>密钥</th><th class="num">模型池</th>'+
    '<th class="num">每日限额</th><th>状态</th><th style="width:210px"></th></tr></thead><tbody>';
  for(var i=0;i<us.length;i++){
    var u=us[i];
    var resetBtn=u.fails>0
      ? '<button class="btn sm" onclick="resetApiFails(this,\''+esc(u.id)+'\')">重置</button>'
      : '';
    html+='<tr><td>'+esc(u.name||'-')+'</td>'+
      '<td><code>'+esc(u.baseUrl)+'</code></td>'+
      '<td><code>'+esc(mask(u.apiKey))+'</code></td>'+
      '<td class="num" title="'+esc((u.available||[]).join(', '))+'">'+(u.available||[]).length+'</td>'+
      '<td class="num">'+(u.dailyLimitM>0?esc(String(u.dailyLimitM))+'M':'不限')+'</td>'+
      '<td>'+upStatus(u)+'</td>'+
      '<td class="num"><button class="btn sm" onclick="testUpstream('+i+',this)">测试</button> '+
      resetBtn+
      '<button class="btn sm" onclick="editUpstream('+i+')">编辑</button> '+
      '<button class="btn sm danger" onclick="delUpstream('+i+')">删除</button></td></tr>';
  }
  html+='</tbody></table></div></div>';
  return html;
}

function resetApiFails(btn,apiId){
  var msg=apiId?'确认重置该上游的异常计数？':'确认重置全部上游的异常计数？';
  if(!window.confirm(msg)) return;
  btn.disabled=true;
  api('/api/apifail/reset','POST',apiId?{apiId:apiId}:{}).then(function(r){
    btn.disabled=false;
    if(r.status===200){ toast('异常计数已重置'); refreshAll(); }
    else { toast('重置失败',true); }
  });
}

function mask(k){
  if(!k) return '未设置';
  if(k.length<=10) return k;
  return k.substring(0,6)+'...'+k.substring(k.length-4);
}

function testUpstream(i,btn){
  var a=(CFG.upstreams||[])[i];
  if(!a) return;
  btn.disabled=true; btn.textContent='测试中';
  api('/api/test','POST',{baseUrl:a.baseUrl,apiKey:a.apiKey}).then(function(r){
    btn.disabled=false; btn.textContent='测试';
    var d=r.data||{};
    toast((d.ok?'连接成功：':'连接失败：')+(d.info||''),!d.ok);
  });
}

/* ---------------- users ---------------- */

function viewUsers(){
  var us=CFG.users||[];
  var html='<div class="pagehead"><div><h2>用户</h2>'+
    '<div class="sub">为平台用户分配 APIKey、额度与可调用的 AI 分组</div></div>'+
    '<div class="sp"></div><button class="btn primary" onclick="editUser(null)">新建用户</button></div>';
  if(!us.length){
    html+='<div class="card"><div class="empty">还没有用户。新建用户后即可用其 APIKey 调用 /v1。</div></div>';
    return html;
  }
  html+='<div class="card"><div class="card-b tight"><table><thead><tr>'+
    '<th>用户</th><th>APIKey</th><th>可用分组</th><th class="num">总额度</th><th class="num">每日</th>'+
)HTML";
static const char* kAdminJs3 = R"HTML(    '<th class="num">今日已用</th><th class="num">累计已用</th><th>状态</th>'+
    '<th style="width:130px"></th></tr></thead><tbody>';
  for(var i=0;i<us.length;i++){
    var u=us[i];
    var gnames=[];
    for(var k=0;k<(u.groupIds||[]).length;k++){
      for(var m=0;m<(CFG.groups||[]).length;m++){
        if(CFG.groups[m].id===u.groupIds[k]){gnames.push(CFG.groups[m].name);break;}
      }
    }
    var usage=findUsage(u.id);
    var qs=(usage&&usage.quotaState)||(u.enabled?'ok':'disabled');
    var stBadge = qs==='disabled' ? '<span class="label gray">停用</span>'
      : qs==='total' ? '<span class="label red">总额度用尽</span>'
      : qs==='daily' ? '<span class="label red">当日额度用尽</span>'
      : '<span class="label green">正常</span>';
    var dailyCell=(u.dailyQuota>0)?numCell(u.dailyQuota):'<span class="hint">不限</span>';
    html+='<tr><td><div style="font-weight:500">'+esc(u.name)+'</div>'+
        (u.note?'<div class="hint" style="margin:0">'+esc(u.note)+'</div>':'')+'</td>'+
      '<td><div class="keyline">'+
        '<code class="keymask" data-full="'+esc(u.apiKey)+'" onclick="toggleKey(this)" '+
          'title="点击展开 / 收起">'+esc(mask(u.apiKey))+'</code>'+
        '<button class="btn sm" data-copy="'+esc(u.apiKey)+'">复制</button></div></td>'+
      '<td>'+(gnames.length?gnames.map(function(n){return '<span class="label">'+esc(n)+'</span>';}).join(' '):
        '<span class="label red">无</span>')+'</td>'+
      '<td class="num">'+(u.unlimited?'<span class="label green">无限</span>':numCell(u.quota))+'</td>'+
      '<td class="num">'+dailyCell+'</td>'+
      '<td class="num">'+numCell(usage.today)+'</td>'+
      '<td class="num">'+numCell(usage.total)+'</td>'+
      '<td>'+stBadge+'</td>'+
      '<td class="num"><button class="btn sm" onclick="editUser('+i+')">编辑</button> '+
        '<button class="btn sm danger" onclick="delUser('+i+')">删除</button></td></tr>';
  }
  html+='</tbody></table></div></div>';
  return html;
}

// Key 折叠显示：默认只露前 6 位与后 4 位，点击可展开/收起；复制始终送出完整 Key
function toggleKey(el){
  var full=el.getAttribute('data-full')||'';
  var ex=(' '+el.className+' ').indexOf(' expanded ')>-1;
  if(ex){
    el.className=(' '+el.className+' ').replace(' expanded ',' ').replace(/^\s+|\s+$/g,'');
    el.textContent=mask(full);
  }else{
    el.className=(el.className?el.className+' ':'')+'expanded';
    el.textContent=full;
  }
}

function findUsage(id){
  var us=(CFG.usage&&CFG.usage.users)||[];
  for(var i=0;i<us.length;i++) if(us[i].id===id) return us[i];
  return {today:0,week:0,total:0,requests:0,share:0,models:[]};
}

// 直接写入剪贴板：https/localhost 用 Clipboard API，HTTP 面板用隐藏 textarea 兼容方案，
// 两条路都失败才提示手动选中，绝不弹窗打断操作
function copyText(t){
  var done=function(){ toast('已复制'); };
  var legacy=function(){
    var ta=document.createElement('textarea');
    ta.value=t;
    ta.setAttribute('readonly','');
    ta.style.position='fixed';
    ta.style.top='-100px';
    ta.style.left='-100px';
    ta.style.opacity='0';
    var ok=false;
    document.body.appendChild(ta);
    try{
      ta.focus();
      ta.select();
      if(ta.setSelectionRange) ta.setSelectionRange(0,t.length);
      ok=document.execCommand('copy');
    }catch(e){ ok=false; }
    if(ta.parentNode) ta.parentNode.removeChild(ta);
    return !!ok;
  };
  if(navigator.clipboard&&navigator.clipboard.writeText){
    navigator.clipboard.writeText(t).then(done,function(){
      if(legacy()) done(); else toast('复制失败，请手动选中 Key 复制',true);
    });
  }else if(legacy()){
    done();
  }else{
    toast('复制失败，请手动选中 Key 复制',true);
  }
}

document.addEventListener('click',function(e){
  var el=e.target;
  while(el&&el!==document){
    if(el.getAttribute&&el.getAttribute('data-copy')!==null){
      copyText(el.getAttribute('data-copy'));return;
    }
    if(el.getAttribute&&el.getAttribute('data-theme-toggle')!==null){
      setTheme(THEME==='dark'?'light':'dark');return;
    }
    el=el.parentNode;
  }
});

/* ---------------- stats ---------------- */

function viewStats(){
  var u=CFG.usage||{byRange:{},allTotal:0};
  var rd=rangeData(RANGE);
  var rows='';
  var list=rd.users.filter(function(x){return x.tokens>0;})
                   .sort(function(a,b){return b.tokens-a.tokens;});
  for(var i=0;i<list.length;i++){
    var x=list[i];
    var mt='';
    var ms=(x.models||[]).slice().sort(function(a,b){return b.tokens-a.tokens;});
    for(var k=0;k<ms.length;k++){
      mt+='<div style="display:flex;align-items:center;gap:8px;margin:2px 0">'+
        '<span class="mono" title="'+esc(ms[k].model)+'" style="font-size:12px;flex:0 0 150px;'+
        'width:150px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;color:var(--muted)">'+
        esc(ms[k].model)+'</span>'+
        '<div class="bar g" style="flex:1"><i style="width:'+Math.min(100,ms[k].share)+'%"></i></div>'+
        '<span class="mono" style="width:44px;text-align:right;color:var(--muted)">'+pct(ms[k].share)+'</span></div>';
    }
    if(!mt) mt='<span class="hint">-</span>';
    rows+='<tr><td>'+esc(x.name)+'</td>'+
      '<td class="num">'+numCell(x.tokens)+'</td>'+
      '<td class="num">'+pct(x.share)+'</td>'+
      '<td style="min-width:220px">'+mt+'</td></tr>';
  }
  if(!rows) rows='<tr><td colspan="4"><div class="empty">暂无统计数据</div></td></tr>';

  var mrows='';
  var models=(rd.models||[]).slice().sort(function(a,b){return b.tokens-a.tokens;});
  for(var q=0;q<models.length;q++){
    mrows+='<tr><td class="mono">'+esc(models[q].model)+'</td>'+
      '<td class="num">'+numCell(models[q].tokens)+'</td>'+
      '<td><div style="display:flex;align-items:center;gap:8px"><div class="bar" style="flex:1"><i style="width:'+
      Math.min(100,models[q].share)+'%"></i></div><span class="mono" style="color:var(--muted);width:48px;text-align:right">'+
      pct(models[q].share)+'</span></div></td></tr>';
  }
  if(!mrows) mrows='<tr><td colspan="3"><div class="empty">暂无统计数据</div></td></tr>';

  var daily=(CFG.usage&&CFG.usage.daily)||{days:[],total:[],users:[]};
  var labels=daily.days||[];
  var totalSum=0;
  (daily.total||[]).forEach(function(v){ totalSum+=v; });
  var totalChart='<div class="empty">暂无用量数据</div>';
  if(labels.length&&totalSum>0){
    totalChart=svgLineChart(labels,[{name:'全体',color:accentHex(),values:daily.total}],{area:true});
  }
  var usersAll=(daily.users||[]).slice(0,12);
  var series=usersAll.map(function(x,i){
    return {name:x.name,color:CHART_COLORS[i%CHART_COLORS.length],values:x.series||[]};
  });
  var shown=series.filter(function(s){return !HIDDEN[s.name];});
  var userChart='<div class="empty">暂无用量数据</div>';
  if(series.length){
    userChart=chartLegend(series)+
      (shown.length?svgLineChart(labels,shown,{}):'<div class="empty">已全部隐藏，点击图例恢复</div>');
  }

  if(TREND_BUSY){ totalChart='<div class="empty">载入中…</div>'; userChart='<div class="empty">载入中…</div>'; }

  var fail=(CFG.usage&&CFG.usage.failures)||{};
  var fr=fail[RANGE]||{total:0,apis:[],models:[]};
  var fth=(fail.threshold!==undefined)?fail.threshold:(CFG.failLimit||0);
  var fnote=(fth>0)?('阈值 '+fth+' 次'):'阈值 0（不熔断，异常立即重试）';
  // 模型请求次数 = 成功（用量记录）+ 失败（异常记录），合成一条进度条
  var mmap={};
  var mlist=(rd.models||[]);
  for(var mi=0;mi<mlist.length;mi++){
    var mo=mlist[mi];
    if(!mmap[mo.model]) mmap[mo.model]={model:mo.model,ok:0,bad:0};
    mmap[mo.model].ok+=mo.requests||0;
  }
  var fms=(fr.models||[]);
  for(var fi=0;fi<fms.length;fi++){
    var fmx=fms[fi];
    if(!mmap[fmx.model]) mmap[fmx.model]={model:fmx.model,ok:0,bad:0};
    mmap[fmx.model].bad+=fmx.count||0;
  }
  var mrows2=[];
  for(var key in mmap){
    if(!Object.prototype.hasOwnProperty.call(mmap,key)) continue;
    var it=mmap[key];
    it.total=it.ok+it.bad;
    mrows2.push(it);
  }
  mrows2.sort(function(a,b){return b.total-a.total;});
  var reqTotal=0;
  for(var ri=0;ri<mrows2.length;ri++) reqTotal+=mrows2[ri].total;
  var mut='';
  for(var rj=0;rj<mrows2.length;rj++){
    var rw=mrows2[rj];
    var okPct=rw.total>0?(rw.ok*100/rw.total):0;
    var badPct=rw.total>0?(rw.bad*100/rw.total):0;
    var sharePct=reqTotal>0?(rw.total*100/reqTotal):0;
    mut+='<tr><td class="mono">'+esc(rw.model)+'</td>'+
      '<td class="num">'+fmt(rw.total)+'</td>'+
      '<td class="num">'+pct(sharePct)+'</td>'+
      '<td style="min-width:220px"><div style="display:flex;align-items:center;gap:8px">'+
      '<div class="bar g" style="flex:1"><i style="width:'+okPct.toFixed(2)+'%"></i>'+
      (badPct>0?'<b style="width:'+badPct.toFixed(2)+'%"></b>':'')+'</div>'+
      '<span class="mono" style="flex:0 0 96px;text-align:right;color:var(--muted);'+
      'white-space:nowrap;overflow:hidden">'+
      fmt(rw.ok)+'/'+fmt(rw.total)+'</span></div></td></tr>';
  }
  if(!mut) mut='<tr><td colspan="4"><div class="empty">暂无请求记录</div></td></tr>';

  return '<div class="pagehead"><div><h2>统计</h2>'+
    '<div class="sub">'+esc(u.time||'')+' · '+RANGE_LABEL[RANGE]+'共 '+
    '<span title="'+fmt(rd.tokens)+'">'+fmtBig(rd.tokens)+'</span> tokens · '+
    fmt(rd.requests)+' 次请求 · 失败 '+fmt(fr.total||0)+' 次</div></div><div class="sp"></div>'+
    rangeTabs()+
    '<button class="btn" onclick="refreshAll(this)">刷新</button></div>'+
   '<div class="card"><div class="card-h">各用户用量'+
     '<span class="label gray">'+RANGE_LABEL[RANGE]+'</span></div><div class="card-b tight">'+
     '<table><thead><tr><th>用户</th><th class="num">用量（tokens）</th>'+
     '<th class="num">占全体</th><th>模型占比</th></tr></thead>'+
     '<tbody>'+rows+'</tbody></table></div></div>'+
   '<div class="card"><div class="card-h">模型用量分布'+
     '<span class="label gray">'+RANGE_LABEL[RANGE]+'</span></div><div class="card-b tight">'+
     '<table><thead><tr><th>模型</th><th class="num">用量（tokens）</th><th>占比</th></tr></thead>'+
     '<tbody>'+mrows+'</tbody></table></div></div>'+
   '<div class="card"><div class="card-h">模型请求次数'+
     '<span class="label gray">'+RANGE_LABEL[RANGE]+'</span>'+
     '<div class="sp"></div><span class="hint" style="margin:0">共 '+fmt(reqTotal)+
     ' 次 · 失败 '+fmt(fr.total||0)+' 次</span></div>'+
     '<div class="card-b tight"><table><thead><tr><th>模型</th>'+
     '<th class="num">请求次数</th><th class="num">占比</th>'+
     '<th style="width:260px">成功 / 总数</th></tr></thead>'+
     '<tbody>'+mut+'</tbody></table></div></div>'+
   '<div class="card"><div class="card-h">每日用量趋势（全体）'+
     '<span class="label gray">'+esc(trendLabel(daily))+'</span>'+
     '<div class="sp"></div>'+trendCtl()+'</div>'+
     '<div class="card-b">'+totalChart+'</div></div>'+
   '<div class="card"><div class="card-h">每人每日用量'+
     '<span class="label gray">'+esc(trendLabel(daily))+'</span>'+
     '<div class="sp"></div><span class="hint" style="margin:0">点击图例可隐藏/显示</span></div>'+
     '<div class="card-b">'+userChart+'</div></div>';
}

function refreshAll(btn){
  var label=btn?btn.innerHTML:'';
  if(btn){ btn.disabled=true; btn.innerHTML='刷新中…'; }
  loadAll().then(function(){ render(); }, function(){
    if(btn){ btn.disabled=false; btn.innerHTML=label; }
  });
}

/* ---------------- security ---------------- */

)HTML";
static const char* kAdminJs4 = R"HTML(function ipTag(list, action){
  if(!list||!list.length) return '<span class="hint">（空）</span>';
  return list.map(function(ip){
    return '<span class="label gray" style="margin:0 6px 6px 0;display:inline-flex;align-items:center;gap:6px">'+
      esc(ip)+'<a href="#" data-sec-remove="'+action+'" data-ip="'+esc(ip)+
      '" style="color:var(--red);text-decoration:none">×</a></span>';
  }).join('');
}

function viewSecurity(){
  var s=SEC||{locked:false,penalty:0,limit:3600,entries:[],whitelist:[],blacklist:[]};
  var rows='';
  var list=(s.entries||[]).slice().sort(function(a,b){return b.fails-a.fails;});
  for(var i=0;i<list.length;i++){
    var e=list[i];
    rows+='<tr><td class="mono">'+esc(e.ip)+'</td>'+
      '<td class="num">'+e.fails+'</td>'+
      '<td class="num">'+(e.retryIn>0?e.retryIn+' 秒':'可尝试')+'</td>'+
      '<td>'+(e.whitelisted?'<span class="label green">白名单</span>':'')+'</td>'+
      '<td class="num"><button class="btn sm" data-sec-action="clear" data-ip="'+esc(e.ip)+'">清除</button> '+
      '<button class="btn sm danger" data-sec-action="blacklist" data-ip="'+esc(e.ip)+'">拉黑</button></td></tr>';
  }
  if(!rows) rows='<tr><td colspan="5"><div class="empty">暂无登录失败记录</div></td></tr>';

  return '<div class="pagehead"><div><h2>安全</h2>'+
    '<div class="sub">登录锁定、失败来源与 IP 访问控制</div></div><div class="sp"></div>'+
    '<button class="btn" onclick="secReload(this)">刷新</button></div>'+
   '<div class="card"><div class="card-h">登录锁定</div><div class="card-b">'+
     '<div class="row2">'+
       '<div><div class="hint" style="margin:0 0 4px">状态</div>'+
         (s.locked?'<span class="label red">已锁定</span>':'<span class="label green">正常</span>')+'</div>'+
       '<div><div class="hint" style="margin:0 0 4px">累计惩罚</div>'+
         '<span class="mono">'+fmt(s.penalty||0)+' / '+fmt(s.limit||3600)+' 秒</span></div>'+
     '</div>'+
     '<div class="hint" style="margin-top:10px">本机 127.0.0.1 不受延迟与锁定限制；白名单 IP 不受全局锁定，但仍按 1/2/4/8/16 秒递增延迟。</div>'+
     '<div style="display:flex;gap:8px;margin-top:12px">'+
       '<button class="btn primary" data-sec-action="unlock">解除锁定</button>'+
       '<button class="btn" data-sec-action="clear">清除全部失败记录</button>'+
     '</div>'+
   '</div></div>'+
   '<div class="card"><div class="card-h">登录失败名单</div><div class="card-b tight">'+
     '<table><thead><tr><th>IP</th><th class="num">密码错误次数</th><th class="num">下次可尝试</th>'+
     '<th>标记</th><th style="width:170px"></th></tr></thead><tbody>'+rows+'</tbody></table></div></div>'+
   '<div class="row2">'+
     '<div class="card"><div class="card-h">IP 白名单</div><div class="card-b">'+
       '<div style="margin-bottom:10px">'+ipTag(s.whitelist,'whitelist-remove')+'</div>'+
       '<div class="keyline"><input type="text" id="sec_wl" placeholder="例如 10.10.18.0/24">'+
       '<button class="btn sm" id="sec_wl_add">添加</button></div>'+
       '<div class="hint">白名单不受 1 小时全局锁定，延迟规则不变。</div>'+
     '</div></div>'+
     '<div class="card"><div class="card-h">IP 黑名单</div><div class="card-b">'+
       '<div style="margin-bottom:10px">'+ipTag(s.blacklist,'unblacklist')+'</div>'+
       '<div class="keyline"><input type="text" id="sec_bl" placeholder="例如 203.0.113.5">'+
       '<button class="btn sm danger" id="sec_bl_add">拉黑</button></div>'+
       '<div class="hint">拉黑后该 IP 访问任何路径都不返回内容（含网页），需在面板解除。</div>'+
     '</div></div>'+
   '</div>';
}

function secAction(action,ip){
  var body={action:action};
  if(ip) body.ip=ip;
  api('/api/security','POST',body).then(function(r){
    if(r.status!==200){ toast('操作失败',true); return; }
    toast('已更新');
    secReload();
  });
}

/* ---------------- settings ---------------- */

var UPD=null, UPD_BUSY=false;

function updBody(){
  var u=UPD;
  if(UPD_BUSY) return '<div class="tlsline">正在处理…</div>';
  if(!u) return '<div class="hint" style="margin:0">仓库：<code>LhyCloud/AI-API-Relay-Station</code>，'+
    '点「检查更新」查询最新 Release。</div>';
  if(u.error) return '<div class="tlsline bad">检查失败：'+esc(u.error)+'</div>';
  var h='';
  if(u.hasUpdate){
    h+='<div class="tlsline warn">发现新版本 <b>'+esc(u.latest)+'</b>（当前 '+esc(u.current)+'）</div>';
  }else{
    h+='<div class="tlsline ok">已是最新版本（'+esc(u.current)+'）</div>';
  }
  if(u.latest){
    h+='<div class="tlsrow"><span>最新版本</span><code>'+esc(u.latest)+'</code></div>';
    h+='<div class="tlsrow"><span>发布时间</span><code>'+esc(u.publishedAt||'-')+'</code></div>';
    h+='<div class="tlsrow"><span>更新包</span><code>'+esc(u.assetName||'（无 ai-relay.exe）')+'</code></div>';
  }
  if(u.hasUpdate&&!u.canApply){
    h+='<div class="hint">这个 Release 里没有 ai-relay.exe，无法自动更新，请手动下载。</div>';
  }
  if(u.notes){
    h+='<div class="updnote">'+esc(u.notes)+'</div>';
  }
  return h;
}

function checkUpdate(btn){
  if(UPD_BUSY) return;
  UPD_BUSY=true;
  if(btn){ btn.disabled=true; btn.innerHTML='检查中…'; }
  api('/api/update/check','POST',{}).then(function(r){
    UPD_BUSY=false;
    if(r.status!==200||!r.data){ UPD={error:'请求失败（HTTP '+r.status+'）'}; }
    else if(r.data.ok===false){ UPD={error:r.data.error||'检查失败'}; }
    else { UPD=r.data; }
    render();
  },function(){
    UPD_BUSY=false; UPD={error:'网络请求失败'}; render();
  });
}

function applyUpdate(btn){
  if(UPD_BUSY||!UPD||!UPD.canApply) return;
  if(!confirm('更新到 v'+UPD.latest+'？\n会下载新版本、替换 ai-relay.exe 并自动重启服务（约 1~3 秒内完成切换）。')) return;
  UPD_BUSY=true;
  if(btn){ btn.disabled=true; btn.innerHTML='正在下载…'; }
  api('/api/update/apply','POST',{}).then(function(r){
    if(r.status!==200){
      UPD_BUSY=false;
      toast((r.data&&r.data.error&&r.data.error.message)||'更新失败',true);
      render();
      return;
    }
    toast((r.data&&r.data.message)||'正在重启…');
    waitRestart();
  },function(){
    UPD_BUSY=false; toast('更新请求失败',true); render();
  });
}

function waitRestart(){
  var tries=0;
  var timer=setInterval(function(){
    tries++;
    api('/api/session').then(function(r){
      if(r.status===200){ clearInterval(timer); location.reload(); }
    },function(){});
    if(tries>60){ clearInterval(timer); toast('服务未在 2 分钟内恢复，请手动启动 ai-relay.exe',true); }
  },2000);
}

function viewSettings(){
  var s=CFG.settings;
  var off=Number(s.resetOffsetMinutes||0);
  var fl=(s.failLimit===undefined?3:s.failLimit);
  var dataBar='';
  if(s.dataWritable===false){
    dataBar='<div class="card" style="max-width:560px;border-color:#cf222e"><div class="card-b">'+
      '<div style="color:#cf222e;font-weight:600">已停止写盘：'+esc(s.dataNote||'配置文件无法读取')+'</div>'+
      '<div class="hint">为避免覆盖读不出来的数据，本进程不会保存任何改动。'+
      '请把 relay-data.json 改名备份后重启程序。</div></div></div>';
  }else if(s.dataNote){
    dataBar='<div class="card" style="max-width:560px;border-color:#d4a72c"><div class="card-b">'+
      '<div style="color:#9a6700;font-weight:600">数据已自动恢复：'+esc(s.dataNote)+'</div>'+
      '<div class="hint">损坏的原文件保留在同目录的 relay-data.json.broken-*.json，核对无误后可自行删除。</div>'+
      '</div></div>';
  }else if(s.saveError){
    dataBar='<div class="card" style="max-width:560px;border-color:#d4a72c"><div class="card-b">'+
      '<div style="color:#9a6700;font-weight:600">上次保存失败：'+esc(s.saveError)+'</div>'+
      '<div class="hint">程序正在按 5 秒一次自动重试；关掉占用该文件的程序（杀毒、同步盘、编辑器）即可恢复。</div>'+
      '</div></div>';
  }
  return '<div class="pagehead"><div><h2>设置</h2><div class="sub">服务端口、面板名称、访问范围、熔断与重置规则、管理密码</div></div></div>'+
   dataBar+
   '<div class="card" style="max-width:560px"><div class="card-h">基础设置</div><div class="card-b">'+
     '<div class="form-row"><label>监听端口</label>'+
       '<input type="number" id="s_port" min="1" max="65535" value="'+s.port+'">'+
       '<div class="hint">修改后服务会立即切换到新端口重新监听。</div></div>'+
     '<div class="form-row"><label>面板名称</label>'+
       '<input type="text" id="s_name" value="'+esc(s.siteName)+'"></div>'+
     '<div class="form-row"><label>访问范围</label>'+
       '<label class="check"><input type="checkbox" id="s_public"'+(s.panelPublic?' checked':'')+'> 允许公网访问控制面板</label>'+
       '<div class="hint">关闭后仅本机可打开面板，外网访问 / 与 /api 一律返回 404；/v1 不受影响。</div></div>'+
     '<div class="form-row"><label>上游熔断阈值（连续异常次数）</label>'+
       '<input type="number" id="s_fail" min="0" max="99" value="'+fl+'">'+
       '<div class="hint">默认 3：同一上游连续 3 次异常后不再选它，改用组内下一个提供同名模型的上游；'+
       '到重置时间点自动恢复。<br>填 0 表示不熔断：异常不返回给调用方，立即顺延到组内下一个上游重试一次'+
       '（只顺延一次，第二次仍失败才返回错误）。</div></div>'+
     '<div class="form-row"><label>每日重置时间偏移（小时）</label>'+
       '<input type="number" id="s_offset" min="-12" max="12" step="1" value="'+trimZero((off/60).toFixed(2))+'">'+
       '<div class="hint">0 = 北京时间 0 点；填 4 表示凌晨 4 点重置，填 -2 表示前一天 22 点。'+
       '影响用户每日额度、上游每日限额与上游异常计数。</div></div>'+
     '<div class="form-row"><label>修改管理密码</label>'+
       '<input type="password" id="s_pw" autocomplete="new-password" placeholder="留空则不修改">'+
       '<div class="hint">密码经加盐哈希后传输与保存，明文不会出现在网络上或配置文件中。</div></div>'+
     '<div style="display:flex;gap:8px"><button class="btn primary" id="saveSettings">保存设置</button></div>'+
   '</div></div>'+
   '<div class="card" style="max-width:560px"><div class="card-h">版本更新'+
     '<span class="label gray">v'+esc(VER)+'</span></div><div class="card-b">'+
     updBody()+
     '<div style="display:flex;gap:8px;margin-top:12px">'+
       '<button class="btn" id="updCheck">检查更新</button>'+
       '<button class="btn primary" id="updApply"'+
         ((UPD&&UPD.canApply&&!UPD_BUSY)?'':' disabled')+'>下载并更新</button>'+
     '</div>'+
     '<div class="hint">更新会下载 ai-relay.exe 覆盖当前程序并自动重启（旧文件备份为 ai-relay.exe.old）；'+
     'Release 里没有 ai-relay.exe 时不会做任何改动。</div>'+
   '</div></div>'+
   '<div class="card"><div class="card-h">数据文件</div><div class="card-b">'+
     '<div class="hint">所有配置与用量保存在程序目录下的 <code>relay-data.json</code>，'+
     '日志写入 <code>relay.log</code>。备份该文件即可迁移。</div></div></div>';
}

/* ---------------- modal ---------------- */

function renderModal(){
  var m=MODAL;
  /* 重绘弹框时保留外层遮罩与内容区各自的滚动位置，避免点勾选 / 提示词后跳回顶部 */
  var prevWrap=document.getElementById('overlay');
  var prevWrapScroll=prevWrap?prevWrap.scrollTop:0;
  var prevBody=document.querySelector('#overlay .mb');
  var prevScroll=prevBody?prevBody.scrollTop:0;
  /* 分组弹框里每个上游的模型池 .modelbox 也是独立滚动区（max-height:320px），
     勾选模型 / 点提示词会重绘整个弹框，必须逐个按 id 记下并恢复滚动位置，
     同时保留筛选框里已输入的关键字与筛选后的隐藏行 */
  var savedBoxes=[], savedFilters=[];
  if(prevWrap){
    var pboxes=prevWrap.querySelectorAll('.modelbox');
    for(var pb=0;pb<pboxes.length;pb++){
      if(pboxes[pb].id) savedBoxes.push({id:pboxes[pb].id, top:pboxes[pb].scrollTop});
    }
    var pfil=prevWrap.querySelectorAll('.mfilter');
    for(var pf=0;pf<pfil.length;pf++){
      if(pfil[pf].value) savedFilters.push({gk:pfil[pf].getAttribute('data-gk'), v:pfil[pf].value});
    }
  }
  var old=document.getElementById('overlay');
  if(old) old.parentNode.removeChild(old);
  var box=document.createElement('div');
  box.className='overlay'; box.id='overlay';
  var html='';
  if(m.type==='group') html=groupForm(m.data);
  else if(m.type==='upstream') html=upstreamForm(m.data);
  else if(m.type==='prompt') html=promptForm(m.data);
)HTML";
static const char* kAdminJs5 = R"HTML(  else if(m.type==='user') html=userForm(m.data);
  box.innerHTML='<div class="modal">'+html+'</div>';
  document.body.appendChild(box);
  /* scrollTop 只在元素已挂到文档后才生效，必须在 appendChild 之后恢复 */
  box.scrollTop=prevWrapScroll;
  var newBody=box.querySelector('.mb');
  if(newBody) newBody.scrollTop=prevScroll;
  for(var sb=0;sb<savedBoxes.length;sb++){
    var nb=document.getElementById(savedBoxes[sb].id);
    if(nb) nb.scrollTop=savedBoxes[sb].top;
  }
  for(var sf=0;sf<savedFilters.length;sf++){
    var inp=box.querySelector('.mfilter[data-gk="'+savedFilters[sf].gk+'"]');
    if(inp){ inp.value=savedFilters[sf].v; filterGroupModels(savedFilters[sf].gk, savedFilters[sf].v); }
  }
  bindModal();
}

function closeModal(){
  MODAL=null;
  var old=document.getElementById('overlay');
  if(old) old.parentNode.removeChild(old);
}

function upOptions(selected){
  var us=CFG.upstreams||[], out='';
  for(var i=0;i<us.length;i++){
    if(selected.indexOf(us[i].id)>=0) continue;
    out+='<option value="'+esc(us[i].id)+'">'+esc(us[i].name||us[i].baseUrl)+'</option>';
  }
  return out;
}

function groupForm(g){
  if(!g.upstreamIds) g.upstreamIds=[];
  if(!g.models) g.models=[];
  var ups='';
  var uids=g.upstreamIds;
  for(var i=0;i<uids.length;i++){
    var u=upById(uids[i]);
    if(!u) continue;
    ups+='<div class="mrow">'+
      '<label class="check" style="flex:0 0 52%"><span class="mono">'+esc(u.name||u.baseUrl)+'</span></label>'+
      '<span class="hint" style="flex:1;margin:0">'+esc(u.baseUrl)+' · '+(u.available||[]).length+' 个模型</span>'+
      '<button class="btn sm" title="上移（优先级更高）" onclick="moveGroupUp('+i+',-1)"'+(i===0?' disabled':'')+'>↑</button>'+
      '<button class="btn sm" title="下移" onclick="moveGroupUp('+i+',1)"'+(i===uids.length-1?' disabled':'')+'>↓</button>'+
      '<button class="btn sm danger" onclick="removeGroupUp('+i+')">移除</button>'+
    '</div>';
  }
  if(!ups) ups='<div class="empty" style="padding:8px 0">尚未添加上游，请从下方选择添加（可先到「模型上游」页新建并获取模型）。</div>';
  var opts=upOptions(uids);
  var addRow='<div class="keyline" style="margin-top:8px">'+
    '<select id="g_up_add"'+(opts?'':' disabled')+'>'+(opts||'<option value="">没有更多上游</option>')+'</select>'+
    '<button class="btn sm" onclick="addGroupUp()"'+(opts?'':' disabled')+'>添加上游</button></div>';

  var boxes='';
  var anyModels=false;
  for(var k=0;k<uids.length;k++){
    var u2=upById(uids[k]);
    if(!u2) continue;
    boxes+=groupUpBox(g,u2,k);
    anyModels=true;
  }
  if(!anyModels) boxes='<div class="empty" style="padding:8px">请先添加上游。</div>';

  return '<div class="mh"><span>'+(g.id?'编辑分组':'新建分组')+'</span><div class="sp"></div>'+
    '<button class="x" onclick="closeModal()">×</button></div>'+
    '<div class="mb">'+
      '<div class="row2">'+
        '<div class="form-row"><label>分组名称</label><input type="text" id="g_name" value="'+esc(g.name)+
          '" placeholder="例如 DeepSeek"></div>'+
        '<div class="form-row"><label>模型前缀</label><input type="text" id="g_prefix" value="'+esc(g.prefix)+
          '" placeholder="例如 ds/"></div>'+
      '</div>'+
      '<div class="hint" style="margin:-6px 0 14px">对外模型名 = 前缀 + 对外名称，例如 <code>ds/deepseek-chat</code>。前缀留空则用「分组名/」。<br>'+
        '上游按从上到下的顺序取用：越靠前越优先，额度用尽或连续异常时才用后面的。</div>'+
      '<div style="font-weight:600;font-size:12px;margin-bottom:8px">上游（按优先级排序）</div>'+
      ups+addRow+
      '<div style="display:flex;align-items:center;gap:8px;margin:16px 0 8px">'+
        '<div style="font-weight:600;font-size:12px">对外模型</div>'+
        '<span class="hint" style="margin:0">勾选上游模型后可设置对外名称与提示词配置；同一上游模型可点「＋副本」添加多条绑定，分别设置不同名称或提示词配置</span></div>'+
      boxes+
    '</div>'+
    '<div class="mf"><button class="btn" onclick="closeModal()">取消</button>'+
      '<button class="btn primary" onclick="saveGroup()">保存分组</button></div>';
}

function groupPool(u, g){
  var out=(u.available||[]).slice();
  var ms=(g&&g.models)||[];
  for(var i=0;i<ms.length;i++){
    if(ms[i].upstreamId===u.id && out.indexOf(ms[i].model)<0) out.push(ms[i].model);
  }
  return out;
}
function groupModel(g, upId, name){
  var ms=(g&&g.models)||[];
  for(var i=0;i<ms.length;i++){
    if(ms[i].upstreamId===upId && ms[i].model===name) return ms[i];
  }
  return null;
}
function groupBindingIndexes(g, upId, name){
  var out=[], ms=(g&&g.models)||[];
  for(var i=0;i<ms.length;i++){
    if(ms[i].upstreamId===upId && ms[i].model===name) out.push(i);
  }
  return out;
}
function groupUpBox(g, u, k){
  var names=groupPool(u, g);
  var ms=g.models||[];
  var selSet={}, sel=0;
  for(var z=0;z<ms.length;z++){
    if(ms[z].upstreamId===u.id && !selSet[ms[z].model]){ selSet[ms[z].model]=true; sel++; }
  }
  var rows='';
  for(var m=0;m<names.length;m++){
    var n=names[m], idxs=groupBindingIndexes(g,u.id,n);
    rows+='<div class="mrow-wrap" data-row="'+esc(n)+'">';
    if(!idxs.length){
      rows+='<div class="mrow">'+
        '<label class="check"><input type="checkbox" data-gm="1" data-gk="'+k+'" data-name="'+esc(n)+'"> <span class="mono" title="'+esc(n)+'">'+esc(n)+'</span></label>'+
        '<span class="hint" style="margin:0;flex:1">未选中</span></div>';
    }else{
      for(var b=0;b<idxs.length;b++){
        var mi=idxs[b], gm=ms[mi];
        rows+='<div class="mrow">';
        if(b===0){
          rows+='<label class="check"><input type="checkbox" data-gm="1" data-gk="'+k+'" data-name="'+esc(n)+'" checked> <span class="mono" title="'+esc(n)+'">'+esc(n)+'</span></label>';
        }else{
          rows+='<label class="check" style="visibility:hidden"><span class="mono">'+esc(n)+'</span></label>';
        }
        rows+='<input type="text" class="alias" data-mi="'+mi+'" value="'+esc(gm.name||'')+
          '" placeholder="对外名称（可选）">'+
          '<select class="pr-pick" data-mi="'+mi+'" title="提示词配置">'+promptOptions(gm.promptId)+'</select>';
        if(b===0){
          rows+='<button class="btn sm" title="同上游同模型再加一条绑定（可设置不同名称或提示词配置）" onclick="addGroupModelCopy('+k+','+m+')">＋副本</button>';
        }else{
          rows+='<button class="btn sm danger" onclick="removeGroupModel('+mi+')">移除</button>';
        }
        rows+='</div>';
      }
    }
    rows+='</div>';
  }
  if(!rows) rows='<div class="empty" style="padding:8px">该上游模型池为空：请到「模型上游」页点击「获取模型列表」或手动添加模型</div>';
  return '<div class="apibox">'+
    '<div class="h">'+
      '<span class="t">'+esc(u.name||u.baseUrl)+'</span>'+
      '<span class="hint" style="margin:0">'+esc(u.baseUrl)+'</span>'+
      '<div class="sp"></div>'+
      '<span class="hint" id="gmc_'+k+'" style="margin:0">已选 '+sel+' / 可选 '+names.length+'</span>'+
    '</div>'+
    '<div class="modelbox" id="gb_'+k+'">'+
      (names.length?'<input type="text" class="mfilter" data-gk="'+k+'" placeholder="筛选模型">':'')+
      rows+
    '</div>'+
  '</div>';
}
function addGroupModelCopy(k, m){
  var g=MODAL&&MODAL.data;
  if(!g) return;
  var upId=(g.upstreamIds||[])[k];
  var u=upById(upId);
  if(!u) return;
  var names=groupPool(u, g);
  var n=names[m];
  if(!n) return;
  var last=-1, ms=g.models||[];
  for(var i=0;i<ms.length;i++) if(ms[i].upstreamId===upId && ms[i].model===n) last=i;
  var copy={upstreamId:upId, model:n, name:'', promptId:''};
  if(last>=0) ms.splice(last+1,0,copy); else ms.push(copy);
  renderModal();
}
function removeGroupModel(mi){
  var g=MODAL&&MODAL.data;
  if(!g||!g.models||mi<0||mi>=g.models.length) return;
  g.models.splice(mi,1);
  renderModal();
}

/* ---- 提示词配置页与弹框 ---- */
function normPrefix(g){
  var p=String((g&&g.prefix)||'').trim();
  if(!p) p=String((g&&g.name)||'').trim()+'/';
  if(p.charAt(p.length-1)!=='/') p+='/';
  return p;
}
function editPrompt(i){
  var pc;
  if(i===null||i===undefined) pc={id:'',name:'',rules:[]};
  else { pc=clone(CFG.promptConfigs[i]); if(!pc.rules) pc.rules=[]; }
  MODAL={type:'prompt',index:i,data:pc};
  renderModal();
}
function promptForm(pc){
  var rows='', rs=pc.rules||[];
  for(var i=0;i<rs.length;i++){
    rows+='<div class="pr-rule">'+
      '<div class="pr-col"><label>查找</label>'+
        '<textarea class="pc-find-ed" data-ri="'+i+'" rows="2" placeholder="要替换掉的文字（留空 = 整段替换 system 消息）">'+esc(rs[i].find||'')+'</textarea></div>'+
      '<div class="pr-col"><label>替换为</label>'+
        '<textarea class="pc-rep-ed" data-ri="'+i+'" rows="2" placeholder="替换后的文字（查找非空时可留空表示删除）">'+esc(rs[i].replace||'')+'</textarea></div>'+
      '<button class="btn sm danger" onclick="delPromptRule('+i+')">删除</button></div>';
  }
  if(!rows) rows='<div class="hint" style="margin:8px 0">还没有规则，点击下方按钮添加。没有规则时不会改写请求。</div>';
  return '<div class="mh"><span>'+(pc.id?'编辑提示词配置':'新建提示词配置')+'</span><div class="sp"></div>'+
    '<button class="x" onclick="closeModal()">×</button></div>'+
    '<div class="mb">'+
      '<div class="form-row"><label>配置名称</label><input type="text" id="pc_name" value="'+esc(pc.name)+
        '" placeholder="例如 简短回答 / 官方风格"></div>'+
      '<div class="hint" style="margin:4px 0 10px">只改写 system 消息文本，tools 工具定义与 tool 消息原样转发。'+
        '同一条配置的多条规则按顺序依次生效；查找留空 = 整段替换，查找非空而替换为空 = 删除该片段。</div>'+
      rows+
      '<button class="btn sm" onclick="addPromptRule()">+ 添加规则</button>'+
    '</div>'+
    '<div class="mf"><button class="btn" onclick="closeModal()">取消</button>'+
      '<button class="btn primary" onclick="savePromptConfig()">保存配置</button></div>';
}
function addPromptRule(){
  var pc=MODAL&&MODAL.data;
  if(!pc) return;
  if(!pc.rules) pc.rules=[];
  pc.rules.push({find:'',replace:''});
  renderModal();
}
function delPromptRule(ri){
  var pc=MODAL&&MODAL.data;
  if(!pc||!pc.rules) return;
  if(ri>=0&&ri<pc.rules.length) pc.rules.splice(ri,1);
  renderModal();
}
function savePromptConfig(){
  var pc=MODAL&&MODAL.data;
  if(!pc) return;
  pc.name=String(pc.name||'').trim();
  if(!pc.name){ toast('请填写配置名称',true); return; }
  var rs=[];
  for(var i=0;i<(pc.rules||[]).length;i++){
    var r=pc.rules[i];
    if(!r) continue;
    if(!r.find&&!r.replace) continue;
    rs.push({find:String(r.find||''),replace:String(r.replace||'')});
  }
  pc.rules=rs;
  var payload=clone(CFG);
  delete payload.usage;
  payload.promptConfigs=payload.promptConfigs||[];
  if(MODAL.index===null||MODAL.index===undefined) payload.promptConfigs.push(clone(pc));
  else payload.promptConfigs[MODAL.index]=clone(pc);
  sendConfig(payload,'提示词配置已保存');
}
function delPromptConfig(i){
  var pc=(CFG.promptConfigs||[])[i];
  if(!pc) return;
  if(!confirm('删除提示词配置「'+pc.name+'」？使用它的模型绑定将变为不注入。')) return;
  var payload=clone(CFG);
  delete payload.usage;
  payload.promptConfigs.splice(i,1);
  var gs=payload.groups||[];
  for(var gi=0;gi<gs.length;gi++){
    var ms=gs[gi].models||[];
    for(var mi=0;mi<ms.length;mi++) if(ms[mi].promptId===pc.id) ms[mi].promptId='';
  }
  sendConfig(payload,'提示词配置已删除');
}

function addGroupUp(){
  var g=MODAL&&MODAL.data;
  var sel=document.getElementById('g_up_add');
  if(!g||!sel||!sel.value) return;
  if((g.upstreamIds||[]).indexOf(sel.value)>=0) return;
  g.upstreamIds=(g.upstreamIds||[]).concat([sel.value]);
  renderModal();
}
)HTML";
static const char* kAdminJs6 = R"HTML(function removeGroupUp(k){
  var g=MODAL&&MODAL.data;
  if(!g) return;
  var id=(g.upstreamIds||[])[k];
  g.upstreamIds.splice(k,1);
  g.models=(g.models||[]).filter(function(x){return x.upstreamId!==id;});
  renderModal();
}
function moveGroupUp(k,d){
  var g=MODAL&&MODAL.data;
  var list=g&&g.upstreamIds;
  if(!list) return;
  var j=k+d;
  if(j<0||j>=list.length) return;
  var t=list[k]; list[k]=list[j]; list[j]=t;
  renderModal();
}
function filterGroupModels(k,text){
  var box=document.getElementById('gb_'+k);
  if(!box) return;
  var q=(text||'').toLowerCase();
  var rows=box.querySelectorAll('.mrow-wrap');
  for(var i=0;i<rows.length;i++){
    var n=rows[i].getAttribute('data-row')||'';
    rows[i].style.display=(!q||n.toLowerCase().indexOf(q)>=0)?'':'none';
  }
}

/* ---------------- upstream modal ---------------- */

function upstreamForm(u){
  var rows='';
  var av=u.available||[];
  for(var i=0;i<av.length;i++){
    rows+='<div class="mrow-wrap"><div class="mrow">'+
      '<label class="check" style="flex:1"><span class="mono" title="'+esc(av[i])+'">'+esc(av[i])+'</span></label>'+
      '<button class="btn sm danger" onclick="removeUpModel('+i+')">移除</button>'+
    '</div></div>';
  }
  if(!rows) rows='<div class="empty" style="padding:8px">模型池为空，点击「获取模型列表」或手动添加</div>';
  return '<div class="mh"><span>'+(u.id?'编辑上游':'新建上游')+'</span><div class="sp"></div>'+
    '<button class="x" onclick="closeModal()">×</button></div>'+
    '<div class="mb">'+
      '<div class="row2">'+
        '<div class="form-row"><label>名称</label><input type="text" id="up_name" value="'+esc(u.name)+'" placeholder="例如 官方 / 备用"></div>'+
        '<div class="form-row"><label>每日限额（M tokens，0=不限）</label>'+
          '<input type="number" id="up_dailyLimitM" min="0" step="0.001" value="'+(u.dailyLimitM||0)+'">'+
          '<div class="hint">北京时间 0 点重置，超限自动切换组内下一个提供该模型的上游</div></div>'+
      '</div>'+
      '<div class="form-row"><label>基础地址</label><input type="text" id="up_baseUrl" value="'+esc(u.baseUrl)+'" placeholder="https://api.openai.com/v1"></div>'+
      '<div class="form-row"><label>APIKey</label><input type="text" id="up_apiKey" value="'+esc(u.apiKey)+'" placeholder="sk-..."></div>'+
      '<div class="form-row"><label>模型池</label>'+
        '<div style="display:flex;align-items:center;gap:8px;margin-bottom:6px">'+
          '<span class="hint" style="margin:0" id="up_mc">'+av.length+' 个模型</span><div style="flex:1"></div>'+
          '<button class="btn sm" onclick="fetchUpModels(this)">获取模型列表</button>'+
        '</div>'+
        '<div class="modelbox" id="up_mb">'+rows+'</div>'+
        '<div class="keyline" style="margin-top:6px">'+
          '<input type="text" id="up_ma" placeholder="手动添加模型名，回车确认">'+
          '<button class="btn sm" onclick="addUpModel()">添加</button>'+
        '</div>'+
        '<div class="hint">模型池只在本页维护；到「模型分组」里勾选具体模型并设置对外名称、提示词替换。</div>'+
      '</div>'+
    '</div>'+
    '<div class="mf"><button class="btn" onclick="closeModal()">取消</button>'+
      '<button class="btn primary" onclick="saveUpstream()">保存上游</button></div>';
}
function editUpstream(i){
  var u;
  if(i===null||i===undefined){
    u={id:'',name:'',baseUrl:'',apiKey:'',available:[],dailyLimitM:0};
  }else{
    u=clone((CFG.upstreams||[])[i]);
    if(!u.available) u.available=[];
  }
  MODAL={type:'upstream',index:i,data:u};
  renderModal();
}
function addUpModel(){
  var u=MODAL&&MODAL.data;
  var box=document.getElementById('up_ma');
  if(!u||!box) return;
  var name=(box.value||'').trim();
  if(!name) return;
  if(!u.available) u.available=[];
  if(u.available.indexOf(name)<0) u.available.push(name);
  renderModal();
  var again=document.getElementById('up_ma');
  if(again) again.focus();
}
function removeUpModel(k){
  var u=MODAL&&MODAL.data;
  if(!u||!u.available) return;
  u.available.splice(k,1);
  renderModal();
}
function fetchUpModels(btn){
  var u=MODAL&&MODAL.data;
  if(!u) return;
  var url=(u.baseUrl||'').trim();
  if(!url){ toast('请先填写基础地址',true); return; }
  if(btn){ btn.disabled=true; btn.textContent='获取中…'; }
  toast('正在获取模型列表…');
  api('/api/models','POST',{baseUrl:url,apiKey:u.apiKey||''}).then(function(r){
    var d=r.data||{};
    if(r.status!==200||!d.ok){
      if(btn){ btn.disabled=false; btn.textContent='获取模型列表'; }
      toast('获取失败：'+(d.error||('HTTP '+r.status)),true);
      return;
    }
    if(!u.available) u.available=[];
    var got=d.models||[];
    for(var i=0;i<got.length;i++) if(u.available.indexOf(got[i])<0) u.available.push(got[i]);
    renderModal();
    toast('已获取 '+got.length+' 个模型');
  });
}
function saveUpstream(){
  var u=MODAL.data;
  u.name=(u.name||'').trim();
  if(!u.name){ toast('请填写上游名称',true); return; }
  u.baseUrl=(u.baseUrl||'').trim();
  if(!u.baseUrl){ toast('请填写基础地址',true); return; }
  u.dailyLimitM=Math.max(0,parseFloat(u.dailyLimitM)||0);
  var av=u.available||[], out=[];
  for(var i=0;i<av.length;i++){
    var s=String(av[i]||'').trim();
    if(s&&out.indexOf(s)<0) out.push(s);
  }
  u.available=out;
  var payload=clone(CFG);
  delete payload.usage;
  var list=payload.upstreams||[];
  if(MODAL.index===null||MODAL.index===undefined) list.push(u);
  else list[MODAL.index]=u;
  payload.upstreams=list;
  sendConfig(payload,'上游已保存');
}
function delUpstream(i){
  var u=(CFG.upstreams||[])[i];
  if(!u) return;
  var used=[];
  (CFG.groups||[]).forEach(function(g){
    if((g.upstreamIds||[]).indexOf(u.id)>=0 || (g.models||[]).some(function(m){return m.upstreamId===u.id;}))
      used.push(g.name);
  });
  if(used.length){ toast('上游「'+(u.name||u.baseUrl)+'」仍被分组「'+used.join('、')+'」引用，请先在模型分组中移除',true); return; }
  if(!confirm('删除上游「'+(u.name||u.baseUrl)+'」？')) return;
  var payload=clone(CFG);
  delete payload.usage;
  payload.upstreams.splice(i,1);
  sendConfig(payload,'上游已删除');
}

function userForm(u){
  var gs='';
  var groups=CFG.groups||[];
  if(!groups.length){
    gs='<div class="hint">还没有分组，请先到「API 分组」创建。</div>';
  }else{
    for(var i=0;i<groups.length;i++){
      var on=(u.groupIds||[]).indexOf(groups[i].id)>=0;
      gs+='<label class="check" style="margin:3px 0"><input type="checkbox" data-g="'+esc(groups[i].id)+'"'+
        (on?' checked':'')+'> '+esc(groups[i].name)+
        ' <span class="hint" style="margin:0">'+esc(groups[i].prefix)+'</span></label>';
    }
  }
  return '<div class="mh"><span>'+(u.id?'编辑用户':'新建用户')+'</span><div class="sp"></div>'+
    '<button class="x" onclick="closeModal()">×</button></div>'+
    '<div class="mb">'+
      '<div class="row2">'+
        '<div class="form-row"><label>用户名</label><input type="text" id="u_name" value="'+esc(u.name)+
          '" placeholder="例如 张三"></div>'+
        '<div class="form-row"><label>APIKey</label>'+
          '<div style="display:flex;gap:6px"><input type="text" id="u_key" value="'+esc(u.apiKey)+'" placeholder="留空自动生成">'+
          '<button class="btn" onclick="genKey()" style="white-space:nowrap">生成</button></div></div>'+
      '</div>'+
      '<div class="form-row"><label>可用 AI 分组</label>'+gs+'</div>'+
      '<div class="row2">'+
        '<div class="form-row"><label>总额度（M tokens）</label>'+
          '<input type="number" id="u_quota" min="0" step="0.01" value="'+mValue(u.quota)+'"'+(u.unlimited?' disabled':'')+'>'+
          '<label class="check" style="margin-top:8px"><input type="checkbox" id="u_unlimited"'+
          (u.unlimited?' checked':'')+' onchange="toggleUnlimited()"> 无限额度</label>'+
          '<div class="hint">1 M = 1,000,000 tokens。不勾无限且填 0 表示不允许调用。</div></div>'+
        '<div class="form-row"><label>每日额度（M tokens，0=不限）</label>'+
          '<input type="number" id="u_daily" min="0" step="0.01" value="'+mValue(u.dailyQuota)+'">'+
          '<div class="hint">按重置时间点每天清零，与总额度同时生效，任一用尽即返回 429。</div></div>'+
      '</div>'+
      '<div class="form-row"><label>备注</label><input type="text" id="u_note" value="'+esc(u.note)+
        '" placeholder="可选"></div>'+
      '<label class="check"><input type="checkbox" id="u_enabled"'+(u.enabled?' checked':'')+'> 启用该用户</label>'+
    '</div>'+
    '<div class="mf"><button class="btn" onclick="closeModal()">取消</button>'+
      '<button class="btn primary" onclick="saveUser()">保存用户</button></div>';
}

function toggleUnlimited(){
  document.getElementById('u_quota').disabled=document.getElementById('u_unlimited').checked;
}

function genKey(){
  var chars='0123456789abcdef';
  var s='sk-';
  if(window.crypto&&window.crypto.getRandomValues){
    var arr=new Uint8Array(24); window.crypto.getRandomValues(arr);
    for(var i=0;i<arr.length;i++) s+=chars[arr[i]&15];
  }else{
    for(var k=0;k<48;k++) s+=chars[Math.floor(Math.random()*16)];
  }
  document.getElementById('u_key').value=s;
}

function bindModal(){
  if(!MODAL) return;
  var m=MODAL;
  if(m.type==='group'){
    var g=m.data;
    var nm=document.getElementById('g_name');
    if(nm) nm.oninput=function(){ g.name=this.value; };
    var pf=document.getElementById('g_prefix');
    if(pf) pf.oninput=function(){ g.prefix=this.value; };
    var als=document.querySelectorAll('#overlay .alias');
    for(var ai=0;ai<als.length;ai++){
      als[ai].oninput=function(){
        var mi=parseInt(this.getAttribute('data-mi'),10);
        var gm=(g.models||[])[mi];
        if(gm) gm.name=this.value;
      };
    }
    var pks=document.querySelectorAll('#overlay .pr-pick');
    for(var pk=0;pk<pks.length;pk++){
      pks[pk].onchange=function(){
        var mi=parseInt(this.getAttribute('data-mi'),10);
        var gm=(g.models||[])[mi];
        if(gm) gm.promptId=this.value;
      };
    }
    var cbs=document.querySelectorAll('#overlay [data-gm]');
    for(var k=0;k<cbs.length;k++){
      cbs[k].onchange=function(){
        var k2=parseInt(this.getAttribute('data-gk'),10);
        var name=this.getAttribute('data-name');
        var upId=g.upstreamIds[k2];
        if(this.checked){
          if(!groupModel(g,upId,name)) g.models.push({upstreamId:upId, model:name, name:'', promptId:''});
        }else{
          g.models=(g.models||[]).filter(function(x){return !(x.upstreamId===upId&&x.model===name);});
        }
        renderModal();
      };
    }
    var fs=document.querySelectorAll('#overlay .mfilter');
    for(var q=0;q<fs.length;q++){
      fs[q].oninput=function(){
        filterGroupModels(parseInt(this.getAttribute('data-gk'),10),this.value);
      };
    }
  } else if(m.type==='prompt'){
    var pc=m.data;
    var pn=document.getElementById('pc_name');
    if(pn) pn.oninput=function(){ pc.name=this.value; };
    var pfe=document.querySelectorAll('#overlay .pc-find-ed, #overlay .pc-rep-ed');
    for(var pe=0;pe<pfe.length;pe++){
      pfe[pe].oninput=function(){
        var ri=parseInt(this.getAttribute('data-ri'),10);
        var r=(pc.rules||[])[ri];
        if(!r) return;
        if(String(this.className).indexOf('pc-find-ed')>=0) r.find=this.value;
        else r.replace=this.value;
      };
    }
  } else if(m.type==='upstream'){
    var u=m.data;
)HTML";
static const char* kAdminJs7 = R"HTML(    var bind=function(id,fn){ var el=document.getElementById(id); if(el) el.oninput=fn; };
    bind('up_name',function(){ u.name=this.value; });
    bind('up_baseUrl',function(){ u.baseUrl=this.value; });
    bind('up_apiKey',function(){ u.apiKey=this.value; });
    bind('up_dailyLimitM',function(){ u.dailyLimitM=Math.max(0,parseFloat(this.value)||0); });
    var ma=document.getElementById('up_ma');
    if(ma) ma.onkeydown=function(e){ if(e.key==='Enter'){ e.preventDefault(); addUpModel(); } };
  }
}

function editGroup(i){
  var g=null;
  if(i===null||i===undefined){
    g={id:'',name:'',prefix:'',upstreamIds:[],models:[]};
  }else{
    g=clone(CFG.groups[i]);
    if(!g.upstreamIds) g.upstreamIds=[];
    if(!g.models) g.models=[];
  }
  MODAL={type:'group',index:i,data:g};
  renderModal();
}

function saveGroup(){
  var g=MODAL.data;
  g.name=(g.name||'').trim();
  if(!g.name){ toast('请填写分组名称',true); return; }
  g.prefix=(g.prefix||'').trim();
  if(!g.models) g.models=[];
  if(!g.upstreamIds) g.upstreamIds=[];
  var uids=[];
  for(var i=0;i<g.upstreamIds.length;i++){
    var id=g.upstreamIds[i];
    if(!upById(id)||uids.indexOf(id)>=0) continue;
    uids.push(id);
  }
  g.upstreamIds=uids;
  var ms=[], seen={};
  var pcIds={}, pcs=CFG.promptConfigs||[];
  for(var pi=0;pi<pcs.length;pi++) pcIds[pcs[pi].id]=true;
  for(var k=0;k<g.models.length;k++){
    var gm=g.models[k];
    if(!gm||uids.indexOf(gm.upstreamId)<0||!gm.model) continue;
    var pid=gm.promptId||'';
    if(pid && !pcIds[pid]) pid='';
    var nm=String(gm.name||'').trim();
    if(nm===gm.model) nm='';
    var sig=gm.upstreamId+'\u0000'+gm.model+'\u0000'+nm+'\u0000'+pid;
    if(seen[sig]) continue;
    seen[sig]=true;
    ms.push({upstreamId:gm.upstreamId, model:gm.model, name:nm, promptId:pid});
  }
  g.models=ms;
  var payload=clone(CFG);
  delete payload.usage;
  var list=payload.groups||[];
  var gsave=clone(g);
  if(MODAL.index===null||MODAL.index===undefined){
    list.push(gsave);
  }else{
    list[MODAL.index]=gsave;
  }
  payload.groups=list;
  sendConfig(payload,'分组已保存');
}

function delGroup(i){
  var g=CFG.groups[i];
  if(!confirm('删除分组「'+g.name+'」？引用它的用户将失去该分组。')) return;
  var payload=clone(CFG);
  delete payload.usage;
  payload.groups.splice(i,1);
  payload.users.forEach(function(u){
    u.groupIds=(u.groupIds||[]).filter(function(id){return id!==g.id;});
  });
  sendConfig(payload,'分组已删除');
}

function editUser(i){
  var u;
  if(i===null||i===undefined){
    u={id:'',name:'',apiKey:'',note:'',unlimited:false,enabled:true,quota:1000000,dailyQuota:0,groupIds:[],created:0};
    var gs=CFG.groups||[];
    for(var k=0;k<gs.length;k++) u.groupIds.push(gs[k].id);
  }else{
    u=clone(CFG.users[i]);
  }
  MODAL={type:'user',index:i,data:u};
  renderModal();
}

function saveUser(){
  var u=MODAL.data;
  u.name=(document.getElementById('u_name').value||'').trim();
  if(!u.name){ toast('请填写用户名',true); return; }
  u.apiKey=(document.getElementById('u_key').value||'').trim();
  u.note=document.getElementById('u_note').value||'';
  u.unlimited=document.getElementById('u_unlimited').checked;
  u.quota=mToTokens(document.getElementById('u_quota').value);
  u.dailyQuota=mToTokens(document.getElementById('u_daily').value);
  u.enabled=document.getElementById('u_enabled').checked;
  u.groupIds=[];
  var cbs=document.querySelectorAll('#overlay [data-g]');
  for(var i=0;i<cbs.length;i++){
    if(cbs[i].checked) u.groupIds.push(cbs[i].getAttribute('data-g'));
  }
  var payload=clone(CFG);
  delete payload.usage;
  var list=payload.users||[];
  if(MODAL.index===null||MODAL.index===undefined) list.push(u);
  else list[MODAL.index]=u;
  payload.users=list;
  sendConfig(payload,'用户已保存');
}

function delUser(i){
  var u=CFG.users[i];
  if(!confirm('删除用户「'+u.name+'」？其 APIKey 将立即失效。')) return;
  var payload=clone(CFG);
  delete payload.usage;
  payload.users.splice(i,1);
  sendConfig(payload,'用户已删除');
}

function sendConfig(payload,okMsg){
  if(BUSY) return;
  BUSY=true;
  var oldPort=CFG.settings.port;
  api('/api/config','POST',payload).then(function(r){
    BUSY=false;
    if(r.status!==200||!r.data||!r.data.ok){
      toast((r.data&&r.data.error&&r.data.error.message)||'保存失败',true);
      return;
    }
    closeModal();
    toast(okMsg);
    var newPort=r.data.port;
    if(r.data.rebind&&newPort!==oldPort){
      var link='http://127.0.0.1:'+newPort+'/';
      toast('端口已切换至 '+newPort+'，正在跳转...');
      setTimeout(function(){ location.href=link; },900);
      return;
    }
    loadAll().then(function(){ render(); });
  });
}

function bindView(){
  var ucb=document.getElementById('updCheck');
  if(ucb) ucb.onclick=function(){ checkUpdate(this); };
  var uab=document.getElementById('updApply');
  if(uab) uab.onclick=function(){ applyUpdate(this); };
  var tds=document.querySelectorAll('#app [data-trend]');
  for(var ti=0;ti<tds.length;ti++){
    tds[ti].onclick=function(){
      setTrend(parseInt(this.getAttribute('data-trend'),10),0);
    };
  }
  var tss=document.querySelectorAll('#app [data-trend-shift]');
  for(var ts=0;ts<tss.length;ts++){
    tss[ts].onclick=function(){
      var dir=parseInt(this.getAttribute('data-trend-shift'),10)||1;
      setTrend(TREND_DAYS,Math.max(0,TREND_OFF+dir*TREND_DAYS));
    };
  }
  var rbs=document.querySelectorAll('#app [data-range]');
  for(var i=0;i<rbs.length;i++){
    rbs[i].onclick=function(){
      RANGE=this.getAttribute('data-range');
      render();
    };
  }
  var lgs=document.querySelectorAll('#app [data-series]');
  for(var j=0;j<lgs.length;j++){
    lgs[j].onclick=function(){
      var n=this.getAttribute('data-series');
      if(HIDDEN[n]) delete HIDDEN[n]; else HIDDEN[n]=true;
      render();
    };
  }
  var acts=document.querySelectorAll('#app [data-sec-action]');
  for(var k=0;k<acts.length;k++){
    acts[k].onclick=function(){
      var act=this.getAttribute('data-sec-action');
      var ip=this.getAttribute('data-ip')||'';
      if(act==='blacklist'&&!confirm('拉黑 '+ip+' 后该 IP 访问任何路径都不会有响应，确定？')) return;
      if(act==='clear'&&!ip&&!confirm('清除全部失败记录？（不会解除全局锁定，如需解锁请点「解除锁定」）')) return;
      secAction(act,ip);
    };
  }
  var rms=document.querySelectorAll('#app [data-sec-remove]');
  for(var ri=0;ri<rms.length;ri++){
    rms[ri].onclick=function(e){
      if(e) e.preventDefault();
      secAction(this.getAttribute('data-sec-remove'),this.getAttribute('data-ip'));
    };
  }
  var wlAdd=document.getElementById('sec_wl_add');
  if(wlAdd){
    wlAdd.onclick=function(){
      var v=(document.getElementById('sec_wl').value||'').trim();
      if(!v) return;
      secAction('whitelist-add',v);
    };
  }
  var blAdd=document.getElementById('sec_bl_add');
  if(blAdd){
    blAdd.onclick=function(){
      var v=(document.getElementById('sec_bl').value||'').trim();
      if(!v) return;
      if(!confirm('拉黑 '+v+' 后该 IP 访问任何路径都不会有响应，确定？')) return;
      secAction('blacklist',v);
    };
  }
  var s=document.getElementById('saveSettings');
  if(s){
    s.onclick=function(){
      var port=parseInt(document.getElementById('s_port').value,10);
      if(!(port>0&&port<65536)){ toast('端口不合法',true); return; }
      var pub=document.getElementById('s_public').checked;
      var fl=parseInt(document.getElementById('s_fail').value,10);
      if(!(fl>=0&&fl<=99)){ toast('熔断阈值需在 0 - 99 之间',true); return; }
      var oh=parseFloat(document.getElementById('s_offset').value);
      if(!isFinite(oh)||oh<-12||oh>12){ toast('重置偏移需在 -12 到 12 小时之间',true); return; }
      var np=document.getElementById('s_pw').value||'';
      if(np&&np.length<4){ toast('密码至少 4 位',true); return; }
      var payload=clone(CFG);
      delete payload.usage;
      payload.settings.port=port;
      payload.settings.siteName=document.getElementById('s_name').value||'AI Relay';
      payload.settings.panelPublic=pub;
      payload.settings.failLimit=fl;
      payload.settings.resetOffsetMinutes=Math.round(oh*60);
      var go=function(){ sendConfig(payload,'设置已保存'); };
      if(!np){ go(); return; }
      s.disabled=true;
      api('/api/auth').then(function(a){
        s.disabled=false;
        if(!a.data||!a.data.salt){ toast('无法获取登录参数',true); return; }
        payload.settings.adminPasswordHash=kdfHash(a.data.salt,np);
        go();
      });
    };
  }
}

/* ---------------- boot ---------------- */

function boot(){
  api('/api/session').then(function(s){
    if(s.data&&s.data.version) VER=s.data.version;
    if(s.data&&s.data.ok){
      loadAll().then(function(){ render(); });
    }else{
      location.replace('/');
    }
  });
}
boot();
)HTML";

const std::string& loginHtml() {
    static const std::string s = std::string(kLoginHtml1);
    return s;
}

const std::string& loginJs() {
    static const std::string s = std::string(kLoginJs1);
    return s;
}

const std::string& hashJs() {
    static const std::string s = std::string(kHashJs1);
    return s;
}

const std::string& adminHtml() {
    static const std::string s = std::string(kAdminHtml1) + kAdminHtml2;
    return s;
}

const std::string& adminJs() {
    static const std::string s = std::string(kAdminJs1) + kAdminJs2 + kAdminJs3 + kAdminJs4 + kAdminJs5 + kAdminJs6 + kAdminJs7;
    return s;
}

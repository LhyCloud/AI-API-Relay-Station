function upOptions(selected){
  var us=CFG.upstreams||[], out='';
  for(var i=0;i<us.length;i++){
    if(selected.indexOf(us[i].id)>=0) continue;
    out+='<option value="'+esc(us[i].id)+'">'+esc(us[i].name||us[i].baseUrl)+'</option>';
  }
  return out;
}

function groupForm(g){
  prInitGroup(g);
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
        '<span class="hint" style="margin:0">勾选上游模型后可设置对外名称与提示词替换（只改 system，不动 tools 工具定义）</span></div>'+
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
function groupUpBox(g, u, k){
  var names=groupPool(u, g);
  var sel=0, ms=g.models||[];
  for(var z=0;z<ms.length;z++) if(ms[z].upstreamId===u.id) sel++;
  var rows='';
  for(var m=0;m<names.length;m++){
    var n=names[m], gm=groupModel(g,u.id,n), checked=!!gm;
    var bkey=u.id+'|'+n;
    var cnt=checked?prRuleCount(prDraftFor(g,u.id,n)):0;
    var open=prOpenRef(g,bkey)>=0;
    rows+='<div class="mrow-wrap" data-row="'+esc(n)+'"><div class="mrow">'+
      '<label class="check"><input type="checkbox" data-gm="1" data-gk="'+k+'" data-name="'+esc(n)+'"'+
      (checked?' checked':'')+'> <span class="mono" title="'+esc(n)+'">'+esc(n)+'</span></label>';
    if(checked){
      rows+='<input type="text" class="alias" data-gk="'+k+'" data-name="'+esc(n)+'" value="'+esc(gm.name||'')+
        '" placeholder="对外名称（可选）">'+
        '<button class="btn sm pr-toggle'+(cnt?' on':'')+'" data-bkey="'+esc(bkey)+'" title="给该模型设置提示词替换">'+
        '提示词'+(cnt?' ('+cnt+')':'')+'</button>';
    }else{
      rows+='<span class="hint" style="margin:0;flex:1">未选中</span>';
    }
    rows+='</div>'+(open?prEditorHtml(g,bkey):'')+'</div>';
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

/* ---- 按模型的提示词替换（规则存于 CFG.promptRules，按对外模型名匹配） ---- */
function normPrefix(g){
  var p=String((g&&g.prefix)||'').trim();
  if(!p) p=String((g&&g.name)||'').trim()+'/';
  if(p.charAt(p.length-1)!=='/') p+='/';
  return p;
}
function rowKey(g, gm){ return normPrefix(g)+exposedOf(gm); }
function bkeyOf(upId, model){ return upId+'|'+model; }
function rulesFor(modelKey){
  var out=[], cf=CFG.promptRules||[];
  for(var q=0;q<cf.length;q++) if(cf[q]&&cf[q].model===modelKey) out.push({find:cf[q].find||'',replace:cf[q].replace||''});
  return out;
}
/* 规则草稿挂在分组对象的不可枚举属性上（clone/提交不会序列化）：
   _prDraft[bkey]=[{find,replace}]  bkey=上游ID|上游模型名
   _prOld[bkey]=打开弹框时该绑定的对外模型名（保存时据此移除旧规则）
   _prOpen=[bkey...]  当前展开编辑器的行 */
function prInitGroup(g){
  if(!g||typeof g!=='object') return;
  if(Object.prototype.hasOwnProperty.call(g,'_prDraft')) return;
  var draft={}, old={}, open=[];
  var ms=(g.models||[]);
  for(var i=0;i<ms.length;i++){
    var gm=ms[i], bk=bkeyOf(gm.upstreamId, gm.model);
    if(Object.prototype.hasOwnProperty.call(draft,bk)) continue;
    old[bk]=rowKey(g, gm);
    draft[bk]=rulesFor(old[bk]);
  }
  Object.defineProperty(g,'_prDraft',{value:draft,writable:true,enumerable:false,configurable:true});
  Object.defineProperty(g,'_prOld',{value:old,writable:true,enumerable:false,configurable:true});
  Object.defineProperty(g,'_prOpen',{value:open,writable:true,enumerable:false,configurable:true});
}
function prDraftFor(g, upId, model){
  prInitGroup(g);
  var d=g._prDraft||{}, bk=bkeyOf(upId,model);
  if(!Object.prototype.hasOwnProperty.call(d,bk)){
    var gm=groupModel(g,upId,model);
    var ek=gm?rowKey(g,gm):'';
    d[bk]=ek?rulesFor(ek):[];
    if(ek) g._prOld[bk]=ek;
  }
  return d[bk];
}
function prOpenRef(g,bk){
  var o=(g&&g._prOpen)||[];
  for(var i=0;i<o.length;i++) if(o[i]===bk) return i;
  return -1;
}
function prToggle(bk){
  var g=MODAL&&MODAL.data;
  if(!g) return;
  prInitGroup(g);
  var idx=prOpenRef(g,bk);
  if(idx>=0) g._prOpen.splice(idx,1);
  else g._prOpen.push(bk);
  renderModal();
}
function prAddRule(bk){
  var g=MODAL&&MODAL.data;
  if(!g) return;
  prInitGroup(g);
  var d=g._prDraft;
  if(!Object.prototype.hasOwnProperty.call(d,bk)) d[bk]=[];
  d[bk].push({find:'',replace:''});
  if(prOpenRef(g,bk)<0) g._prOpen.push(bk);
  renderModal();
}
function prDelRule(bk,ri){
  var g=MODAL&&MODAL.data;
  if(!g) return;
  prInitGroup(g);
  var rs=g._prDraft[bk]||[];
  if(ri>=0&&ri<rs.length) rs.splice(ri,1);
  renderModal();
}
function prRuleCount(rs){
  var n=0;
  for(var i=0;i<rs.length;i++){ if(rs[i].find||rs[i].replace) n++; }
  return n;
}
function prEditorHtml(g,bkey){
  var p=bkey.indexOf('|'), upId=bkey.substring(0,p), model=bkey.substring(p+1);
  var rs=prDraftFor(g,upId,model);
  var gm=groupModel(g,upId,model);
  var key=gm?rowKey(g,gm):(normPrefix(g)+model);
  var rows='';
  for(var k=0;k<rs.length;k++){
    rows+='<div class="pr-rule">'+
      '<div class="pr-col"><label>查找</label>'+
        '<textarea class="pr-find-ed" data-bkey="'+esc(bkey)+'" data-ri="'+k+
        '" rows="2" placeholder="要替换掉的文字（留空 = 整段替换 system 消息）">'+esc(rs[k].find)+'</textarea></div>'+
      '<div class="pr-col"><label>替换为</label>'+
        '<textarea class="pr-rep-ed" data-bkey="'+esc(bkey)+'" data-ri="'+k+
        '" rows="2" placeholder="替换后的文字（查找非空时可留空表示删除）">'+esc(rs[k].replace)+'</textarea></div>'+
      '<button class="btn sm danger pr-del" data-bkey="'+esc(bkey)+'" data-ri="'+k+'">删除</button>'+
    '</div>';
  }
  if(!rs.length) rows='<div class="hint" style="margin:4px 0">该模型还没有提示词替换规则。</div>';
  return '<div class="pr-ed">'+
    '<div class="hint">只对发给 <code>'+esc(key)+'</code> 的请求生效：只改写 system 消息文本，'+
    '「tools」工具定义、tool 消息与其它角色原样转发。查找留空 = 整段替换；'+
    '同一模型可配多条，按顺序依次生效，保存分组后立即生效。</div>'+
    rows+
    '<button class="btn sm pr-add" data-bkey="'+esc(bkey)+'">+ 添加规则</button>'+
  '</div>';
}
/* 保存分组时合并规则：本分组打开时已有绑定的对外名（_prOld）与当前对外名对应旧规则移除，
   写入草稿规则，其它模型（含 *）的规则原样保留。 */
function collectGroupPromptRules(g){
  prInitGroup(g);
  var d=g._prDraft||{}, old=g._prOld||{}, ms=g.models||[];
  var oldset={}, curset={};
  for(var ok in old) if(Object.prototype.hasOwnProperty.call(old,ok)) oldset[old[ok]]=true;
  for(var i=0;i<ms.length;i++) curset[rowKey(g,ms[i])]=true;
  var all=CFG.promptRules||[], out=[];
  for(var a=0;a<all.length;a++){
    if(!all[a]) continue;
    if(oldset[all[a].model]||curset[all[a].model]) continue;
    out.push(clone(all[a]));
  }
  var seen={};
  for(var j=0;j<ms.length;j++){
    var gm=ms[j], bk=bkeyOf(gm.upstreamId,gm.model);
    var rs=Object.prototype.hasOwnProperty.call(d,bk)?(d[bk]||[]):[];
    var ek=rowKey(g,gm);
    for(var r=0;r<rs.length;r++){
      if(!rs[r].find&&!rs[r].replace) continue;
      var sig=ek+'\u0000'+rs[r].find+'\u0000'+rs[r].replace;
      if(seen[sig]) continue;
      seen[sig]=true;
      out.push({model:ek,find:rs[r].find||'',replace:rs[r].replace||''});
    }
  }
  return out;
}

function addGroupUp(){
  var g=MODAL&&MODAL.data;
  var sel=document.getElementById('g_up_add');
  if(!g||!sel||!sel.value) return;
  if((g.upstreamIds||[]).indexOf(sel.value)>=0) return;
  g.upstreamIds=(g.upstreamIds||[]).concat([sel.value]);
  renderModal();
}
function removeGroupUp(k){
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

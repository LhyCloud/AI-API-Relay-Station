# -*- coding: utf-8 -*-
import io, re, collections
LOG = r"D:\DSH\ai-relay\relay.log"
lines = io.open(LOG, encoding="utf-8", errors="replace").read().split("\n")
TS = re.compile(r"^\[(\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2})\] (.*)$")
events = []
for ln in lines:
    m = TS.match(ln.strip("\r"))
    if not m: continue
    msg = m.group(2)
    if msg.startswith("管理员登录成功") or msg.startswith("安全设置") or msg.startswith("服务已启动") or msg.startswith("服务已停止") or msg.startswith("配置已保存") or msg.startswith("登录失败") or msg.startswith("登录被拒绝") or msg.startswith("已重置"):
        events.append((m.group(1), msg))
print("== admin / security / lifecycle ==")
for t, m in events:
    if m.startswith("配置已保存"): continue
    print(" %s  %s" % (t, m))
print("\nconfig saves: first %s last %s count %d" % (events[[i for i,e in enumerate(events) if e[1]=="配置已保存"][0]][0] if any(e[1]=="配置已保存" for e in events) else "?", "", sum(1 for e in events if e[1]=="配置已保存")))

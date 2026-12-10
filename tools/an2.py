# -*- coding: utf-8 -*-
import io, re, collections, json
LOG = r"D:\DSH\ai-relay\relay.log"
lines = io.open(LOG, encoding="utf-8", errors="replace").read().split("\n")
TS = re.compile(r"^\[(\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2})\] (.*)$")
USE = re.compile(r"^(\S+)  ([\d.,]+)\+([\d.,]+) tokens  (\S+)  via (\S+?)(?:（[^）]*）)?\s*$")
FAIL = re.compile(r"^(\S+)  (\S+) via (\S+?) -> (.*)$")
other = collections.Counter()
users = collections.Counter()
stat = collections.Counter()
via = collections.Counter()
pull = collections.Counter()
started = collections.Counter()
tot_prompt = tot_comp = tot_req = 0
bad = 0
for ln in lines:
    m = TS.match(ln.strip("\r"))
    if not m: 
        if ln.strip(): bad += 1
        continue
    ts, msg = m.group(1), m.group(2)
    u = USE.match(msg)
    if u:
        users[u.group(1)] += 1
        stat[u.group(4)] += 1
        via[u.group(5)] += 1
        tot_req += 1
        continue
    f = FAIL.match(msg)
    if f:
        other["FAIL"] += 1
        via[f.group(3)] += 1
        stat[f.group(2)] += 1
        users[f.group(1)] += 1
        continue
    if msg.startswith("拉取模型列表"):
        pull[msg] += 1
        continue
    if msg.startswith("服务已启动"):
        started[msg] += 1
        continue
    key = re.sub(r"\d+", "#", msg)
    other[key] += 1
print("bad lines:", bad, "| usage lines:", tot_req)
print("\n== users ==")
for k, v in users.most_common(): print("  %-8s %d" % (k, v))
print("\n== via (group/api) ==")
for k, v in via.most_common(): print("  %-45s %d" % (k, v))
print("\n== statModel (prefix+model) ==")
for k, v in stat.most_common(): print("  %-45s %d" % (k, v))
print("\n== 拉取模型列表 ==")
for k, v in pull.most_common(): print("  %-60s %d" % (k, v))
print("\n== 服务已启动 ==")
for k, v in started.most_common(): print("  %-60s %d" % (k, v))
print("\n== other ==")
for k, v in other.most_common(40): print("  %-70s %d" % (k, v))

# -*- coding: utf-8 -*-
import io, re, collections, json
LOG = r"D:\DSH\ai-relay\relay.log"
lines = io.open(LOG, encoding="utf-8", errors="replace").read().split("\n")
TS = re.compile(r"^\[(\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2})\] (.*)$")
USE = re.compile(r"^(\S+)  ([\d.,]+)\+([\d.,]+) tokens  (\S+)  via (\S+?)(?:（[^）]*）)?\s*$")
FAIL = re.compile(r"^(\S+)  (\S+) via (\S+?) -> (.*)$")
first = {}
last = {}
def touch(key, ts):
    if key not in first: first[key] = ts
    last[key] = ts
rare = collections.Counter()
for ln in lines:
    m = TS.match(ln.strip("\r"))
    if not m: continue
    ts, msg = m.groups()
    u = USE.match(msg)
    if u:
        touch("user:" + u.group(1), ts); touch("via:" + u.group(5), ts); touch("model:" + u.group(4), ts)
        continue
    f = FAIL.match(msg)
    if f:
        touch("via:" + f.group(3), ts); touch("model:" + f.group(2), ts); touch("user:" + f.group(1), ts)
        continue
    k = re.sub(r"\d+", "#", msg)
    rare[k] += 1
    touch("event:" + k, ts)
out = []
for k in sorted(first):
    out.append("%-60s %s  ->  %s" % (k, first[k], last[k]))
print("\n".join(out))
print("\n== rare events ==")
for k, v in rare.most_common():
    if v <= 12: print("  %-70s %d" % (k[:70], v))
io.open("tools/report1.txt", "w", encoding="utf-8").write("\n".join(out))

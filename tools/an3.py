# -*- coding: utf-8 -*-
import io, re, collections
LOG = r"D:\DSH\ai-relay\relay.log"
lines = io.open(LOG, encoding="utf-8", errors="replace").read().split("\n")
TS = re.compile(r"^\[(\d{4}-\d{2}-\d{2}) (\d{2}:\d{2}:\d{2})\] (.*)$")
FAIL = re.compile(r"^(\S+)  (\S+) via (\S+?) -> (.*)$")
days = collections.Counter()
detail = collections.Counter()
per_user_group = collections.Counter()
fail_limit = collections.Counter()
for ln in lines:
    m = TS.match(ln.strip("\r"))
    if not m: continue
    d, t, msg = m.group(1), m.group(2), m.group(3)
    days[d] += 1
    f = FAIL.match(msg)
    if f:
        detail[re.sub(r"^上游返回 \d+", "上游返回 #", f.group(4))] += 1
        continue
    if msg.startswith("连续异常") : continue
    mm = re.search(r"连续异常 (\d+)/(\d+)", msg)
    if mm: fail_limit[mm.group(2)] += 1
print("== days (first/last, total) ==")
ds = sorted(days)
print(ds[0], "->", ds[-1], "| days:", len(ds))
for d in ds: print("  %s %6d" % (d, days[d]))
print("\n== failLimit seen ==", fail_limit)
print("\n== failure details ==")
for k, v in detail.most_common(30): print("  %-80s %d" % (k[:80], v))

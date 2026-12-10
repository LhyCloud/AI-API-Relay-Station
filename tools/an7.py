# -*- coding: utf-8 -*-
import io, re, collections
LOG = r"D:\DSH\ai-relay\relay.log"
lines = io.open(LOG, encoding="utf-8", errors="replace").read().split("\n")
TS = re.compile(r"^\[(\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2})\] (.*)$")
FAIL = re.compile(r"^(\S+)  (\S+) via (\S+?) -> (.*)$")
req = collections.Counter()
for ln in lines:
    m = TS.match(ln.strip("\r"))
    if not m: continue
    f = FAIL.match(m.group(2))
    if f: req[f.group(2)] += 1
for k, v in req.most_common(): print("  %-40s %d" % (k, v))

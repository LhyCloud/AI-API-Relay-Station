# -*- coding: utf-8 -*-
import io, re, collections
LOG = r"D:\DSH\ai-relay\relay.log"
lines = io.open(LOG, encoding="utf-8", errors="replace").read().split("\n")
TS = re.compile(r"^\[(\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2})\] (.*)$")
USE = re.compile(r"^(\S+)  ([\d.,]+)\+([\d.,]+) tokens  (\S+)  via (\S+?)(?:（[^）]*）)?\s*$")
FAIL = re.compile(r"^(\S+)  (\S+) via (\S+?) -> (.*)$")
triple = collections.Counter()
ug = collections.Counter()
for ln in lines:
    m = TS.match(ln.strip("\r"))
    if not m: continue
    msg = m.group(2)
    u = USE.match(msg)
    if u:
        user, model, via = u.group(1), u.group(4), u.group(5)
        g = model.split("/")[0]
        triple[(via, model)] += 1
        ug[(user, model)] += 1
        continue
    f = FAIL.match(msg)
    if f:
        triple[(f.group(3), f.group(2))] += 1
        ug[(f.group(1), f.group(2))] += 1
print("== via -> models ==")
cur = None
for (via, model), n in sorted(triple.items()):
    if via != cur:
        print("\n[%s]" % via); cur = via
    print("   %-35s %d" % (model, n))
print("\n== user -> models ==")
cur = None
for (user, model), n in sorted(ug.items()):
    print("  %-6s %-32s %d" % (user, model, n))

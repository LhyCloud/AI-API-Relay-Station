# -*- coding: utf-8 -*-
import io
p = r"D:\DSH\ai-relay\restored\recover_from_log.py"
s = io.open(p, encoding="utf-8", newline="").read().replace("\r\n", "\n")
s = s.replace('day + " " + m.group(2) + " " + m.group(2)', 'day + " " + m.group(2)')
io.open(p, "w", encoding="utf-8", newline="\n").write(s)
print([l for l in s.split("\n") if "user_first[user + \"@t\"] =" in l])
print([l for l in s.split("\n") if "GROUPS" in l or "Key" in l][:4])

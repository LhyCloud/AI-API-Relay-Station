# -*- coding: utf-8 -*-
import io
p = r"D:\DSH\ai-relay\restored\recover_from_log.py"
s = io.open(p, encoding="utf-8", newline="").read().replace("\r\n", "\n")
old = """        gids = []
        for model in sorted(user_models.get(name, [])):
            for g in groups:
                if model.startswith(g["prefix"]) and g["id"] not in gids:
                    gids.append(g["id"])"""
new = """        gids = []
        seen = set(user_models.get(name, []))
        for g in groups:                       # 按分组顺序，而不是按模型名排序
            if any(pfx.startswith(g["prefix"]) for pfx in seen):
                gids.append(g["id"])"""
assert old in s
io.open(p, "w", encoding="utf-8", newline="\n").write(s.replace(old, new, 1))
print("ok")

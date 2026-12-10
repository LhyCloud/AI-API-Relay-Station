# -*- coding: utf-8 -*-
import io
p = r"D:\DSH\ai-relay\restored\recover_from_log.py"
s = io.open(p, encoding="utf-8", newline="").read().replace("\r\n", "\n")
old = '''            g["apis"].append({
                "id": aid,
                "name": aname,
                "baseUrl": base,'''
new = '''            g["apis"].append({
                "id": aid,
                "name": aname,
                # 日志里没有出现过的地址：留一个显式的占位，面板保存才不会因空地址被拒
                "baseUrl": base if base else PLACEHOLDER,'''
assert old in s
s = s.replace(old, new, 1)
s = s.replace('GROUPS = [', 'PLACEHOLDER = "https://fill-me.invalid/v1"   # 日志无线索的上游地址占位\n\nGROUPS = [', 1)
io.open(p, "w", encoding="utf-8", newline="\n").write(s)
print("ok")

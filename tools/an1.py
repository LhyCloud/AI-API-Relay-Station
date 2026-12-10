# -*- coding: utf-8 -*-
import io, re, collections
LOG = r"D:\DSH\ai-relay\relay.log"
txt = io.open(LOG, encoding="utf-8", errors="replace").read()
print("chars:", len(txt))
for kw in ["sk-", "apiKey", "密钥", "额度", "白名单", "黑名单", "站点", "上限", "口令", "密码"]:
    print(kw, txt.count(kw))

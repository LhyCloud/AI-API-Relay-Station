# -*- coding: utf-8 -*-
import io
p = r"D:\DSH\ai-relay\restored\recover_from_log.py"
s = io.open(p, encoding="utf-8", newline="").read().replace("\r\n", "\n")

# 1) api 名字为空的（面板里没填名字，服务端保存时用地址当名字）直接写成地址
s = s.replace(
    '    ("CSSMJD", "JD/", [("", "https://s1.cssmapi.fun/v1"), ("Grok", "")]),',
    '    ("CSSMJD", "JD/", [("https://s1.cssmapi.fun/v1", "https://s1.cssmapi.fun/v1"), ("Grok", "")]),')
s = s.replace(
    '    ("\\u5b98Key\\u76f4\\u51fa", "\\u5b98Key\\u76f4\\u51fa/", [("", "https://api.deepseek.com/v1")]),',
    '    ("\\u5b98Key\\u76f4\\u51fa", "\\u5b98Key\\u76f4\\u51fa/", [("https://api.deepseek.com/v1", "https://api.deepseek.com/v1")]),')

# 2) 用完整时间戳排序用户（同一天里谁先出现）
s = s.replace(
    '            if user not in user_first:\n                user_first[user] = msg\n                user_first[user + "@t"] = day',
    '            if user not in user_first:\n                user_first[user] = msg\n                user_first[user + "@t"] = day + " " + m.group(2)')
s = s.replace(
    '            if user not in user_first:\n                user_first[user] = msg\n                user_first[user + "@t"] = day',
    '            if user not in user_first:\n                user_first[user] = msg\n                user_first[user + "@t"] = day + " " + m.group(2)')
io.open(p, "w", encoding="utf-8", newline="\n").write(s)
print("patched")

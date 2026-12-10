# -*- coding: utf-8 -*-
import io
p = r"D:\DSH\ai-relay\src\main.cpp"
s = io.open(p, encoding="utf-8", newline="").read()
pairs = [
 ('        std::printf("未找到配置文件，正在创建默认配置...\\n");',
  '        say("未找到配置文件，正在创建默认配置...");'),
 ('            std::printf("警告：无法写入 %s，请检查目录权限。\\n", cfgPath.c_str());',
  '            say("警告：无法写入 " + cfgPath + "，请检查目录权限。");'),
 ('        std::printf("数据恢复：%s\\n", store.loadNote().c_str());',
  '        say("数据恢复：" + store.loadNote());'),
 ('            std::printf("警告：无法写入 %s（%s）。\\n", cfgPath.c_str(),\n                        store.lastSaveError().c_str());',
  '            say("警告：无法写入 " + cfgPath + "（" + store.lastSaveError() + "）。");'),
 ('        std::printf("\\n严重：%s\\n", store.loadNote().c_str());',
  '        say("\\n严重：" + store.loadNote());'),
 ('        std::printf("      为避免覆盖你的数据，本次运行不会写盘。\\n");',
  '        say("      为避免覆盖你的数据，本次运行不会写盘。");'),
 ('        std::printf("      请先把 %s 改名备份或修好，再重新启动。\\n\\n", cfgPath.c_str());',
  '        say("      请先把 " + cfgPath + " 改名备份或修好，再重新启动。\\n");'),
 ('        std::printf("  首次运行的管理密码为 admin，请登录后立即修改\\n");',
  '        say("  首次运行的管理密码为 admin，请登录后立即修改");'),
 ('        std::printf("  注意：本次运行不写盘，改动不会保存\\n");',
  '        say("  注意：本次运行不写盘，改动不会保存");'),
 ('        std::printf("  数据保护：%s\\n", store.loadNote().c_str());',
  '        say("  数据保护：" + store.loadNote());'),
]
missing = []
for old, new in pairs:
    if old not in s:
        missing.append(old[:40])
    else:
        s = s.replace(old, new, 1)
io.open(p, "w", encoding="utf-8", newline="").write(s)
print("missing:", missing)

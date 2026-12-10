# -*- coding: utf-8 -*-
import io
for p in [r"D:\DSH\ai-relay\src\store.cpp", r"D:\DSH\ai-relay\src\store_stats.cpp"]:
    s = io.open(p, encoding="utf-8", newline="").read()
    n = s.count("dirty_ = true;")
    s = s.replace("dirty_ = true;", "bumpLocked();")
    io.open(p, "w", encoding="utf-8", newline="").write(s)
    print(p, "replaced", n)

import io
for f in [r"D:\DSH\ai-relay\src\main.cpp", r"D:\DSH\ai-relay\src\server.cpp", r"D:\DSH\ai-relay\src\store.cpp"]:
    b = open(f, "rb").read()
    try:
        t = b.decode("utf-8")
        bad = []
        print(f, "utf8 ok", len(b))
    except UnicodeDecodeError as e:
        print(f, "INVALID", e)
        # locate offending bytes
        for i in range(0, len(b)):
            try:
                b[i:i+3].decode("utf-8")
            except Exception:
                pass
        t = b.decode("utf-8", "replace")
    # 检查字面量里是否有孤立的全角字符被误当作格式以外的控制
    for n, line in enumerate(t.split("\n"), 1):
        if line.count('"') % 2 == 1:
            print("  odd quotes", n, line[:80])

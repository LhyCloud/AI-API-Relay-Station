#include "relay.h"

#include <cstdio>
#include <sstream>
#include <thread>
#include <iostream>
#include <atomic>

#include <shellapi.h>

namespace {

Store* g_store = nullptr;
std::atomic<bool> g_running(true);

// 直接按 UTF-8 输出一行：避免 printf 混排中文与 %s 时的格式告警
void say(const std::string& text) {
    std::string out = text + "\n";
    std::fwrite(out.data(), 1, out.size(), stdout);
    std::fflush(stdout);
}

BOOL WINAPI onConsoleEvent(DWORD type) {
    if (type == CTRL_C_EVENT || type == CTRL_BREAK_EVENT || type == CTRL_CLOSE_EVENT ||
        type == CTRL_SHUTDOWN_EVENT || type == CTRL_LOGOFF_EVENT) {
        if (g_store) g_store->save();
        serverStop();
        return TRUE;
    }
    return FALSE;
}

} // namespace

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    SetConsoleTitleA("AI Relay");

    std::string dir = util::exeDir();
    std::string cfgPath = dir + "\\relay-data.json";

    Store store;
    g_store = &store;
    LoadResult lr = store.load(cfgPath);
    if (lr == LoadResult::Created) {
        say("未找到配置文件，正在创建默认配置...");
        if (!store.save()) {
            say("警告：无法写入 " + cfgPath + "，请检查目录权限。");
        }
    } else if (lr == LoadResult::Recovered || lr == LoadResult::Corrupt) {
        say("数据恢复：" + store.loadNote());
        if (!store.save()) {
            say("警告：无法写入 " + cfgPath + "（" + store.lastSaveError() + "）。");
        }
    } else if (lr == LoadResult::Failed) {
        say("\n严重：" + store.loadNote());
        say("      为避免覆盖你的数据，本次运行不会写盘。");
        say("      请先把 " + cfgPath + " 改名备份或修好，再重新启动。\n");
    } else if (store.isDirty()) {
        store.save();
    }

    Config cfg = store.snapshot();
    std::ostringstream head;
    head << "\n  AI Relay " << RELAY_VERSION << "\n"
         << "  ----------------------------------------\n"
         << "  数据文件 : " << cfgPath << "\n"
         << "  管理面板 : http://127.0.0.1:" << cfg.settings.port << "/\n"
         << "  API 入口 : http://127.0.0.1:" << cfg.settings.port << "/v1\n"
         << "  面板访问 : " << (cfg.settings.panelPublic ? "允许公网" : "仅本机") << "\n"
         << "  ----------------------------------------";
    say(head.str());
    if (lr == LoadResult::Created) {
        say("  首次运行的管理密码为 admin，请登录后立即修改");
    } else if (lr == LoadResult::Failed) {
        say("  注意：本次运行不写盘，改动不会保存");
    }
    if (!store.writable()) {
        say("  数据保护：" + store.loadNote());
    }
    say("  命令: open 打开面板 | status 状态 | quit 退出\n");

    SetConsoleCtrlHandler(onConsoleEvent, TRUE);

    std::thread server([&store]() { serverRun(store); });
    server.detach();

    std::thread saver([]() {
        while (g_running.load()) {
            for (int i = 0; i < 10 && g_running.load(); ++i) Sleep(500);   // 5 秒一轮
            if (!g_running.load()) break;
            if (!g_store) continue;
            if (!g_store->writable()) continue;
            if (!g_store->isDirty()) continue;
            g_store->save();
        }
    });
    saver.detach();

    while (g_running.load()) {
        std::string line;
        if (!std::getline(std::cin, line)) {
            Sleep(200);
            continue;
        }
        std::string cmd = util::toLower(util::trim(line));
        if (cmd.empty()) continue;
        if (cmd == "quit" || cmd == "exit" || cmd == "q") {
            g_running.store(false);
        } else if (cmd == "open") {
            int port = store.port();
            std::string url = "http://127.0.0.1:" + std::to_string(port) + "/";
            ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        } else if (cmd == "status") {
            Config c = store.snapshot();
            std::ostringstream oss;
            oss << "  端口 " << c.settings.port << " | 分组 " << c.groups.size()
                << " | 用户 " << c.users.size() << " | 数据文件 " << cfgPath;
            if (!store.writable()) oss << "（受保护：不写盘）";
            say(oss.str());
        } else if (cmd == "help" || cmd == "?") {
            say("  open   在浏览器中打开管理面板");
            say("  status 显示当前状态");
            say("  quit   停止服务并退出");
        } else {
            say("  未知命令: " + cmd);
        }
    }

    serverStop();
    if (store.writable()) {
        if (!store.save()) {
            say("\n警告：退出时未能保存（" + store.lastSaveError() + "）");
            say("      下次启动会尝试从同目录的 " + cfgPath + ".tmp 恢复");
        }
    }
    say("\n已退出。");
    Sleep(400);
    return 0;
}

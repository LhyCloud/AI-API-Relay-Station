#include "relay.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <utility>

namespace {

json::Value toJson(const Upstream& a) {
    json::Value o = json::Value::object();
    o.set("id", json::Value::str(a.id));
    o.set("name", json::Value::str(a.name));
    o.set("baseUrl", json::Value::str(a.baseUrl));
    o.set("apiKey", json::Value::str(a.apiKey));
    json::Value av = json::Value::array();
    for (std::size_t i = 0; i < a.available.size(); ++i) av.push(json::Value::str(a.available[i]));
    o.set("available", av);
    o.set("dailyLimitM", json::Value::number(a.dailyLimitM));
    return o;
}

json::Value toJson(const Group& g) {
    json::Value o = json::Value::object();
    o.set("id", json::Value::str(g.id));
    o.set("name", json::Value::str(g.name));
    o.set("prefix", json::Value::str(g.prefix));
    json::Value ups = json::Value::array();
    for (std::size_t i = 0; i < g.upstreamIds.size(); ++i) ups.push(json::Value::str(g.upstreamIds[i]));
    o.set("upstreamIds", ups);
    json::Value ms = json::Value::array();
    for (std::size_t i = 0; i < g.models.size(); ++i) {
        json::Value m = json::Value::object();
        m.set("upstreamId", json::Value::str(g.models[i].upstreamId));
        m.set("model", json::Value::str(g.models[i].model));
        m.set("name", json::Value::str(g.models[i].name));
        m.set("promptId", json::Value::str(g.models[i].promptId));
        ms.push(m);
    }
    o.set("models", ms);
    return o;
}

json::Value toJson(const User& u) {
    json::Value o = json::Value::object();
    o.set("id", json::Value::str(u.id));
    o.set("name", json::Value::str(u.name));
    o.set("apiKey", json::Value::str(u.apiKey));
    o.set("note", json::Value::str(u.note));
    o.set("unlimited", json::Value::boolean(u.unlimited));
    o.set("enabled", json::Value::boolean(u.enabled));
    o.set("quota", json::Value::integer(u.quota));
    o.set("dailyQuota", json::Value::integer(u.dailyQuota));
    json::Value gs = json::Value::array();
    for (std::size_t i = 0; i < u.groupIds.size(); ++i) gs.push(json::Value::str(u.groupIds[i]));
    o.set("groupIds", gs);
    o.set("created", json::Value::integer(u.created));
    return o;
}

Upstream upstreamFromJson(const json::Value& o) {
    Upstream a;
    a.id = o.get("id").asString();
    a.name = o.get("name").asString();
    a.baseUrl = o.get("baseUrl").asString();
    a.apiKey = o.get("apiKey").asString();
    const json::Value& av = o.get("available");
    for (std::size_t i = 0; i < av.size(); ++i) a.available.push_back(av.at(i).asString());
    a.dailyLimitM = o.get("dailyLimitM").asNumber(0.0);
    if (a.dailyLimitM < 0) a.dailyLimitM = 0;
    return a;
}

Group groupFromJson(const json::Value& o) {
    Group g;
    g.id = o.get("id").asString();
    g.name = o.get("name").asString();
    g.prefix = o.get("prefix").asString();
    const json::Value& ups = o.get("upstreamIds");
    for (std::size_t i = 0; i < ups.size(); ++i) g.upstreamIds.push_back(ups.at(i).asString());
    const json::Value& ms = o.get("models");
    for (std::size_t i = 0; i < ms.size(); ++i) {
        const json::Value& m = ms.at(i);
        if (!m.isObject()) continue;
        GroupModel gm;
        gm.upstreamId = m.get("upstreamId").asString();
        gm.model = m.get("model").asString();
        gm.name = m.get("name").asString();
        gm.promptId = util::trim(m.get("promptId").asString());
        if (!gm.upstreamId.empty() && !gm.model.empty()) g.models.push_back(gm);
    }
    return g;
}

User userFromJson(const json::Value& o) {
    User u;
    u.id = o.get("id").asString();
    u.name = o.get("name").asString();
    u.apiKey = o.get("apiKey").asString();
    u.note = o.get("note").asString();
    u.unlimited = o.get("unlimited").asBool(false);
    u.enabled = o.get("enabled").asBool(true);
    u.quota = o.get("quota").asInt(0);
    u.dailyQuota = o.get("dailyQuota").asInt(0);
    const json::Value& gs = o.get("groupIds");
    for (std::size_t i = 0; i < gs.size(); ++i) u.groupIds.push_back(gs.at(i).asString());
    u.created = o.get("created").asInt(0);
    return u;
}

std::string makeId(const std::string& prefix) { return prefix + util::randomHex(6); }

bool parsesAsConfig(const std::string& text) {
    json::Value v;
    std::string err;
    if (!json::Value::parse(text, v, &err)) return false;
    return v.isObject();
}

bool hasAnyData(const std::string& text) {
    json::Value v;
    std::string err;
    if (!json::Value::parse(text, v, &err) || !v.isObject()) return false;
    return v.get("upstreams").size() > 0 || v.get("groups").size() > 0 || v.get("users").size() > 0;
}

std::string fileNameOf(const std::string& path) {
    std::size_t pos = path.find_last_of("\\/");
    return pos == std::string::npos ? path : path.substr(pos + 1);
}

} // namespace

void Store::seedDefaultsLocked() {
    cfg_.settings.adminSalt = util::randomHex(16);
    cfg_.settings.adminHash = util::kdfHash(cfg_.settings.adminSalt, "admin");
    bumpLocked();
}

bool Store::parseLocked(const std::string& text) {
    json::Value root;
    std::string err;
    if (!json::Value::parse(text, root, &err)) return false;
    if (!root.isObject()) return false;
    const json::Value& st = root.get("settings");
    bool needRehash = false;
    if (st.isObject()) {
        int p = (int)st.get("port").asInt(3344);
        if (p > 0 && p < 65536) cfg_.settings.port = p;
        std::string sn = st.get("siteName").asString();
        if (!sn.empty()) cfg_.settings.siteName = sn;
        cfg_.settings.panelPublic = st.get("panelPublic").asBool(true);
        cfg_.settings.adminSalt = util::trim(st.get("adminSalt").asString());
        cfg_.settings.adminHash = util::trim(st.get("adminHash").asString());
        cfg_.settings.ipWhitelist.clear();
        const json::Value& wl = st.get("ipWhitelist");
        for (std::size_t i = 0; i < wl.size(); ++i) {
            std::string v = util::trim(wl.at(i).asString());
            if (!v.empty()) cfg_.settings.ipWhitelist.push_back(v);
        }
        cfg_.settings.ipBlacklist.clear();
        const json::Value& bl = st.get("ipBlacklist");
        for (std::size_t i = 0; i < bl.size(); ++i) {
            std::string v = util::trim(bl.at(i).asString());
            if (!v.empty()) cfg_.settings.ipBlacklist.push_back(v);
        }
        int fl = (int)st.get("failLimit").asInt(kDefaultFailLimit);
        if (fl < 0) fl = 0;
        if (fl > 99) fl = 99;
        cfg_.settings.failLimit = fl;
        int off = (int)st.get("resetOffsetMinutes").asInt(0);
        if (off < -720) off = -720;
        if (off > 720) off = 720;
        cfg_.settings.resetOffsetMinutes = off;
        std::string legacy = st.get("adminPassword").asString();
        if (cfg_.settings.adminSalt.empty() || cfg_.settings.adminHash.empty()) {
            if (cfg_.settings.adminSalt.empty()) cfg_.settings.adminSalt = util::randomHex(16);
            cfg_.settings.adminHash = util::kdfHash(cfg_.settings.adminSalt,
                                                    legacy.empty() ? std::string("admin") : legacy);
            needRehash = true;
        }
    } else {
        cfg_.settings.adminSalt = util::randomHex(16);
        cfg_.settings.adminHash = util::kdfHash(cfg_.settings.adminSalt, "admin");
        needRehash = true;
    }
    if (needRehash) bumpLocked();
    cfg_.upstreams.clear();
    const json::Value& ups = root.get("upstreams");
    for (std::size_t i = 0; i < ups.size(); ++i) {
        const json::Value& uo = ups.at(i);
        if (!uo.isObject()) continue;
        Upstream u = upstreamFromJson(uo);
        if (u.id.empty()) u.id = makeId("u");
        bool dup = false;
        for (std::size_t j = 0; j < cfg_.upstreams.size(); ++j) {
            if (cfg_.upstreams[j].id == u.id) { dup = true; break; }
        }
        if (!dup) cfg_.upstreams.push_back(u);
    }
    const json::Value& groups = root.get("groups");
    cfg_.groups.clear();
    bool migrated = false;
    for (std::size_t i = 0; i < groups.size(); ++i) {
        const json::Value& go = groups.at(i);
        if (!go.isObject()) continue;
        Group g = groupFromJson(go);
        // 旧格式 groups[].apis 自动迁移：每个 api 变成顶层上游，模型与对外名称进分组
        if (!go.get("upstreamIds").isArray() && go.get("apis").isArray()) {
            migrated = true;
            const json::Value& apis = go.get("apis");
            for (std::size_t k = 0; k < apis.size(); ++k) {
                const json::Value& ao = apis.at(k);
                if (!ao.isObject()) continue;
                Upstream u = upstreamFromJson(ao);
                if (u.id.empty()) u.id = makeId("u");
                bool known = false;
                for (std::size_t j = 0; j < cfg_.upstreams.size(); ++j) {
                    if (cfg_.upstreams[j].id == u.id) { known = true; break; }
                }
                const json::Value& ms = ao.get("models");
                if (!known) {
                    for (std::size_t j = 0; j < ms.size(); ++j) {
                        std::string mv = ms.at(j).asString();
                        if (mv.empty()) continue;
                        bool has = false;
                        for (std::size_t x = 0; x < u.available.size(); ++x) {
                            if (u.available[x] == mv) { has = true; break; }
                        }
                        if (!has) u.available.push_back(mv);
                    }
                    cfg_.upstreams.push_back(u);
                }
                bool listed = false;
                for (std::size_t j = 0; j < g.upstreamIds.size(); ++j) {
                    if (g.upstreamIds[j] == u.id) { listed = true; break; }
                }
                if (!listed) g.upstreamIds.push_back(u.id);
                const json::Value& al = ao.get("alias");
                for (std::size_t j = 0; j < ms.size(); ++j) {
                    std::string mv = ms.at(j).asString();
                    if (mv.empty()) continue;
                    bool dupm = false;
                    for (std::size_t x = 0; x < g.models.size(); ++x) {
                        if (g.models[x].upstreamId == u.id && g.models[x].model == mv) { dupm = true; break; }
                    }
                    if (dupm) continue;
                    GroupModel gm;
                    gm.upstreamId = u.id;
                    gm.model = mv;
                    if (al.isObject()) {
                        std::string nv = al.get(mv).asString();
                        if (!nv.empty() && nv != mv) gm.name = nv;
                    }
                    g.models.push_back(gm);
                }
            }
        }
        cfg_.groups.push_back(g);
    }
    if (migrated) bumpLocked();  // 旧格式已迁移，尽快落盘成新格式
    const json::Value& users = root.get("users");
    cfg_.users.clear();
    for (std::size_t i = 0; i < users.size(); ++i) cfg_.users.push_back(userFromJson(users.at(i)));
    cfg_.promptConfigs.clear();
    if (root.get("promptConfigs").isArray()) {
        const json::Value& pcs = root.get("promptConfigs");
        for (std::size_t i = 0; i < pcs.size(); ++i) {
            const json::Value& po = pcs.at(i);
            if (!po.isObject()) continue;
            PromptConfig pc;
            pc.id = util::trim(po.get("id").asString());
            pc.name = util::trim(po.get("name").asString());
            const json::Value& rs = po.get("rules");
            for (std::size_t j = 0; j < rs.size(); ++j) {
                const json::Value& ro = rs.at(j);
                if (!ro.isObject()) continue;
                PromptRule rule;
                rule.find = ro.get("find").asString();
                rule.replace = ro.get("replace").asString();
                if (rule.find.empty() && rule.replace.empty()) continue;
                pc.rules.push_back(rule);
            }
            if (pc.name.empty()) pc.name = "提示词配置";
            bool dup = false;
            for (std::size_t j = 0; j < cfg_.promptConfigs.size(); ++j) {
                if (!pc.id.empty() && cfg_.promptConfigs[j].id == pc.id) { dup = true; break; }
            }
            if (pc.id.empty() || dup) {
                for (;;) {
                    std::string nid = makeId("p");
                    bool used = false;
                    for (std::size_t j = 0; j < cfg_.promptConfigs.size(); ++j) {
                        if (cfg_.promptConfigs[j].id == nid) { used = true; break; }
                    }
                    if (!used) { pc.id = nid; break; }
                }
            }
            cfg_.promptConfigs.push_back(pc);
        }
    } else if (root.get("promptRules").isArray()) {
        // 旧版（0.1.0）按模型名匹配的 promptRules 自动迁移成提示词配置：
        // 每个模型名一份配置（合并该模型的规则和 "*" 规则），绑定到对外模型名匹配的模型，
        // 剩下的模型归到一份 "*" 配置。
        const json::Value& pr = root.get("promptRules");
        struct LegacyRule { std::string model, find, replace; };
        std::vector<LegacyRule> legacy;
        for (std::size_t i = 0; i < pr.size(); ++i) {
            const json::Value& r = pr.at(i);
            if (!r.isObject()) continue;
            LegacyRule lr;
            lr.model = util::trim(r.get("model").asString());
            lr.find = r.get("find").asString();
            lr.replace = r.get("replace").asString();
            if (lr.model.empty()) continue;
            if (lr.find.empty() && lr.replace.empty()) continue;
            legacy.push_back(lr);
        }
        if (!legacy.empty()) {
            migrated = true;
            std::vector<std::string> keys;  // 除 "*" 外的模型名
            for (std::size_t i = 0; i < legacy.size(); ++i) {
                if (legacy[i].model == "*") continue;
                bool has = false;
                for (std::size_t j = 0; j < keys.size(); ++j) {
                    if (keys[j] == legacy[i].model) { has = true; break; }
                }
                if (!has) keys.push_back(legacy[i].model);
            }
            std::string wildcardId;
            std::vector<std::pair<std::string, std::string> > keyIds;  // 模型名 -> 配置 id
            for (std::size_t k = 0; k < keys.size(); ++k) {
                PromptConfig pc;
                pc.name = keys[k];
                for (;;) {
                    pc.id = makeId("p");
                    bool used = false;
                    for (std::size_t j = 0; j < cfg_.promptConfigs.size(); ++j) {
                        if (cfg_.promptConfigs[j].id == pc.id) { used = true; break; }
                    }
                    if (!used) break;
                }
                for (std::size_t i = 0; i < legacy.size(); ++i) {
                    if (legacy[i].model != keys[k] && legacy[i].model != "*") continue;
                    PromptRule rule;
                    rule.find = legacy[i].find;
                    rule.replace = legacy[i].replace;
                    pc.rules.push_back(rule);
                }
                cfg_.promptConfigs.push_back(pc);
                keyIds.push_back(std::make_pair(keys[k], pc.id));
            }
            bool hasStar = false;
            for (std::size_t i = 0; i < legacy.size(); ++i) {
                if (legacy[i].model == "*") { hasStar = true; break; }
            }
            if (hasStar) {
                PromptConfig pc;
                pc.name = "全部模型";
                for (;;) {
                    pc.id = makeId("p");
                    bool used = false;
                    for (std::size_t j = 0; j < cfg_.promptConfigs.size(); ++j) {
                        if (cfg_.promptConfigs[j].id == pc.id) { used = true; break; }
                    }
                    if (!used) break;
                }
                for (std::size_t i = 0; i < legacy.size(); ++i) {
                    if (legacy[i].model != "*") continue;
                    PromptRule rule;
                    rule.find = legacy[i].find;
                    rule.replace = legacy[i].replace;
                    pc.rules.push_back(rule);
                }
                wildcardId = pc.id;
                cfg_.promptConfigs.push_back(pc);
            }
            for (std::size_t gi = 0; gi < cfg_.groups.size(); ++gi) {
                Group& g = cfg_.groups[gi];
                for (std::size_t j = 0; j < g.models.size(); ++j) {
                    std::string exposed = g.prefix + (g.models[j].name.empty() ? g.models[j].model : g.models[j].name);
                    std::string pid;
                    for (std::size_t c = 0; c < keyIds.size(); ++c) {
                        if (keyIds[c].first == exposed) { pid = keyIds[c].second; break; }
                    }
                    if (pid.empty() && !wildcardId.empty()) pid = wildcardId;
                    g.models[j].promptId = pid;
                }
            }
        }
    }
    for (std::size_t gi = 0; gi < cfg_.groups.size(); ++gi) {
        Group& g = cfg_.groups[gi];
        for (std::size_t j = 0; j < g.models.size(); ++j) {
            if (g.models[j].promptId.empty()) continue;
            bool found = false;
            for (std::size_t c = 0; c < cfg_.promptConfigs.size(); ++c) {
                if (cfg_.promptConfigs[c].id == g.models[j].promptId) { found = true; break; }
            }
            if (!found) g.models[j].promptId.clear();
        }
    }
    const json::Value& usage = root.get("usage");
    usage_.clear();
    for (std::size_t i = 0; i < usage.size(); ++i) {
        const json::Value& b = usage.at(i);
        UsageBucket ub;
        ub.userId = b.get("userId").asString();
        ub.day = b.get("day").asString();
        ub.model = b.get("model").asString();
        ub.prompt = b.get("prompt").asInt(0);
        ub.completion = b.get("completion").asInt(0);
        ub.requests = b.get("requests").asInt(0);
        if (!ub.userId.empty()) {
            usage_[ub.userId + "|" + ub.day + "|" + ub.model] = ub;
        }
    }
    const json::Value& apiUsage = root.get("apiUsage");
    apiUsage_.clear();
    for (std::size_t i = 0; i < apiUsage.size(); ++i) {
        const json::Value& b = apiUsage.at(i);
        std::string apiId = b.get("apiId").asString();
        std::string day = b.get("day").asString();
        long long tokens = b.get("tokens").asInt(0);
        if (!apiId.empty() && !day.empty()) apiUsage_[apiId + "|" + day] = tokens;
    }
    apiFails_.clear();
    apiFailDay_ = util::trim(root.get("apiFailDay").asString());
    const json::Value& apiFails = root.get("apiFails");
    for (std::size_t i = 0; i < apiFails.size(); ++i) {
        const json::Value& b = apiFails.at(i);
        std::string apiId = b.get("apiId").asString();
        long long n = b.get("n").asInt(0);
        if (!apiId.empty() && n > 0) apiFails_[apiId] = (int)n;
    }
    std::string today = dayKeyLocked();
    if (!apiFailDay_.empty() && apiFailDay_ != today) {
        apiFailDay_ = today;
        if (!apiFails_.empty()) apiFails_.clear();
        bumpLocked();
    }
    failStats_.clear();
    const json::Value& failStats = root.get("failStats");
    for (std::size_t i = 0; i < failStats.size(); ++i) {
        const json::Value& b = failStats.at(i);
        std::string day = b.get("day").asString();
        std::string apiId = b.get("apiId").asString();
        std::string model = b.get("model").asString();
        long long n = b.get("count").asInt(0);
        if (!day.empty() && !apiId.empty() && n > 0) failStats_[day + "|" + apiId + "|" + model] = n;
    }
    return true;
}

// 把损坏的文件改名保留（绝不删除、也不覆盖），返回新路径；失败返回空串
std::string Store::preserveBrokenLocked(const std::string& from, const std::string& tag) {
    if (!util::fileExists(from)) return std::string();
    std::string ts = util::timeString(util::nowSeconds());
    std::string digits;
    for (std::size_t i = 0; i < ts.size(); ++i) {
        char c = ts[i];
        if (c >= '0' && c <= '9') digits.push_back(c);
    }
    std::string to = path_ + ".broken-" + digits + (tag.empty() ? std::string() : "-" + tag) + ".json";
    for (int n = 2; n < 100 && util::fileExists(to); ++n) {
        to = path_ + ".broken-" + digits + "-" + std::to_string(n) +
             (tag.empty() ? std::string() : "-" + tag) + ".json";
    }
    if (!util::moveFile(from, to)) return std::string();
    return to;
}

LoadResult Store::load(const std::string& path) {
    std::lock_guard<std::mutex> lock(mu_);
    path_ = path;
    const std::string bakPath = path + ".bak";
    const std::string tmpPath = path + ".tmp";

    bool mainExists = util::fileExists(path);
    bool mainRead = false;
    std::string mainText = util::readFile(path, &mainRead);

    // 存在但读不出来：可能被别的进程独占，这时绝不能写盘覆盖
    if (mainExists && !mainRead) {
        writeAllowed_ = false;
        seedDefaultsLocked();
        loadNote_ = "配置文件无法读取（可能被其他程序占用），已停止写盘以免覆盖";
        return LoadResult::Failed;
    }

    if (mainExists && !mainText.empty() && parsesAsConfig(mainText)) {
        unsigned long long before = gen_;
        if (parseLocked(mainText)) {
            savedGen_ = before;      // 读进来的内容不算脏；解析期间的补丁仍算脏
            writeAllowed_ = true;
            loadNote_.clear();
            return LoadResult::Ok;
        }
    }

    // 主文件缺失/为空/解析失败：先看临时文件（上次保存的最新内容），再看备份
    struct Cand {
        std::string path;
        std::string text;
        std::string label;
    };
    std::vector<Cand> cands;
    {
        bool ok = false;
        std::string t = util::readFile(tmpPath, &ok);
        if (ok && !t.empty() && parsesAsConfig(t)) {
            Cand c;
            c.path = tmpPath;
            c.text = t;
            c.label = "临时文件";
            cands.push_back(c);
        }
    }
    {
        bool ok = false;
        std::string t = util::readFile(bakPath, &ok);
        if (ok && !t.empty() && parsesAsConfig(t)) {
            Cand c;
            c.path = bakPath;
            c.text = t;
            c.label = "备份";
            cands.push_back(c);
        }
    }
    std::size_t pick = cands.size();
    for (std::size_t i = 0; i < cands.size(); ++i) {
        if (hasAnyData(cands[i].text)) {
            pick = i;
            break;
        }
    }
    if (pick == cands.size() && !cands.empty()) pick = 0;

    if (pick < cands.size()) {
        std::string preserved;
        if (mainExists) {
            preserved = preserveBrokenLocked(path, "broken");
            if (preserved.empty()) {
                writeAllowed_ = false;
                seedDefaultsLocked();
                loadNote_ = "配置文件损坏且无法另存，已停止写盘以免覆盖";
                return LoadResult::Failed;
            }
        }
        if (!parseLocked(cands[pick].text)) {
            writeAllowed_ = false;
            seedDefaultsLocked();
            loadNote_ = "配置文件损坏且无法恢复，已停止写盘以免覆盖";
            return LoadResult::Failed;
        }
        bumpLocked();            // 让主文件按恢复出来的内容重写
        writeAllowed_ = true;
        if (mainExists) {
            loadNote_ = "配置文件" + std::string(mainText.empty() ? "是空的" : "已损坏") +
                        "，已从" + cands[pick].label + "恢复；原文件保留为 " +
                        fileNameOf(preserved);
        } else {
            loadNote_ = "上次的保存没有完成，已从" + cands[pick].label + "恢复";
        }
        return LoadResult::Recovered;
    }

    if (mainExists) {
        // 主文件与备份都不可用：把坏文件全部改名保留，然后以空配置启动
        std::string preserved = preserveBrokenLocked(path, "broken");
        if (preserved.empty()) {
            writeAllowed_ = false;
            seedDefaultsLocked();
            loadNote_ = "配置文件损坏且无法另存，已停止写盘以免覆盖";
            return LoadResult::Failed;
        }
        preserveBrokenLocked(bakPath, "badbak");
        preserveBrokenLocked(tmpPath, "badtmp");
        seedDefaultsLocked();
        loadNote_ = "配置文件无法解析，原文件已保留为 " + fileNameOf(preserved) +
                    "；当前以空配置启动，请从该文件里手工抢救数据";
        return LoadResult::Corrupt;
    }

    // 全新安装（既没有主文件，也没有可用的临时文件/备份）
    seedDefaultsLocked();
    loadNote_.clear();
    writeAllowed_ = true;
    return LoadResult::Created;
}

bool Store::save() {
    static std::mutex saveMu;
    std::lock_guard<std::mutex> saveLock(saveMu);
    Config cfg;
    std::map<std::string, UsageBucket> usage;
    std::map<std::string, long long> apiUsage;
    std::map<std::string, int> apiFails;
    std::map<std::string, long long> failStats;
    std::string apiFailDay;
    std::string path;
    unsigned long long gen = 0;
    bool allowed = true;
    {
        std::lock_guard<std::mutex> lock(mu_);
        rollFailDayLocked();
        cfg = cfg_;
        usage = usage_;
        apiUsage = apiUsage_;
        apiFails = apiFails_;
        failStats = failStats_;
        apiFailDay = apiFailDay_;
        path = path_;
        gen = gen_;
        allowed = writeAllowed_;
    }
    if (!allowed) {
        // 读到的数据没能解析成功时，宁可不写，也不能把原文件覆盖掉
        std::lock_guard<std::mutex> lock(mu_);
        saveError_ = loadNote_.empty() ? std::string("配置文件处于保护状态，已停止写盘")
                                       : loadNote_;
        return false;
    }
    if (path.empty()) return false;

    json::Value root = json::Value::object();
    json::Value st = json::Value::object();
    st.set("port", json::Value::integer(cfg.settings.port));
    st.set("siteName", json::Value::str(cfg.settings.siteName));
    st.set("panelPublic", json::Value::boolean(cfg.settings.panelPublic));
    st.set("adminSalt", json::Value::str(cfg.settings.adminSalt));
    st.set("adminHash", json::Value::str(cfg.settings.adminHash));
    json::Value wl = json::Value::array();
    for (std::size_t i = 0; i < cfg.settings.ipWhitelist.size(); ++i) {
        wl.push(json::Value::str(cfg.settings.ipWhitelist[i]));
    }
    st.set("ipWhitelist", wl);
    json::Value bl = json::Value::array();
    for (std::size_t i = 0; i < cfg.settings.ipBlacklist.size(); ++i) {
        bl.push(json::Value::str(cfg.settings.ipBlacklist[i]));
    }
    st.set("ipBlacklist", bl);
    st.set("failLimit", json::Value::integer(cfg.settings.failLimit));
    st.set("resetOffsetMinutes", json::Value::integer(cfg.settings.resetOffsetMinutes));
    root.set("settings", st);
    json::Value ups = json::Value::array();
    for (std::size_t i = 0; i < cfg.upstreams.size(); ++i) ups.push(toJson(cfg.upstreams[i]));
    root.set("upstreams", ups);
    json::Value groups = json::Value::array();
    for (std::size_t i = 0; i < cfg.groups.size(); ++i) groups.push(toJson(cfg.groups[i]));
    root.set("groups", groups);
    json::Value users = json::Value::array();
    for (std::size_t i = 0; i < cfg.users.size(); ++i) users.push(toJson(cfg.users[i]));
    root.set("users", users);
    json::Value pcs = json::Value::array();
    for (std::size_t i = 0; i < cfg.promptConfigs.size(); ++i) {
        const PromptConfig& pc = cfg.promptConfigs[i];
        json::Value po = json::Value::object();
        po.set("id", json::Value::str(pc.id));
        po.set("name", json::Value::str(pc.name));
        json::Value rs = json::Value::array();
        for (std::size_t j = 0; j < pc.rules.size(); ++j) {
            json::Value r = json::Value::object();
            r.set("find", json::Value::str(pc.rules[j].find));
            r.set("replace", json::Value::str(pc.rules[j].replace));
            rs.push(r);
        }
        po.set("rules", rs);
        pcs.push(po);
    }
    root.set("promptConfigs", pcs);
    json::Value ua = json::Value::array();
    for (std::map<std::string, UsageBucket>::const_iterator it = usage.begin(); it != usage.end(); ++it) {
        json::Value b = json::Value::object();
        b.set("userId", json::Value::str(it->second.userId));
        b.set("day", json::Value::str(it->second.day));
        b.set("model", json::Value::str(it->second.model));
        b.set("prompt", json::Value::integer(it->second.prompt));
        b.set("completion", json::Value::integer(it->second.completion));
        b.set("requests", json::Value::integer(it->second.requests));
        ua.push(b);
    }
    root.set("usage", ua);
    json::Value aa = json::Value::array();
    for (std::map<std::string, long long>::const_iterator it = apiUsage.begin(); it != apiUsage.end(); ++it) {
        std::size_t bar = it->first.find('|');
        if (bar == std::string::npos) continue;
        json::Value b = json::Value::object();
        b.set("apiId", json::Value::str(it->first.substr(0, bar)));
        b.set("day", json::Value::str(it->first.substr(bar + 1)));
        b.set("tokens", json::Value::integer(it->second));
        aa.push(b);
    }
    root.set("apiUsage", aa);
    root.set("apiFailDay", json::Value::str(apiFailDay));
    json::Value af = json::Value::array();
    for (std::map<std::string, int>::const_iterator it = apiFails.begin(); it != apiFails.end(); ++it) {
        if (it->second <= 0) continue;
        json::Value b = json::Value::object();
        b.set("apiId", json::Value::str(it->first));
        b.set("n", json::Value::integer(it->second));
        af.push(b);
    }
    root.set("apiFails", af);
    json::Value fst = json::Value::array();
    for (std::map<std::string, long long>::const_iterator it = failStats.begin(); it != failStats.end(); ++it) {
        if (it->second <= 0) continue;
        std::size_t p1 = it->first.find('|');
        if (p1 == std::string::npos) continue;
        std::size_t p2 = it->first.find('|', p1 + 1);
        if (p2 == std::string::npos) continue;
        json::Value b = json::Value::object();
        b.set("day", json::Value::str(it->first.substr(0, p1)));
        b.set("apiId", json::Value::str(it->first.substr(p1 + 1, p2 - p1 - 1)));
        b.set("model", json::Value::str(it->first.substr(p2 + 1)));
        b.set("count", json::Value::integer(it->second));
        fst.push(b);
    }
    root.set("failStats", fst);
    std::string text = root.dump(2);
    std::string err;
    bool ok = util::writeFileDurable(path, text, &err);
    {
        std::lock_guard<std::mutex> lock(mu_);
        if (ok) {
            savedGen_ = gen;             // 只清掉这份快照里的修改，期间新增的修改仍然算脏
            saveError_.clear();
        } else {
            saveError_ = err.empty() ? std::string("写入失败") : err;
        }
    }
    if (!ok) {
        logLine("数据保存失败：" + saveError_ + "（下次自动重试）");
    }
    return ok;
}

void Store::flush() { save(); }

std::string Store::loadNote() const {
    std::lock_guard<std::mutex> lock(mu_);
    return loadNote_;
}

std::string Store::lastSaveError() const {
    std::lock_guard<std::mutex> lock(mu_);
    return saveError_;
}

Config Store::snapshot() const {
    std::lock_guard<std::mutex> lock(mu_);
    return cfg_;
}

int Store::port() const {
    std::lock_guard<std::mutex> lock(mu_);
    return cfg_.settings.port;
}

bool Store::isDirty() const {
    std::lock_guard<std::mutex> lock(mu_);
    return gen_ != savedGen_;
}

bool Store::writable() const {
    std::lock_guard<std::mutex> lock(mu_);
    return writeAllowed_;
}

bool Store::isBlacklisted(const std::string& ip) const {
    if (ip.empty()) return false;
    std::lock_guard<std::mutex> lock(mu_);
    for (std::size_t i = 0; i < cfg_.settings.ipBlacklist.size(); ++i) {
        if (util::ipMatches(cfg_.settings.ipBlacklist[i], ip)) return true;
    }
    return false;
}

void Store::setIpLists(const std::vector<std::string>& whitelist,
                       const std::vector<std::string>& blacklist) {
    std::lock_guard<std::mutex> lock(mu_);
    cfg_.settings.ipWhitelist = whitelist;
    cfg_.settings.ipBlacklist = blacklist;
    bumpLocked();
}

bool Store::findUserByKey(const std::string& key, User& out) const {
    if (key.empty()) return false;
    std::lock_guard<std::mutex> lock(mu_);
    for (std::size_t i = 0; i < cfg_.users.size(); ++i) {
        if (cfg_.users[i].apiKey == key) {
            out = cfg_.users[i];
            return true;
        }
    }
    return false;
}

long long Store::usedTokens(const std::string& userId) const {
    std::lock_guard<std::mutex> lock(mu_);
    long long total = 0;
    for (std::map<std::string, UsageBucket>::const_iterator it = usage_.begin(); it != usage_.end(); ++it) {
        if (it->second.userId == userId) total += it->second.prompt + it->second.completion;
    }
    return total;
}

void Store::recordUsage(const std::string& userId, const std::string& model,
                        long long prompt, long long completion) {
    if (userId.empty()) return;
    std::string m = model.empty() ? "unknown" : model;
    std::lock_guard<std::mutex> lock(mu_);
    std::string day = dayKeyLocked();
    UsageBucket& b = usage_[userId + "|" + day + "|" + m];
    b.userId = userId;
    b.day = day;
    b.model = m;
    b.prompt += prompt;
    b.completion += completion;
    b.requests += 1;
    bumpLocked();
}

void Store::recordApiUsage(const std::string& apiId, long long tokens) {
    if (apiId.empty() || tokens <= 0) return;
    std::lock_guard<std::mutex> lock(mu_);
    apiUsage_[apiId + "|" + dayKeyLocked()] += tokens;
    bumpLocked();
}

long long Store::apiUsedToday(const std::string& apiId) const {
    std::lock_guard<std::mutex> lock(mu_);
    std::map<std::string, long long>::const_iterator it = apiUsage_.find(apiId + "|" + dayKeyLocked());
    return it == apiUsage_.end() ? 0 : it->second;
}

std::string Store::dayKeyLocked() const {
    return util::shiftedDayKey(util::nowSeconds(), cfg_.settings.resetOffsetMinutes);
}

std::string Store::dayKeyNow() const {
    std::lock_guard<std::mutex> lock(mu_);
    return dayKeyLocked();
}

long long Store::userUsedToday(const std::string& userId) const {
    if (userId.empty()) return 0;
    std::lock_guard<std::mutex> lock(mu_);
    std::string day = dayKeyLocked();
    long long total = 0;
    for (std::map<std::string, UsageBucket>::const_iterator it = usage_.begin(); it != usage_.end(); ++it) {
        if (it->second.userId == userId && it->second.day == day) {
            total += it->second.prompt + it->second.completion;
        }
    }
    return total;
}

void Store::rollFailDayLocked() {
    std::string today = dayKeyLocked();
    if (apiFailDay_.empty()) {
        apiFailDay_ = today;
        return;
    }
    if (apiFailDay_ == today) return;
    apiFailDay_ = today;
    if (!apiFails_.empty()) {
        apiFails_.clear();
        bumpLocked();
    }
}

std::map<std::string, int> Store::apiFailMap() {
    std::lock_guard<std::mutex> lock(mu_);
    rollFailDayLocked();
    return apiFails_;
}

int Store::apiFailCount(const std::string& apiId) {
    if (apiId.empty()) return 0;
    std::lock_guard<std::mutex> lock(mu_);
    rollFailDayLocked();
    std::map<std::string, int>::const_iterator it = apiFails_.find(apiId);
    return it == apiFails_.end() ? 0 : it->second;
}

int Store::recordApiFailure(const std::string& apiId, const std::string& model) {
    if (apiId.empty()) return 0;
    std::lock_guard<std::mutex> lock(mu_);
    rollFailDayLocked();
    int& n = apiFails_[apiId];
    if (n < 999) n++;
    if (!model.empty()) failStats_[dayKeyLocked() + "|" + apiId + "|" + model] += 1;
    bumpLocked();
    return n;
}

void Store::recordApiSuccess(const std::string& apiId) {
    if (apiId.empty()) return;
    std::lock_guard<std::mutex> lock(mu_);
    rollFailDayLocked();
    std::map<std::string, int>::iterator it = apiFails_.find(apiId);
    if (it == apiFails_.end()) return;
    apiFails_.erase(it);
    bumpLocked();
}

void Store::resetApiFails(const std::string& apiId) {
    std::lock_guard<std::mutex> lock(mu_);
    rollFailDayLocked();
    if (apiId.empty()) {
        if (apiFails_.empty()) return;
        apiFails_.clear();
    } else {
        std::map<std::string, int>::iterator it = apiFails_.find(apiId);
        if (it == apiFails_.end()) return;
        apiFails_.erase(it);
    }
    bumpLocked();
}

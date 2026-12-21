#include "JaguarHackDB.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

#include <cstdio>
#include <cstring>
#include <string>
#include <fstream>
#include <sstream>
#include <filesystem>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

// ── Action string <-> enum mapping ────────────────────────────────────────
static const struct { const char* name; JagPatchAction action; } kActionNames[] = {
    { "Doom_MenuStall",        JagPatchAction::Doom_MenuStall        },
    { "Doom_PatchGPUThrottle", JagPatchAction::Doom_PatchGPUThrottle },
    { "CF_UploadDrawCode",     JagPatchAction::CF_UploadDrawCode     },
    { "CF_DrawSky",            JagPatchAction::CF_DrawSky            },
    { "CF_BufferFlip",         JagPatchAction::CF_BufferFlip         },
    { "CF_GameBegin",          JagPatchAction::CF_GameBegin          },
    { "CF_GameEnd",            JagPatchAction::CF_GameEnd            },
    { "AvP_SetVidParams",      JagPatchAction::AvP_SetVidParams      },
    { "CM_UploadGPU",          JagPatchAction::CM_UploadGPU          },
    { "CM_UploadGPUFinish",    JagPatchAction::CM_UploadGPUFinish    },
    { "CM_BgBlit",             JagPatchAction::CM_BgBlit             },
    { "CM_EndFrame",           JagPatchAction::CM_EndFrame           },
};
static constexpr int kActionCount = sizeof(kActionNames) / sizeof(kActionNames[0]);

static void toUpperInPlace(std::string& s)
{
    for (auto& c : s) c = (char)::toupper((unsigned char)c);
}

static std::string toUpperCopy(const std::string& s)
{
    std::string r = s;
    for (auto& c : r) c = (char)::toupper((unsigned char)c);
    return r;
}

static bool iequals(const std::string& a, const std::string& b)
{
    return toUpperCopy(a) == toUpperCopy(b);
}

static bool containsIgnoreCase(const std::string& haystack, const std::string& needle)
{
    std::string h = toUpperCopy(haystack);
    std::string n = toUpperCopy(needle);
    return h.find(n) != std::string::npos;
}

static JagPatchAction parseAction(const std::string& name)
{
    for (int i = 0; i < kActionCount; ++i)
        if (iequals(name, kActionNames[i].name))
            return kActionNames[i].action;
    printf("JaguarHackDB: unknown action %s\n", name.c_str());
    return static_cast<JagPatchAction>(0xFF);
}

static bool parseHex32(const std::string& s, uint32_t& out)
{
    std::string t = s;
    // trim
    size_t start = t.find_first_not_of(" \t\r\n");
    size_t end = t.find_last_not_of(" \t\r\n");
    if (start == std::string::npos) return false;
    t = t.substr(start, end - start + 1);

    if (t.size() >= 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X'))
        t = t.substr(2);

    char* endp = nullptr;
    unsigned long val = strtoul(t.c_str(), &endp, 16);
    if (endp == t.c_str()) return false;
    out = (uint32_t)val;
    return true;
}

static JaguarGameHack parseGame(const QJsonObject& obj)
{
    JaguarGameHack game;

    QString crcStr = obj.value("crc32").toString();
    if (!crcStr.isEmpty())
        parseHex32(crcStr.toStdString(), game.crc32);

    game.warning = obj.value("warning").toString().toStdString();
    game.name = obj.value("name").toString().toStdString();

    QJsonArray aliasArr = obj.value("aliases").toArray();
    for (const auto& v : aliasArr)
        game.aliases.push_back(v.toString().toStdString());

    QJsonArray patchArr = obj.value("patches").toArray();
    for (const auto& v : patchArr) {
        QJsonObject pObj = v.toObject();
        uint32_t addr = 0;
        std::string addrStr = pObj.value("addr").toString().toStdString();
        if (!parseHex32(addrStr, addr)) {
            printf("JaguarHackDB: invalid addr %s for game %s\n", addrStr.c_str(), game.name.c_str());
            continue;
        }
        JagPatchAction action = parseAction(pObj.value("action").toString().toStdString());
        if (static_cast<uint8_t>(action) == 0xFF)
            continue;
        game.patches.push_back({ addr, action });
    }

    QJsonObject compatObj = obj.value("compat").toObject();
    if (!compatObj.isEmpty()) {
        game.compat.op_stop_on_gpu_object = compatObj.value("op_stop_on_gpu_object").toBool(false);
        game.compat.dsp_cycle_mult        = compatObj.value("dsp_cycle_mult").toInt(1);
        game.compat.mirror_2mb = compatObj.value("mirror_2mb").toBool(false);
        const auto wait = compatObj.value("gpu_wait_pc").toString();
        if (!wait.isEmpty()) parseHex32(wait.toStdString(), game.compat.gpu_wait_pc);
        game.compat.timed_blits = compatObj.value("timed_blits").toBool(false);
        game.compat.use_original_blitter  = compatObj.value("use_original_blitter").toBool(false);
        game.compat.gpu_cycle_mult        = compatObj.value("gpu_cycle_mult").toInt(2);
        game.compat.ignore_halted_dsp_irq = compatObj.value("ignore_halted_dsp_irq").toBool(false);
        const auto load = compatObj.value("raw_load_address").toString();
        if (!load.isEmpty()) parseHex32(load.toStdString(), game.compat.raw_load_address);
        game.compat.force_ntsc            = compatObj.value("force_ntsc").toBool(false);
    }

    return game;
}

static std::vector<JaguarGameHack> s_database;
static bool s_loaded = false;

static std::string getExeDir()
{
#ifdef _WIN32
    char path[MAX_PATH];
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string p(path);
    size_t sep = p.find_last_of("\\/");
    if (sep != std::string::npos)
        return p.substr(0, sep);
#endif
    return ".";
}

static std::string loadFileContents(const std::string& path)
{
    std::ifstream ifs(path, std::ios::binary | std::ios::ate);
    if (!ifs) return {};
    std::streamsize size = ifs.tellg();
    ifs.seekg(0, std::ios::beg);
    std::string contents((size_t)size, '\0');
    ifs.read(&contents[0], size);
    return contents;
}

const std::vector<JaguarGameHack>& JaguarHackDB::load(const std::string& jsonPath)
{
    if (s_loaded)
        return s_database;

    std::string resolvedPath;
    if (!jsonPath.empty() && std::filesystem::exists(jsonPath)) {
        resolvedPath = jsonPath;
    } else {
        std::string exeDir = getExeDir();
        const char* candidates[] = {
            "src/jaguar/hacks/hacks.json",
            "data/jaguar_hacks.json",
        };
        for (const char* cand : candidates) {
            std::string full = exeDir + "/" + cand;
            if (std::filesystem::exists(full)) {
                resolvedPath = full;
                break;
            }
        }
        if (resolvedPath.empty()) {
            // try relative to CWD
            for (const char* cand : candidates) {
                if (std::filesystem::exists(cand)) {
                    resolvedPath = cand;
                    break;
                }
            }
        }
    }

    if (resolvedPath.empty()) {
        printf("JaguarHackDB: could not find jaguar_hacks.json\n");
        s_loaded = true;
        return s_database;
    }

    std::string jsonData = loadFileContents(resolvedPath);
    if (jsonData.empty()) {
        printf("JaguarHackDB: failed to open %s\n", resolvedPath.c_str());
        s_loaded = true;
        return s_database;
    }

    QByteArray ba(jsonData.data(), (int)jsonData.size());
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(ba, &err);
    if (err.error != QJsonParseError::NoError) {
        printf("JaguarHackDB: JSON parse error in %s: %s\n", resolvedPath.c_str(), err.errorString().toStdString().c_str());
        s_loaded = true;
        return s_database;
    }

    QJsonObject root = doc.object();
    QJsonArray games = root.value("games").toArray();
    s_database.reserve((size_t)games.size());
    for (const auto& v : games)
        s_database.push_back(parseGame(v.toObject()));

    printf("JaguarHackDB: loaded %zu game entries from %s\n", s_database.size(), resolvedPath.c_str());
    s_loaded = true;
    return s_database;
}

void JaguarHackDB::reload()
{
    s_database.clear();
    s_loaded = false;
}

const JaguarGameHack* JaguarHackDB::find(uint32_t crc32, const std::string& filename)
{
    const auto& db = load();
    if (db.empty())
        return nullptr;

    for (const auto& g : db)
        if (g.crc32 != 0 && g.crc32 == crc32)
            return &g;

    std::string upper = toUpperCopy(filename);
    for (const auto& g : db) {
        if (containsIgnoreCase(upper, g.name))
            return &g;
        for (const std::string& alias : g.aliases)
            if (containsIgnoreCase(upper, alias))
                return &g;
    }

    return nullptr;
}

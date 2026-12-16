#include "JaguarHackDB.h"
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

// ── Action string <-> enum mapping ────────────────────────────────────────
// Keep this in sync with the JagPatchAction enum.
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

static JagPatchAction parseAction(const QString& name)
{
    for (int i = 0; i < kActionCount; ++i)
        if (name == QLatin1String(kActionNames[i].name))
            return kActionNames[i].action;
    qWarning() << "JaguarHackDB: unknown action" << name;
    return static_cast<JagPatchAction>(0xFF); // invalid, will be ignored
}

// ── Parse a hex string like "0x9CAA" or "9CAA" ───────────────────────────
static bool parseHex32(const QString& s, uint32_t& out)
{
    bool ok = false;
    QString t = s.trimmed();
    if (t.startsWith("0x", Qt::CaseInsensitive))
        t = t.mid(2);
    out = t.toUInt(&ok, 16);
    return ok;
}

// ── Parse a single game entry from JSON ───────────────────────────────────
static JaguarGameHack parseGame(const QJsonObject& obj)
{
    JaguarGameHack game;

    // CRC32
    QString crcStr = obj.value("crc32").toString();
    if (!crcStr.isEmpty())
        parseHex32(crcStr, game.crc32);

    // Name
    game.name = obj.value("name").toString();

    // Aliases
    QJsonArray aliasArr = obj.value("aliases").toArray();
    for (const auto& v : aliasArr)
        game.aliases.append(v.toString());

    // Patches
    QJsonArray patchArr = obj.value("patches").toArray();
    for (const auto& v : patchArr) {
        QJsonObject pObj = v.toObject();
        uint32_t addr = 0;
        QString addrStr = pObj.value("addr").toString();
        if (!parseHex32(addrStr, addr)) {
            qWarning() << "JaguarHackDB: invalid addr" << addrStr << "for game" << game.name;
            continue;
        }
        JagPatchAction action = parseAction(pObj.value("action").toString());
        if (static_cast<uint8_t>(action) == 0xFF)
            continue;
        game.patches.append({ addr, action });
    }

    // Compatibility profile
    QJsonObject compatObj = obj.value("compat").toObject();
    if (!compatObj.isEmpty()) {
        game.compat.op_stop_on_gpu_object = compatObj.value("op_stop_on_gpu_object").toBool(false);
        game.compat.dsp_cycle_mult        = compatObj.value("dsp_cycle_mult").toInt(1);
        game.compat.use_original_blitter  = compatObj.value("use_original_blitter").toBool(false);
        game.compat.gpu_cycle_mult        = compatObj.value("gpu_cycle_mult").toInt(2);
        game.compat.force_ntsc            = compatObj.value("force_ntsc").toBool(false);
    }

    return game;
}

// ── Cached database ───────────────────────────────────────────────────────
static QVector<JaguarGameHack> s_database;
static bool s_loaded = false;

const QVector<JaguarGameHack>& JaguarHackDB::load(const QString& jsonPath)
{
    if (s_loaded)
        return s_database;

    // Search paths:
    //   - src/jaguar/hacks/hacks.json  (source of truth, dev tree)
    //   - data/jaguar_hacks.json        (legacy runtime location)
    QStringList searchPaths;
    if (!jsonPath.isEmpty())
        searchPaths << jsonPath;
    searchPaths << QCoreApplication::applicationDirPath() + "/src/jaguar/hacks/hacks.json"
                << QCoreApplication::applicationDirPath() + "/../src/jaguar/hacks/hacks.json"
                << QCoreApplication::applicationDirPath() + "/../../src/jaguar/hacks/hacks.json"
                << QCoreApplication::applicationDirPath() + "/data/jaguar_hacks.json"
                << QCoreApplication::applicationDirPath() + "/../data/jaguar_hacks.json"
                << QCoreApplication::applicationDirPath() + "/../../data/jaguar_hacks.json"
                << "src/jaguar/hacks/hacks.json"
                << "data/jaguar_hacks.json";

    QString resolvedPath;
    for (const QString& p : searchPaths) {
        QFileInfo fi(p);
        if (fi.exists()) {
            resolvedPath = fi.absoluteFilePath();
            break;
        }
    }

    if (resolvedPath.isEmpty()) {
        qWarning() << "JaguarHackDB: could not find jaguar_hacks.json";
        s_loaded = true; // don't retry forever
        return s_database;
    }

    QFile f(resolvedPath);
    if (!f.open(QIODevice::ReadOnly)) {
        qWarning() << "JaguarHackDB: failed to open" << resolvedPath;
        s_loaded = true;
        return s_database;
    }

    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (err.error != QJsonParseError::NoError) {
        qWarning() << "JaguarHackDB: JSON parse error in" << resolvedPath << ":" << err.errorString();
        s_loaded = true;
        return s_database;
    }

    QJsonObject root = doc.object();
    QJsonArray games = root.value("games").toArray();
    s_database.reserve(games.size());
    for (const auto& v : games)
        s_database.append(parseGame(v.toObject()));

    qDebug() << "JaguarHackDB: loaded" << s_database.size() << "game entries from" << resolvedPath;
    s_loaded = true;
    return s_database;
}

void JaguarHackDB::reload()
{
    s_database.clear();
    s_loaded = false;
}

const JaguarGameHack* JaguarHackDB::find(uint32_t crc32, const QString& filename)
{
    const auto& db = load();
    if (db.isEmpty())
        return nullptr;

    // 1. Exact CRC32 match
    for (const auto& g : db)
        if (g.crc32 != 0 && g.crc32 == crc32)
            return &g;

    // 2. CRC32 was 0 (not yet confirmed) — match by name/alias in filename
    QString upper = filename.toUpper();
    for (const auto& g : db) {
        if (upper.contains(g.name.toUpper()))
            return &g;
        for (const QString& alias : g.aliases)
            if (upper.contains(alias.toUpper()))
                return &g;
    }

    return nullptr;
}

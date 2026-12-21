#pragma once
#include <cstdint>
#include <string>
#include <vector>

// ── Patch action enum ─────────────────────────────────────────────────────
// Each value corresponds to a C++ handler function in JaguarSystem.
// To add a new hack type: add an enum value here, a handler in JaguarSystem,
// and a case in applyPatches().
enum class JagPatchAction : uint8_t
{
    // DOOM
    Doom_MenuStall,         // 0x9CAA  — manual CPU stall when blitter hogs bus
    Doom_PatchGPUThrottle,  // patch GPU op throttle count each stall

    // Checkered Flag
    CF_UploadDrawCode,      // 0x802852 — inject GPU draw poly breakpoint
    CF_DrawSky,             // 0xD77B8  — sky draw, stall until scanout start
    CF_BufferFlip,          // 0xD675E  — clear native poly list
    CF_GameBegin,           // 0xD615C  — mark in-game
    CF_GameEnd,             // 0xD64E0  — mark out-of-game

    // AvP
    AvP_SetVidParams,       // 0x9022   — overwrite vbcount for better framerate

    // Cybermorph
    CM_UploadGPU,           // 0x8095E2 — track which GPU program is uploading
    CM_UploadGPUFinish,     // 0x80961A — inject GPU draw poly breakpoint
    CM_BgBlit,              // 0x809118 — clear poly list, set up native render
    CM_EndFrame,            // 0x80274A — clear current buffer
};

// ── Single patch entry (address + action) ─────────────────────────────────
struct JagPatchEntry
{
    uint32_t       m68kPC;
    JagPatchAction action;
};

// ── Compatibility profile ─────────────────────────────────────────────────
// Controls VJ core tuning flags for each game.
struct JagCompatProfile
{
    bool op_stop_on_gpu_object = false;
    int  dsp_cycle_mult  = 1;
    bool use_original_blitter = false;
    bool timed_blits = false;
    bool mirror_2mb = false;
    uint32_t gpu_wait_pc = 0;
    int  gpu_cycle_mult  = 2;
    bool force_ntsc      = false;
    bool ignore_halted_dsp_irq = false;
    uint32_t raw_load_address = 0;
};

// ── Per-game hack entry ───────────────────────────────────────────────────
// Loaded from data/jaguar_hacks.json at runtime.
struct JaguarGameHack
{
    uint32_t                       crc32 = 0;
    std::string                    name;
    std::string                    warning;
    std::vector<std::string>       aliases;
    std::vector<JagPatchEntry>     patches;
    JagCompatProfile               compat;
};

// ── Hack database loader / lookup ─────────────────────────────────────────
// Usage in JaguarSystem::loadROM():
//   const JaguarGameHack* hack = JaguarHackDB::find(crc32, filename);
//   if (hack) { m_activePatch = hack; /* apply compat settings */ }
namespace JaguarHackDB {

/// Load all game entries from the JSON file (cached after first call).
const std::vector<JaguarGameHack>& load(const std::string& jsonPath = std::string());

/// Look up a game by CRC32 (preferred) or by filename substring match.
/// Returns nullptr if no match is found.
const JaguarGameHack* find(uint32_t crc32, const std::string& filename);

/// Reset the cached database (e.g. if the JSON file changed at runtime).
void reload();

} // namespace JaguarHackDB

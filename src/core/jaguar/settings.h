#pragma once
#include <cstdint>
#include <cstdlib>

#define MAX_PATH 260
#define MaxMemory1BrowserWindow 4
// Jaguar model types
#define JAG_M_SERIES 0
#define BT_M_SERIES 0

enum {
    SETTINGS_NONE = 0,
    SETTINGS_ALL,
    SETTINGS_UI,
    SETTINGS_ALPINE,
    SETTINGS_DEBUGGER,
    SETTINGS_END
};

struct KBSettings {
    char KBSettingValue[100];
};

extern bool EraseSettings(char* Setting);

struct VJSettings {
    bool useJoystick;
    int32_t joyport;
    bool hardwareTypeNTSC;
    bool useJaguarBIOS;
    bool useRetailBIOS;
    bool useDevBIOS;
    bool GPUEnabled;
    bool DSPEnabled;
    bool usePipelinedDSP;
    bool fullscreen;
    bool useOpenGL;
    uint32_t glFilter;
    bool hardwareTypeAlpine;
    bool softTypeDebugger;
    bool audioEnabled;
    uint32_t frameSkip;
    uint32_t renderType;
    uint32_t DRAM_size;
    int jaguarModel;
    int biosType;
    bool allowM68KExceptionCatch;
    bool allowWritesToROM;
    bool useFastBlitter;
    char EEPROMPath[MAX_PATH];
};

extern VJSettings vjs;

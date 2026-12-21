// jaguar_file_stub.cpp
// Replaces JAGUAR REFERENCE 1/src/file.cpp (which depends on libelf/gelf).
// Implements only the functions the VJ core actually calls at runtime.

#include "file.h"
#include "log.h"
#include <memory.h>
#include <settings.h>
#include "unzip.h"
#include "universalhdr.h"
#include "crc32.h"

#include "eeprom.h"
#include "JaguarHackDB.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>

extern uint8_t  jagMemSpace[];
extern uint32_t jaguarROMSize;
extern uint32_t jaguarRunAddress;
extern uint32_t jaguarMainROMCRC32;
extern bool     jaguarCartInserted;

// ---------------------------------------------------------------------------
// Load raw binary from disk
// ---------------------------------------------------------------------------
static uint32_t loadRaw(uint8_t *& buf, const char * path)
{
    FILE * f = fopen(path, "rb");
    if (!f) { WriteLog("FILE: cannot open '%s'\n", path); return 0; }
    fseek(f, 0, SEEK_END);
    uint32_t size = (uint32_t)ftell(f);
    rewind(f);
    if (!size || size > 0x600200) { fclose(f); return 0; }
    buf = (uint8_t *)malloc(size);
    if (!buf) { fclose(f); return 0; }
    if (fread(buf, 1, size, f) != size) { free(buf); buf = nullptr; size = 0; }
    fclose(f);
    return size;
}

// ---------------------------------------------------------------------------
// Try to load from ZIP, fall back to raw
// ---------------------------------------------------------------------------
uint32_t JaguarLoadROM(uint8_t *& rom, char * path)
{
    // Check for ZIP extension
    const char * ext = strrchr(path, '.');
    if (ext && (_stricmp(ext, ".zip") == 0))
    {
        FILE * f = fopen(path, "rb");
        if (f)
        {
            ZipFileEntry entry;
            if (GetZIPHeader(f, entry) && entry.uncompressedSize > 0 && entry.uncompressedSize <= 0x600000)
            {
                rom = (uint8_t *)malloc(entry.uncompressedSize);
                if (rom)
                {
                    int result = UncompressFileFromZIP(f, entry, rom);
                    if (result == 0) { fclose(f); return entry.uncompressedSize; }
                    free(rom); rom = nullptr;
                }
            }
            fclose(f);
        }
        return 0;
    }
    return loadRaw(rom, path);
}

// ---------------------------------------------------------------------------
// Main load entry point called by JaguarSystem
// ---------------------------------------------------------------------------
bool JaguarLoadFile(char * path)
{
    uint8_t * rom  = nullptr;
    uint32_t  size = JaguarLoadROM(rom, path);
    if (!size || !rom)
    {
        WriteLog("FILE: JaguarLoadFile failed for '%s'\n", path);
        return false;
    }

    // A copier prefix is separate from the 8 KiB header mapped by the console.
    const uint32_t prefix = size % 0x100000 == 512 && size > 0x100000 ? 512 : 0;
    auto* data = rom + prefix;
    size -= prefix;
    uint32_t base = 0x800000, offset = 0, length = size, entry = 0;
    auto read32 = [&](uint32_t at) -> uint32_t {
        return (uint32_t(data[at]) << 24) | (uint32_t(data[at+1]) << 16)
             | (uint32_t(data[at+2]) << 8) | data[at+3];
    };
    const uint32_t crc = crc32_calcCheckSum(data, size);
    const auto* profile = JaguarHackDB::find(crc, "");
    if (profile && profile->crc32 == crc && profile->compat.raw_load_address) {
        base = entry = profile->compat.raw_load_address;
    } else if (size >= 0x2e && !memcmp(data + 0x1c, "JAGR", 4) && GET16(data, 0x20) == 3) {
        offset = 0x2e;
        base = read32(0x22);
        length = read32(0x26);
        // Some Jaguar Server v3 tools emit zero for the payload length.
        if (!length) length = size-offset;
        entry = read32(0x2a);
    } else if (size>=0x2c && !memcmp(data+0x1c,"JAGR",4) && GET16(data,0x20)==2) {
        offset=0x2a;
        base=entry=read32(0x22);
        length=read32(0x26);
    } else if (size>=0x2002 && read32(0x404)==0xffffffff &&
               read32(0x2000)==0x23fc0007 && read32(0x2004)==0x000700f0) {
        // Padded development cartridge with a blank boot header.
        entry=0x802000;
    } else if (size >= 0x24 && GET16(data, 0) == 0x601b) {
        offset = 0x24;
        base = entry = read32(0x16);
        length = read32(2) + read32(6);
        if (length < read32(2)) length = 0;
    } else if (size >= 0xa8 && GET16(data, 0) == 0x0150 && GET16(data, 2) == 3
               && GET16(data, 0x10) == 0x1c) {
        offset = 0xa8;
        base = read32(0x28);
        entry = read32(0x24);
        length = read32(0x18) + read32(0x1c);
        if (length < read32(0x18)) length = 0;
    } else if ((size + 0x2000) % 0x100000 == 0) {
        base = entry = 0x802000;
    } else if (size >= 0x408) {
        entry = read32(0x404);
    }

    const bool ram = base >= 8 && base < 0x200000;
    const bool cart = base >= 0x800000 && base < 0xe00000;
    if ((!ram && !cart) || length < 2 || length > size - offset ||
        length > (ram ? 0x200000 : 0xe00000) - base ||
        (entry & 1) || entry < base || entry - base > length - 2) {
        WriteLog("FILE: invalid image or entry point %08X\n", entry);
        free(rom);
        return false;
    }
    memset(jagMemSpace + 0x800000, 0xff, 0x600000);
    memcpy(jagMemSpace + base, data + offset, length);
    // A 2 MiB board with A21 undecoded also responds at $A00000.
    // Keep the original image length for the BIOS, CRC and save handling.
    if (profile && profile->crc32 == crc && profile->compat.mirror_2mb &&
        base == 0x800000 && length == 0x200000)
        memcpy(jagMemSpace + 0xa00000, data + offset, length);
    jaguarROMSize = length;
    jaguarRunAddress = entry;
    jaguarMainROMCRC32 = crc;
    jaguarCartInserted = cart;
    EepromInit();

    WriteLog("FILE: loaded '%s'  size=%u  runAddr=$%08X  CRC32=$%08X\n",
             path, size, jaguarRunAddress, jaguarMainROMCRC32);

    free(rom);
    return true;
}

bool AlpineLoadFile(char *)
{
    WriteLog("FILE: AlpineLoadFile not supported in Iris build\n");
    return false;
}

bool DebuggerLoadFile(char *)
{
    WriteLog("FILE: DebuggerLoadFile not supported in Iris build\n");
    return false;
}

uint32_t GetFileFromZIP(const char *, FileType, uint8_t *&) { return 0; }
uint32_t GetFileDBIdentityFromZIP(const char *)             { return 0; }
bool     FindFileInZIPWithCRC32(const char *, uint32_t)     { return false; }
uint32_t ParseFileType(uint8_t *, uint32_t)                 { return JST_ROM; }
bool     HasUniversalHeader(uint8_t * rom, uint32_t size)
{
    return (size >= 8192 && memcmp(rom, universalCartHeader, 8192) == 0);
}

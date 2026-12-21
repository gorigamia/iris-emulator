#include "core/audio/AudioOutput.h"
//
// DAC (really, Synchronous Serial Interface) Handler
//
// Originally by David Raingeard
// GCC/SDL port by Niels Wagenaar (Linux/WIN32) and Caz (BeOS)
// Rewritten by James Hammons
// (C) 2010 Underground Software
//
// JLH = James Hammons <jlhamm@acm.org>
//
// Who  When        What
// ---  ----------  -------------------------------------------------------------
// JLH  01/16/2010  Created this log ;-)
// JLH  04/30/2012  Changed SDL audio handler to run JERRY
//

// Need to set up defaults that the BIOS sets for the SSI here in DACInit()... !!! FIX !!!
// or something like that... Seems like it already does, but it doesn't seem to
// work correctly...! Perhaps just need to set up SSI stuff so BUTCH doesn't get
// confused...

// After testing on a real Jaguar, it seems clear that the I2S interrupt drives
// the audio subsystem. So while you can drive the audio at a *slower* rate than
// set by SCLK, you can't drive it any *faster*. Also note, that if the I2S
// interrupt is not enabled/running on the DSP, then there is no audio. Also,
// audio can be muted by clearing bit 8 of JOYSTICK (JOY1).
//
// The main event loop clocks DSP, SSI and sample output together. SDL only
// drains queued samples and never executes emulated instructions.

#include "dac.h"

#include "SDL.h"
#include "cdrom.h"
#include "JaguarCD.h"
#include <algorithm>
#include "dsp.h"
#include "event.h"
#include "jerry.h"
#include "jaguar.h"
#include "log.h"
#include "m68000/m68kinterface.h"
//#include "memory.h"
#include "settings.h"


//#define DEBUG_DAC

#define BUFFER_SIZE			0x10000				// Make the DAC buffers 64K x 16 bits
#define DAC_AUDIO_RATE		48000				// Set the audio rate to 48 KHz

// Jaguar memory locations

#define LTXD			0xF1A148
#define RTXD			0xF1A14C
#define LRXD			0xF1A148
#define RRXD			0xF1A14C
#define SCLK			0xF1A150
#define SMODE			0xF1A154

// Global variables

// These are defined in memory.h/cpp
//uint16_t lrxd, rrxd;							// I2S ports (into Jaguar)

// Local variables

static SDL_AudioDeviceID output;
static int16_t samples[512];
static int volume = 100;
void DACSetVolume(int percent) { volume = percent; }
static unsigned used;
static bool paused;

static void DSPSampleCallback()
{
    if (output && !paused) {
        int left=static_cast<int16_t>(ltxd), right=static_cast<int16_t>(rtxd);
        JaguarCDMix(left,right);
        samples[used++] = std::clamp(left * volume / 100,-32768,32767);
        samples[used++] = std::clamp(right * volume / 100,-32768,32767);
        if (used == sizeof(samples) / sizeof(samples[0])) {
            IrisAudio::observe(samples, 512);
            if (SDL_GetQueuedAudioSize(output) < DAC_AUDIO_RATE * 4 / 12)
                SDL_QueueAudio(output, samples, sizeof(samples));
            used = 0;
        }
    }
    SetCallbackTime(DSPSampleCallback, 1000000.0 / DAC_AUDIO_RATE);
}

bool DACSelectDevice(const char *name)
{
    if (!vjs.DSPEnabled || !vjs.audioEnabled) return false;
    if (output) IrisAudio::close(output);
    used = 0;
    SDL_AudioSpec desired{};
    desired.freq = DAC_AUDIO_RATE;
    desired.format = AUDIO_S16SYS;
    desired.channels = 2;
    desired.samples = 512;
    output = IrisAudio::open(name, desired);
    if (output) SDL_PauseAudioDevice(output, paused);
    return output != 0;
}

void DACInit()
{
    paused = true;
    sclk = 19;
    DACSelectDevice(nullptr);
}

void DACReset()
{
    used = 0;
    ltxd = rtxd = lrxd = rrxd = 0;
    extern bool jaguarCartInserted;
    smode = jaguarCartInserted ? SMODE_INTERNAL : 0;
    if (output) SDL_ClearQueuedAudio(output);
    RemoveCallback(DSPSampleCallback);
    SetCallbackTime(DSPSampleCallback, 1000000.0 / DAC_AUDIO_RATE);
}

void DACPauseAudioThread(bool state)
{
    paused = state;
    if (!output) return;
    SDL_PauseAudioDevice(output, state);
    if (state) {
        SDL_ClearQueuedAudio(output);
        used = 0;
    }
}

void DACDone()
{
    if (output) IrisAudio::close(output);
    output = 0;
}

#if 0
//
// Calculate the frequency of SCLK * 32 using the divider
//
int GetCalculatedFrequency(void)
{
	int systemClockFrequency = (vjs.hardwareTypeNTSC ? RISC_CLOCK_RATE_NTSC : RISC_CLOCK_RATE_PAL);

	// We divide by 32 here in order to find the frequency of 32 SCLKs in a row (transferring
	// 16 bits of left data + 16 bits of right data = 32 bits, 1 SCLK = 1 bit transferred).
	return systemClockFrequency / (32 * (2 * (SCLKFrequencyDivider + 1)));
}
#endif


//
// LTXD/RTXD/SCLK/SMODE ($F1A148/4C/50/54)
//
void DACWriteByte(uint32_t offset, uint8_t data, uint32_t who/*= UNKNOWN*/)
{
	WriteLog("DAC: %s writing BYTE %02X at %08X\n", whoName[who], data, offset);
	if (offset == SCLK + 3)
		DACWriteWord(offset - 3, (uint16_t)data);
}


void DACWriteWord(uint32_t offset, uint16_t data, uint32_t who/*= UNKNOWN*/)
{
	if (offset == LTXD + 2)
	{
		ltxd = data;
	}
	else if (offset == RTXD + 2)
	{
		rtxd = data;
	}
	else if (offset == SCLK + 2)					// Sample rate
	{
		WriteLog("DAC: Writing %u to SCLK (by %s)...\n", data, whoName[who]);

		sclk = data & 0xFF;
		JERRYI2SInterruptTimer = -1;
		RemoveCallback(JERRYI2SCallback);
		JERRYI2SCallback();
	}
	else if (offset == SMODE + 2)
	{
//		serialMode = data;
		smode = data;
		WriteLog("DAC: %s writing to SMODE. Bits: %s%s%s%s%s%s [68K PC=%08X]\n", whoName[who],
			(data & 0x01 ? "INTERNAL " : ""), (data & 0x02 ? "MODE " : ""),
			(data & 0x04 ? "WSEN " : ""), (data & 0x08 ? "RISING " : ""),
			(data & 0x10 ? "FALLING " : ""), (data & 0x20 ? "EVERYWORD" : ""),
			m68k_get_reg(NULL, M68K_REG_PC));
	}
}


//
// LRXD/RRXD/SSTAT ($F1A148/4C/50)
//
uint8_t DACReadByte(uint32_t offset, uint32_t who/*= UNKNOWN*/)
{
//	WriteLog("DAC: %s reading byte from %08X\n", whoName[who], offset);
	return 0xFF;
}


//static uint16_t fakeWord = 0;
uint16_t DACReadWord(uint32_t offset, uint32_t who/*= UNKNOWN*/)
{
//	WriteLog("DAC: %s reading word from %08X\n", whoName[who], offset);
//	return 0xFFFF;
//	WriteLog("DAC: %s reading WORD %04X from %08X\n", whoName[who], fakeWord, offset);
//	return fakeWord++;
//NOTE: This only works if a bunch of things are set in BUTCH which we currently don't
//      check for. !!! FIX !!!
// Partially fixed: We check for I2SCNTRL in the JERRY I2S routine...
//	return GetWordFromButchSSI(offset, who);
	if (offset == LRXD || offset == RRXD)
		return 0x0000;
	else if (offset == LRXD + 2)
		return lrxd;
	else if (offset == RRXD + 2)
		return rrxd;

	return 0xFFFF;	// May need SSTAT as well... (but may be a Jaguar II only feature)
}


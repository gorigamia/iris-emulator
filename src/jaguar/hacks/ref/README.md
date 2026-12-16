# Referência: Scripts BigPEmu

Scripts-fonte do BigPEmu (Rich Whitehouse) usados como referência para
implementar os hacks de compatibilidade no Íris Emulator.

Extraídos de `JAGUAR REFERENCE 2.0/Scripts/`.

Cada jogo tem seu script `.c` com breakpoints M68K, injeção de GPU,
mouselook, e outras correções de emulação. Os `.bigpcvm` são os módulos
compilados (bytecode) — não incluídos aqui.

## Jogos cobertos

| Script | Jogo | Hacks principais |
|--------|------|-----------------|
| `doom.c` | Doom | Menu stall fix, GPU throttle, music mixing |
| `avp.c` | Alien vs Predator | VB count framerate boost, mouselook, stereo 3D |
| `checkered_flag.c` | Checkered Flag | Native res rendering, analog steering, sky textures |
| `cybermorph.c` | Cybermorph | GPU program injection, texture filter, native render |
| `wolf3d.c` | Wolfenstein 3D | Mouselook, always strafe/run |
| `iron_soldier.c` | Iron Soldier | Mouselook (yaw/pitch), analog acceleration |
| `t2k_rotary.c` | Tempest 2000 | Rotary controller patch, text input fix |
| `brett_hull_hockey.c` | Brett Hull Hockey | VCount sync fix, GPU pipeline disable |
| `mc3d_vr.c` | Missile Command 3D | Stereoscopic 3D, head tracker |
| `raiden.c` | Raiden | Touch controls |
| `myst.c` | Myst | Touch controls (DSP injection) |
| `breakout_2k.c` | Breakout 2000 | Touch controls |
| `towers2.c` | Towers 2 | Touch controls, uncapped framerate |
| `vidgrid.c` | Vid Grid | Touch controls |
| `unaligned_load_hack.c` | Mad Bodies / Gorf Classic | Unaligned load crash fix |
| `turbo_joy.c` | Utilitário | Rapid fire / turbo |

## Como usar

Os scripts são exclusivamente referência — o sistema de hacks do Íris
usa `hacks.json` (na pasta `hacks/`) com endereços M68K e nomes de
ação que mapeiam para as implementações C++ em `JaguarSystem.cpp`.

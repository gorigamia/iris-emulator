# Jaguar Hack Library

Biblioteca externa de hacks e perfis de compatibilidade para jogos Jaguar.

## Estrutura

```
hacks/
├── hacks.json        ← Banco de dados de hacks (EDITAR AQUI)
├── ref/              ← Scripts de referência do BigPEmu
│   ├── doom.c
│   ├── avp.c
│   ├── checkered_flag.c
│   ├── cybermorph.c
│   ├── wolf3d.c
│   ├── iron_soldier.c
│   ├── t2k_rotary.c
│   ├── ...
│   ├── include/      ← Headers da runtime do BigPEmu
│   ├── vj_HistoryNotes.txt
│   └── info.txt
└── README.md
```

## Como adicionar um hack para um jogo

1. Abra `hacks.json`
2. Adicione uma entrada nova no array `"games"`
3. O CRC32 do jogo aparece no log debug quando carregar o ROM
4. Se não souber o CRC32, o sistema tenta匹配 pelo nome do arquivo
5. As `patches` são endereços M68K + ação (ex: `"Doom_MenuStall"`)
6. O perfil `compat` controla flags de timing do core VJ

## Ações de patch disponíveis

| Ação | Descrição |
|------|-----------|
| `Doom_MenuStall` | Stall manual da CPU quando blitter trava o barramento |
| `Doom_PatchGPUThrottle` | Ajusta contagem de throttle da GPU |
| `CF_UploadDrawCode` | Injeta breakpoint de draw poly na GPU |
| `CF_DrawSky` | Captura framebuffer para render de céu |
| `CF_BufferFlip` | Limpa lista de polígonos nativos |
| `CF_GameBegin` | Marca início do jogo |
| `CF_GameEnd` | Marca fim do jogo |
| `AvP_SetVidParams` | Ajusta vbcount para framerate melhor |
| `CM_UploadGPU` | Rastreia upload de programa GPU |
| `CM_UploadGPUFinish` | Injeta breakpoint de draw poly |
| `CM_BgBlit` | Limpa poly list e configura render nativo |
| `CM_EndFrame` | Limpa buffer atual |

## Flags de compatibilidade

| Flag | Tipo | Default | Descrição |
|------|------|---------|-----------|
| `op_stop_on_gpu_object` | bool | false | OP para em GPU objects (3D) |
| `dsp_cycle_mult` | int | 1 | Multiplicador de ciclos DSP |
| `use_original_blitter` | bool | false | Usar blitter original (3D) |
| `mirror_2mb` | bool | false | Repete cartucho de 2 MiB em $A00000 para o CRC indicado. |
| `gpu_wait_pc` | hex | 0 | Início da espera de 14 bytes do Flip Out. Ajusta o orçamento da GPU em 25% apenas nesse laço. |
| `gpu_cycle_mult` | int | 2 | Multiplicador de ciclos GPU |
| `force_ntsc` | bool | false | Forçar timing NTSC |

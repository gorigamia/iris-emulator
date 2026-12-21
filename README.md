# Iris Emulator

Qt 6 Widgets desktop emulator for Atari 2600, Atari Lynx, Atari Jaguar, and Jaguar CD (experimental).

<p align="center">
  <img src="src/resources/iris_logo.svg" width="220" alt="Iris Emulator Logo"/>
</p>

<p align="center">
  <b>Multi-system Atari emulator</b><br>
  C++17 / Qt 6 Widgets / SDL2<br>
  Developed by <b>Gorigamia</b> &amp; <b>Aleister93MarkV</b>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/platform-Windows%20x64-lightgrey?style=flat-square"/>
  <img src="https://img.shields.io/badge/license-GPL--3.0-green?style=flat-square"/>
  <img src="https://img.shields.io/badge/Qt-6-41CD52?style=flat-square"/>
</p>

## Current status

This repository is under active development. The current desktop build is the Qt 6 Widgets frontend (`irisemulator`).

- **Atari 2600**: playable core work in progress (6507/TIA/RIOT, common banked mappers including F8/F6/F4/E0/SC/3F/3E/FA/FE).
- **Atari Lynx**: powered by Gearlynx integration; HLE boot supported, optional `lynxboot.img` BIOS for commercial titles.
- **Atari Jaguar**: powered by a Virtual Jaguar RX-based core integration; cartridge boot/playback work in progress.
- **Jaguar CD** uses the same Jaguar processor and video implementation as cartridges, with native CUE/BIN boot and partial CD BIOS services.

Supply your own games and BIOS files. The screenshots below document local tests.

## Game compatibility · Testes locais

[Jaguar por jogo](#atari-jaguar) · [Lynx e Atari 2600](#lynx-e-atari-2600) · [Build instructions](#build-from-source-windows-x64)

As capturas abaixo vieram do próprio Íris. Os testes foram feitos em várias versões durante o desenvolvimento. Cada arquivo conta uma vez, incluindo variantes, protótipos, demos e utilitários. Uma partida curta pode deixar falhas de fases posteriores sem registro.

| Sistema | Arquivos | Resultado observado |
|---|---:|---|
| Atari Jaguar | 139 | 47 chegaram à partida, 24 precisam de revisão visual, 11 chegaram ao menu ou à abertura, 13 apresentaram falhas e 44 são demos ou utilitários |
| Atari Lynx | 119 | Todos exibiram imagem com alguma mudança no teste estendido de abertura |
| Atari 2600 | 15 | Todos exibiram imagem no teste estendido. Dois precisaram de mais tempo para iniciar |
| Jaguar CD | — | Inicialização e leitura de setores testadas com dados sintéticos. Discos comerciais pendentes |

### Atari Jaguar

| Fight for Life | Flip Out! | Ruiner Pinball |
|:--:|:--:|:--:|
| ![Kara e Ian em combate](docs/screenshots/jaguar/fight-for-life.png) | ![Segundo puzzle de Flip Out](docs/screenshots/jaguar/flip-out.png) | ![Vista superior da mesa Ruiner](docs/screenshots/jaguar/ruiner-pinball.jpg) |
| Combate com áudio. Os nomes somem em alguns quadros. | Fase 2 de 11 com início direto e com BIOS. | Bola lançada na mesa Ruiner. A mesa Tower ainda precisa de teste. |
| **Super Burnout** | **Rayman** | **Doom** |
| ![Moto na curva de Super Burnout](docs/screenshots/jaguar/super-burnout.jpg) | ![Rayman na floresta](docs/screenshots/jaguar/rayman.jpg) | ![Corredor e painel de Doom](docs/screenshots/jaguar/doom.jpg) |
| Corrida repetida com BIOS após corrigir a falha na curva. | Personagem e cenário da fase visíveis. | Visão em primeira pessoa e painel de jogo. |

#### Problemas encontrados

| Wolfenstein 3D | I-War | SlamRacer Demo |
|:--:|:--:|:--:|
| ![Partida de Wolfenstein 3D](docs/screenshots/jaguar/wolfenstein-3d.jpg) | ![Polígonos atravessando a cena em I-War](docs/screenshots/jaguar/i-war.jpg) | ![Faixas verticais em SlamRacer](docs/screenshots/jaguar/slamracer.jpg) |
| A partida avançou sem áudio nos disparos testados. | Polígonos grandes se cruzam na entrada da fase. | Houve áudio e faixas verticais. O menu não apareceu. |

#### Resultados por jogo

As **332 execuções** incluem repetições com BIOS, configurações diferentes e correções do núcleo. Abra uma categoria e procure pelo nome ou pelo CRC32 para identificar a versão. A coluna de observações reúne o que ocorreu nas tentativas.

<details>
<summary><strong>Partida confirmada (47)</strong></summary>

| Jogo ou arquivo | CRC32 | Observações |
|---|---|---|
| Alien vs Predator (1994) | `DC187F82` | A primeira rodada parou no carregamento. Com a BIOS, chegou à visão em primeira pessoa com a personagem Alien. |
| Alien vs Predator (Alpha) | `4242DFA7` | Visão interna e arma. Porta e parede mudam com os comandos de direção. |
| Asteroid (2000) (PD) | `82629A5B` | B iniciou uma partida com nave e asteroides. |
| Atari Karts (1995) | `E28756DE` | Karts alinhados e pista visível. Não foi testada uma volta inteira. |
| Attack of the Mutant Penguins (1996) | `CD5BF827` | Cena com tutorial, personagem e inimigos. Faixas na transição da seleção para o mapa. |
| Brutal Sports Football (1994) (Telegames) | `0FDCEB66` | Partida no campo com jogadores, placar e cronômetro. |
| Bubsy - Fractured Furry Tails (1994) | `2E17D5DA` | Primeiro capítulo, salto e deslocamento com o cronômetro em andamento. |
| Cannon Fodder (1995) (Computer West) | `BDA405C6` | Missão 1 após briefing. Visão do mapa com esquadrão e vegetação. |
| Checkered Flag (1994) | `FA7775AE` | Corrigido no reteste. Antes havia áudio e tela preta. Agora o carro chega à pista e o cronômetro avança tanto no início direto quanto com BIOS. |
| Club Drive (1994) | `EEE8D61D` | Câmera do carro em cenário poligonal. Velocidade permaneceu baixa, sem confirmar uma volta. |
| Cybermorph (1993) | `BDE67498` | Nave e painel após a escolha do planeta. A cena muda lentamente. |
| Defender 2000 (1996) | `27594C6A` | Nave, montanhas e placar em movimento. |
| Doom - Evil Unleashed (1994) | `5E2CDBC0` | Corredor em primeira pessoa. A direção da câmera e a munição mudam. |
| Dragon - The Bruce Lee Story (1994) | `8FEA5AB0` | Luta no galpão depois de uma longa permanência no menu. |
| Evolution - Dino Dudes (1993) | `0EC5369D` | Fase com plataformas e personagens após a seleção inicial. |
| Fever Pitch Soccer (1995) | `3615AF6A` | A execução mais longa com BIOS chegou ao campo Brasil e Kuwait. |
| Fight for Life (1996) [a1] | `C6C7BA62` | Com o blitter em Automático, a luta de Kara e Ian avançou até 3.600 quadros com golpes e sinal PCM. Os nomes dos lutadores desapareceram em parte das capturas e houve um quadro preto isolado durante a luta. Para iniciar, selecione Begin Game com ↑ e confirme com C. |
| Fight for Life (1996) | `B14C4753` | Com o blitter em Automático, a luta de Kara e Ian avançou até 3.600 quadros com golpes e sinal PCM. Os nomes dos lutadores desapareceram em parte das capturas e houve um quadro preto isolado durante a luta. Para iniciar, selecione Begin Game com ↑ e confirme com C. |
| Flashback (1995) (U.S. Gold) | `DE55DCC7` | Após a introdução, o teste com BIOS exibiu a primeira fase na selva. |
| Flip Out (1995) | `892BC67C` | A tela preta foi corrigida. Com início direto e com BIOS, a peça verde foi para o centro e a fase 2 de 11 abriu com imagem e sinal de áudio. Com desempenho em 125%, foi testada a primeira fase. Fases posteriores pendentes. |
| JagMania (Apr 18) (1998) (PD) | `1E68B4D1` | C iniciou o labirinto. O placar e a posição do personagem mudaram. |
| JagMania (Jan 06) (2001) (PD) | `1ED4C963` | C iniciou a fase com labirinto e placar. |
| JagMania (Jul 8) (2000) (PD) | `88F4D5ED` | A versão sem cabeçalho também entrou no labirinto com C. |
| JagMania (Sep 10) (2000) (PD) | `D0CDBD65` | Fase aberta com C. A câmera acompanha o movimento. |
| JagMarble (1999) (PD) | `EBAFD0DE` | Bola em movimento sobre a malha tridimensional. O cronômetro avança. |
| JagMarble (2000) (PD) | `1B57A623` | Bola em movimento sobre a malha tridimensional. O cronômetro avança. |
| JagMarble (Jul 13) (1997) (PD) | `C1D3612C` | Bola em movimento sobre a malha tridimensional. O cronômetro avança. |
| Missile Command 3D (1995) | `DA9C4162` | Mira, disparos, explosões e painel em duas vistas. |
| NBA Jam TE (1996) | `0AC83D77` | No teste prolongado, o jogo passou da escolha de iniciais para a quadra com placar e jogadores. |
| Painter (1996) (PD) | `27C7C6A3` | B inicia a fase Man with a hat. A abre a entrada de senha. |
| Painter (bin) (1996) (PD) | `71269584` | O BIN entrou na mesma fase da versão com cabeçalho ao pressionar B. |
| Raiden (1994) | `0509C85E` | Após a decolagem, nave e painel lateral visíveis na fase. |
| Rayman (1995) (UBI Soft) | `A9F8A00E` | A execução Fase passou das iniciais e entrou na floresta. O personagem se moveu entre a placa e o cogumelo. |
| Rayman Demo (1995) (UBI Soft) | `E6BD422C` | A revisão reconheceu a ROM sem cabeçalho. A fase da floresta apareceu com movimento. Não houve sinal PCM nesta demo. |
| Ruiner Pinball (1995) | `5B6BB205` | Mesa Ruiner com blitter em Automático. Com e sem BIOS, o teste selecionou a mesa com B, lançou com A e alternou os flippers. Vídeo em movimento e sinal de áudio. Tower e sessões longas ainda precisam de verificação. |
| Super Burnout (1995) | `6F8B2547` | A curva encerrava o processo com 0xC0000094. O ajuste de recorte de objetos permitiu completar a mesma sequência e repetir a corrida com BIOS. |
| Super Cross 3D (1995) [a1] | `EC22F572` | Treino de San Jose. Moto, percurso e contagem regressiva visíveis. |
| Super Cross 3D (1995) | `4A08A2BD` | Treino de San Jose, com rivais e largada visíveis. |
| Syndicate (1995) (Ocean) | `58272540` | Após a seleção da equipe, o mapa isométrico e o painel aparecem. |
| Tempest 2000 (1994) | `6B2B95AD` | Fase vetorial com mira e inimigos. O jogo é pesado para executar durante a varredura paralela. |
| Ultra Vortek (1995) | `0F6A1C2C` | Luta na sala de espelhos com golpes e barras de energia. |
| Ultra Vortek (Beta) (1995) | `A27823D8` | Luta na arena, com troca de golpes e queda do adversário. |
| Val D'Isere Skiing & Snowboarding (1994) | `C9608717` | Descida na neve e cronômetro correndo após a largada. |
| White Men Can't Jump (1995) | `14915F20` | Quadra e jogadores após a seleção das equipes. |
| Wolfenstein 3D (1994) | `E91BD644` | Partida com movimento, disparos e munição. O áudio faltou no início direto. Com BIOS, houve sinal na abertura, mas o pico PCM foi zero nos últimos 1.250 quadros, incluindo os disparos. |
| Zool 2 (1994) | `8975F48B` | Fase com plataformas e placar depois da abertura. |
| Zoop! (1996) | `C5562581` | Área de jogo com peças em movimento e pontuação. |

</details>

<details>
<summary><strong>Imagem com problemas ou em revisão (24)</strong></summary>

| Jogo ou arquivo | CRC32 | Observações |
|---|---|---|
| Assassin Demo, The - Release 2 (PD) | `4750BBFF` | Abertura com logotipo e texto. O teste de 960 quadros avançou lentamente e atingiu o limite de 125 segundos. |
| Assassin Demo, The Part 1 (1999) (PD) | `0DB47415` | Áreas retangulares de cor sobre o título. O teste inicial após a correção do carregador excedeu o limite de tempo. |
| BadCode4 (Metal) by Badcoder (jag) (2000) (PD) | `7D74B6F0` | O primeiro teste após a correção do carregador terminou com 0xC0000409. Em nova execução, chegou ao jogo de bola. A falha é intermitente. |
| DEMO1 (bin) (PD) | `E89D0F72` | Barras amarelas e pretas em vez de uma cena estável, com borda vermelha. |
| DEMO1 (PD) | `9E925A24` | Grandes faixas chapadas e tela vermelha. Pode ser um padrão de demonstração. |
| DEMO1B (PD) [a1] | `C7B6D7FC` | Jogadores no campo, depois áreas pretas sobre a cena. |
| DEMO1B (PD) | `E1734368` | Jogadores e campo visíveis. Blocos pretos sobre o campo no fim da sequência. |
| DEMO1C (PD) | `6ACC377B` | Faixas escuras sobre a animação de futebol, seguidas de tela escura com moldura. |
| Double Dragon V (1995) (Williams) | `348E6449` | Chegou à luta. Foram detectadas alternâncias entre imagens e quadros escuros. Verificar se são efeitos dos golpes. |
| Hover Strike (1995) | `4899628F` | Missão e cabine visíveis antes de escurecer. O primeiro teste excedeu o limite antes do fim. |
| Hubble Fade by Robert Jurziga (PD) | `2708D9FE` | A nebulosa aparece, fica quase toda preta e reaparece. Pode ser a transição de brilho prevista pela demo. |
| Hubble Nebula by Robert Jurziga (PD) | `72DD1CB8` | Alternância entre a nebulosa e um fundo escuro com uma faixa na lateral. |
| I-War (1995) | `97EB4651` | Ataques e painel aparecem. Polígonos muito grandes se cruzam durante a entrada no cenário. Conferir a transição. |
| JagMania (Aug 31) (2000) (PD) | `0E768B5A` | Texto incompleto no menu em duas execuções. A fase abre com C e o labirinto aparece. |
| Jaguar Server (Program Examples) - 27OBJ (PD) | `AF81E751` | A figura deixa cópias horizontais e desaparece na primeira rodada. A revisão excedeu 125 segundos, sem concluir o teste reduzido. |
| Jaguar Server (Program Examples) - INTRO (PD) | `15DF5CF9` | O letreiro Jaguar aparece parcialmente e some. O restante da captura ficou preto. |
| Jaguar Server (Program Examples) - INTROMOD (PD) | `EC130C25` | Após um letreiro Jaguar parcial, o restante da amostra ficou preto. |
| Jaguar Server (Program Examples) - SCALE (PD) | `60E86BF6` | O felino desaparece. Fundo uniforme e contador de programa fora da faixa de 24 bits ao final. |
| Jaguar Server (Program Examples) - SCALE3 (PD) | `CD61879B` | Imagem do felino parcialmente fora da tela, seguida de fundo uniforme. |
| Jaguar Tetris (1995) (PD) | `C539EF03` | Ruído no tabuleiro seguido por tela preta. A repetição com outro blitter também terminou em preto. |
| JSSDemoII (Jaguar Sound System) V1.0b (10.11.2002) (PD) | `FFC859F8` | Tela de inicialização sem sinal PCM até o fim da amostra. Requer confirmação do comando de início. |
| Ladybug Demo (PD) | `0EB3579B` | Painéis se sobrepõem e ficam pretos sobre fundo vermelho. Conferir se faz parte da animação. |
| Ladybug Demo (rom) (PD) | `549844D6` | Mesma sequência de painéis sobrepostos e fundo vermelho que na versão JAG. |
| Pitfall - The Mayan Adventure (1995) | `817A2273` | A fase apareceu com a sequência normal. No teste dirigido a tela ficou preta após os logotipos. Comparar as duas entradas. |

</details>

<details>
<summary><strong>Só menu ou abertura confirmados (11)</strong></summary>

| Jogo ou arquivo | CRC32 | Observações |
|---|---|---|
| FORCE Design - Legion Force Jidai Intro Demo 0! (2001) (PD) | `1A68194C` | Título Legion Force e pedido de disparo. |
| International Sensible Soccer (1995) | `5A101212` | Menu e ajustes de duração e dificuldade. Não foi confirmada uma partida. |
| Iron Soldier (1994) [a1] | `F7F3462B` | Seleção de missão e equipamento. Sem missão em andamento nas capturas iniciais. |
| Iron Soldier (1994) | `08F15576` | Chegou à escolha de armamentos. Nenhum combate comprovado. |
| Kasumi Ninja (1994) | `0957A072` | Navegação pelo corredor de seleção e mensagem de entrada na arena. |
| Phase Zero (2000) (PD) [a1] | `EA9B3FA7` | A seleção de missão ficou estática. A tentativa longa excedeu o limite de tempo. Sem confirmar o início da missão. |
| Phase Zero (2000) (PD) | `4203E23D` | A revisão aceitou o cartucho com cabeçalho vazio. Chegou à seleção de missão e permaneceu ali. |
| Pinball Fantasies (1995) (Computer West) | `5CFF14AB` | Recordes e seleção de mesa. A bola em jogo não foi confirmada. |
| Theme Park (1995) (Ocean) | `47EBC158` | Perfil e opções da abertura. Construção do parque não confirmada. |
| Trevor McFur in the Crescent Galaxy (1993) | `1E451446` | Seleção da missão e briefing com o retrato do piloto. |
| Troy Aikman NFL Football (1995) (Williams) | `38A130ED` | Depois do sorteio da moeda apareceu a escolha tática. Não foi confirmada a primeira jogada. |

</details>

<details>
<summary><strong>Falhas de carga, vídeo, áudio ou progressão (13)</strong></summary>

| Jogo ou arquivo | CRC32 | Observações |
|---|---|---|
| Assassin Demo, The Part 1 (for BJL) (1999) (PD) | `D5C01E77` | Variante BJL não reconhecida. Os primeiros bytes diferem dos da outra cópia de Part 1. |
| BadCode4 (Metal) by Badcoder (bin) (2000) (PD) [a1] | `8F1586A9` | A carga passou a funcionar, mas os quadros ficaram escuros e sem áudio. |
| Drumpad by Robert Jurziga (2002) (PD) | `48537047` | Tela preta e ausência de sinal PCM no teste. A função do teclado numérico não foi testada. |
| Fight For Your Life [a2] (arquivo identificado incorretamente) | `2ABADB3D` | CRC 2ABADB3D. Apesar do nome, difere de International Sensible Soccer em apenas 68 dos 2.097.152 bytes. O Qt agora avisa antes de abrir. Para Fight for Life, use a versão principal ou [a1]. |
| Gorf 2000 (PD) | `B4C74036` | Executável carregado, sem imagem ou áudio detectados. |
| Jaguar Server 1.08 UPDATE - KEYB (PD) | `6912ED13` | Arquivo pequeno de Jaguar Server com uma variante de cabeçalho não reconhecida. |
| Kasumi Ninja (1994) [a1] | `CE5F0C11` | A variante a1 ficou preta. Com BIOS apareceu fundo vermelho, seguido por preto. A outra versão abre a seleção de personagens. |
| Mandelbrot Demo (PD) | `39181742` | Formato de executável não aceito pelo carregador. Nenhum quadro produzido. |
| PAULA Preview Demo 2 by Robert Jurziga (PD) | `3CF18719` | A tela do módulo musical abre. Nenhum sinal PCM foi detectado na saída durante o teste. |
| PAULA Preview Demo by Robert Jurziga (PD) | `DA061A4E` | Informações da música visíveis, sem sinal PCM durante a execução. |
| PlaySFX V1.0 by Robert Jurziga (2003) (PD) | `0B216C1A` | Sem imagem e sem sinal PCM. Não foi possível validar os disparos de efeitos. |
| Power Drive Rally (1995) (TWI) | `1660F070` | A seleção de país respondeu a B. Depois do mapa a tela escureceu e o teste excedeu 125 segundos, sem largada confirmada. |
| SlamRacer Demo (PD) | `FBDEDA89` | Faixas verticais azuis e cinzas com áudio durante toda a amostra. Não chegou ao menu. |

</details>

<details>
<summary><strong>Demos e utilitários com saída observada (44)</strong></summary>

| Jogo ou arquivo | CRC32 | Observações |
|---|---|---|
| Arkanna Demo (PD) | `BC3C8272` | Abertura da Storm Works e porta escura. Poucas mudanças de imagem. |
| BadCode0 by Badcoder (bin) (1999) (PD) | `F11D319B` | Animação de BadCode0, aviso e tela de instruções. |
| BadCode0 by Badcoder (cof) (1999) (PD) | `466A92C8` | Animação de BadCode0, aviso e tela de instruções. |
| BadCode1 by Badcoder (bin) (1999) (PD) | `008222AC` | Apresentação e menu numerado. As opções do teclado numérico não foram percorridas. |
| BadCode1 by Badcoder (cof) (1999) (PD) | `800D7C67` | Apresentação e menu numerado. As opções do teclado numérico não foram percorridas. |
| BadCode2 by Badcoder (bin) (2000) (PD) | `D69D1F02` | Apresentação e menu numerado. As opções do teclado numérico não foram percorridas. |
| BadCode2 by Badcoder (cof) (2000) (PD) | `2A0C9443` | Apresentação e menu numerado. As opções do teclado numérico não foram percorridas. |
| BadCode3 by Badcoder (bin) (2000) (PD) | `AC95CA6D` | Animação da abertura do BadCode3 e texto de instruções. |
| BadCode3 by Badcoder (jag) (2000) (PD) | `FFBB1FA3` | Animação da abertura do BadCode3 e texto de instruções. |
| BadCode4 (Metal) by Badcoder (bin) (2000) (PD) | `BA97C724` | Abertura animada e instruções sobre a imagem do controle. |
| BadCode4 (Metal) by Badcoder (rom) (2000) (PD) | `DE51F0FE` | Abertura animada e instruções sobre a imagem do controle. |
| BadCode4 (Modified) by Badcoder (bin) (2000) (PD) | `111D4E2C` | Abertura animada e instruções sobre a imagem do controle. |
| BadCode4 (Modified) by Badcoder (jag) (2000) (PD) | `97757FC2` | Abertura animada e instruções sobre a imagem do controle. |
| BadCode4 (Modified) by Badcoder (rom) (2000) (PD) | `5E6D06B9` | Abertura animada e instruções sobre a imagem do controle. |
| BadCode4 by Badcoder (bin) (2000) (PD) | `22178D94` | Abertura animada e instruções sobre a imagem do controle. |
| BadCode4 by Badcoder (jag) (2000) (PD) | `4491EC09` | Abertura animada e instruções sobre a imagem do controle. |
| BadCode4C by Badcoder (bin) (2000) (PD) | `75E3A725` | Abertura animada e instruções sobre a imagem do controle. |
| BadCode4C by Badcoder (jag) (2000) (PD) | `F4454EFE` | Abertura animada e instruções sobre a imagem do controle. |
| BadCode4N by Badcoder (bin) (2000) (PD) | `B5A901DF` | Abertura animada e instruções sobre a imagem do controle. |
| BadCode4N by Badcoder (jag) (2000) (PD)badcde4n | `159EC9D3` | Abertura animada e instruções sobre a imagem do controle. |
| Chroma-Luma Color Pick (Mouse) by Matthias Domin (1996) (PD) | `37DF04AB` | Paleta colorida e coordenadas. Não houve teste de mouse físico. |
| Chroma-Luma Color Pick by Matthias Domin (bin) (1996) (PD) | `115254E1` | Paleta colorida e coordenadas. Não houve teste de mouse físico. |
| Chroma-Luma Color Pick by Matthias Domin (jag) (1996) (PD) | `2E967B0C` | Paleta colorida e coordenadas. Não houve teste de mouse físico. |
| Chroma-Luma Color Pick by Matthias Domin (jag) (1996) (PD)[a1] | `24ECB02B` | Paleta colorida e coordenadas. Não houve teste de mouse físico. |
| CRZ Demo (PD) | `A1B28439` | Perspectiva de uma sala com piso texturizado e câmera em movimento. |
| Drumpad2 by Robert Jurziga (2002) (PD) | `BAF04511` | Sinal de áudio sem vídeo em utilitário musical. Não foi possível confirmar se deveria exibir interface. |
| JagFest Demo (2001) (PD) | `7DAE6472` | Imagem colorida com logotipo Jaguar e sinal de áudio. |
| Jaguar Server (Program Examples) - 50HZ (PD) | `BE069593` | Exemplo muito curto de Jaguar Server. Sem imagem. Não validado fora do ambiente de desenvolvimento. |
| Jaguar Server (Program Examples) - 60HZ (PD) | `EB135948` | Exemplo de Jaguar Server sem vídeo detectável. Finalidade visual não confirmada. |
| Jaguar Server 1.08 UPDATE - JAGOS (PD) | `44091752` | Atualização do Jaguar Server sem interface visível. Pode depender do ambiente original. |
| JDC Demo V1 (2000) (PD) | `EFFCA60E` | Mensagem de abertura, logotipo e endereço do clube. |
| JDC Demo V2 (2000) (PD) | `8DC5D93C` | Mensagem de abertura, logotipo e endereço do clube. |
| JDC Demo V3 - E-JagFest Demo by Lars Hannig (2000) (PD) | `AA25060D` | A animação dos olhos e do letreiro progride. |
| JDC Example by Lars Hannig (PD) | `1187FF8F` | Logotipo do clube e endereço da página depois do botão A. |
| Joypad-TeamTap Tester by Matthias Domin (2000) (PD) [a1] | `2A65C0D4` | O desenho do controle reage aos comandos. Team Tap não conectado. |
| Joypad-TeamTap Tester by Matthias Domin (2000) (PD) [a2] | `29E9E6AB` | O desenho do controle reage aos comandos. Team Tap não conectado. |
| Joypad-TeamTap Tester by Matthias Domin (2000) (PD) | `239662F4` | O desenho do controle reage aos comandos. Team Tap não conectado. |
| JSSDemo (Jaguar Sound System) V1.0b (08.11.2002) (PD) | `6D3BAE95` | Inicialização do sistema sonoro com sinal PCM. Depois ficou na instrução para usar Option. |
| Memory Dump by Matthias Domin (1999) (PD) | `D9EC011A` | A tela de memória alterna entre hexadecimal e caracteres. |
| Music Demo (2002) (ScatoLOGIC) | `33D8C132` | Player após comando B. Conferir o pico de áudio, o teste não avalia afinação. |
| Native Demo (bin) (1997) | `85A70180` | Nave e asteroides em movimento. Não foi detectado sinal de áudio nesta amostra. |
| Native Demo (jag) (1997) | `B5BDFFA5` | Mesma cena da variante BIN, com nave e asteroides. Sem sinal de áudio na amostra. |
| QSOUND Demo (PD) | `BC62A2BF` | Tela de demonstração Virtual Q Audio com piso quadriculado. |
| SlamRacer Intro (PD) | `63D6C1C6` | A animação do logotipo e as opções aparecem. É a introdução isolada. |

</details>

### Lynx e Atari 2600

O teste de abertura registrou uma imagem visível e contou quantas vezes a imagem mudou. Uma única mudança pode corresponder à tela de título. Controles, som e avanço de fase ainda precisam de testes individuais nesses consoles.

<details>
<summary><strong>Atari Lynx · 119 arquivos com imagem</strong></summary>

| Arquivo | Duração (s) | Mudanças de imagem |
|---|---:|---:|
| Alien Vs Predator (Prototype) (1993) [!] | 22.4 | 6 |
| APB - All Points Bulletin (1990) | 20.1 | 394 |
| Awesome Golf (1991) | 20.1 | 639 |
| Baseball Heroes (1991) | 20.1 | 3 |
| Basketbrawl (1992) [a1] | 20.1 | 25 |
| Basketbrawl (1992) | 20.1 | 25 |
| Batman Returns (1992) | 17.7 | 9 |
| Battle Wheels (1993) (Beyond Games) [o1] | 20.1 | 120 |
| Battle Wheels (1993) | 20.1 | 120 |
| Battlezone 2000 (1996) | 20.1 | 7 |
| Bill & Ted's Excellent Adventure (1991) | 20.1 | 67 |
| Block Out (1990) [o1] | 20.1 | 5 |
| Block Out (1990) | 20.1 | 5 |
| Blue Lightning (1989) [a1] | 20.1 | 74 |
| Blue Lightning (1989) | 20.1 | 74 |
| Blue Lightning Demo (1989) [o1] | 20.1 | 76 |
| Blue Lightning Demo (1989) | 20.1 | 76 |
| Bubble Trouble (1997) (Telegames) | 20.1 | 357 |
| California Games (1991) [o1] | 18.4 | 250 |
| California Games (1991) | 18.4 | 250 |
| Centipede (Prototype) (1987) (Shadowsoft) | 20.1 | 7 |
| Checkered Flag (1991) | 17.8 | 12 |
| Chip's Challenge (1989) [o1] | 20.1 | 134 |
| Chip's Challenge (1989) | 20.1 | 134 |
| Conquest of Zow (1996) | 19.5 | 175 |
| Crystal Mines II (1990) [o1] | 20.1 | 473 |
| Crystal Mines II (1990) | 20.1 | 473 |
| Desert Strike - Return to the Gulf (1993) (Telegames) | 17.7 | 235 |
| Dinolympics (1992) | 22.4 | 55 |
| Dirty Larry - Renegade Cop (1992) | 20.1 | 103 |
| Double Dragon (1993) (Telegames) | 20.1 | 71 |
| Dracula - The Undead (1991) | 20.1 | 7 |
| Dragnet (1995) | 20.1 | 646 |
| Electrocop (1989) [o1] | 20.1 | 63 |
| Electrocop (1989) | 20.1 | 63 |
| European Soccer Challenge (1993) (Telegames) [o1] | 17.6 | 73 |
| European Soccer Challenge (1993) (Telegames) | 17.6 | 73 |
| Eye of the Beholder (Prototype) (1990) (NuFX) | 20.1 | 8 |
| Fat Bobby (1997) (Telegames) | 20.1 | 137 |
| Fidelity Ultimate Chess Challenge (1991) (Telegames) [o1] | 20.1 | 94 |
| Fidelity Ultimate Chess Challenge (1991) (Telegames) | 20.1 | 94 |
| Gates of Zendocon, The (1989) [o1] | 20.1 | 108 |
| Gates of Zendocon, The (1989) | 20.1 | 108 |
| Gauntlet - The Third Encounter (1990) [o1] | 20.1 | 76 |
| Gauntlet - The Third Encounter (1990) | 20.1 | 76 |
| Gordo 106 - The Mutated Lab Monkey (1993) | 20.1 | 109 |
| Hard Drivin' (1993) [o1] | 20.1 | 306 |
| Hard Drivin' (1993) | 20.1 | 306 |
| Hockey (1992) | 20.1 | 197 |
| Hydra (1992) | 20.1 | 179 |
| Ishido - The Way of the Stones (1991) [o1] | 18.3 | 163 |
| Ishido - The Way of the Stones (1991) | 18.3 | 163 |
| Jimmy Conners Tennis (1991) | 20.1 | 152 |
| Joust (1993) (Williams) [o1] | 20.1 | 362 |
| Joust (1993) (Williams) | 20.1 | 362 |
| Klax (1990) | 17.7 | 163 |
| Krazy Ace Minature Golf (1997) (Telegames) | 21.8 | 99 |
| Kung Food (1992) | 20.1 | 61 |
| Lemmings (1993) | 22.5 | 135 |
| Lexis (1999) (Songbird) | 20.7 | 6 |
| Lode Runner (1996) (Kurt Olsen) | 20.0 | 367 |
| Loopz (Prototype) (1992) (Handmade Software) | 20.1 | 33 |
| Lynx Casino (1992) | 20.1 | 139 |
| Lynx Diagnostic Cart V0.02 (1989) | 20.1 | 8 |
| Malibu Bikini Volleyball (1993) | 20.1 | 319 |
| Marlboro Go! (Prototype) (1993) (Digital Image) | 22.4 | 57 |
| Ms. Pac-Man (1990) [a1] | 20.1 | 150 |
| Ms. Pac-Man (1990) | 20.1 | 150 |
| NFL Football (1990) | 20.1 | 61 |
| Ninja Gaiden (1990) | 22.4 | 24 |
| Ninja Gaiden III - The Ancient Ship of Doom (1993) | 20.1 | 102 |
| Pac-Land (1991) [o1] | 20.1 | 175 |
| Pac-Land (1991) | 20.1 | 175 |
| Paperboy (1990) [o1] | 20.1 | 5 |
| Paperboy (1990) | 20.1 | 5 |
| Pinball Jam (1992) | 20.1 | 228 |
| Pit Fighter - The Ultimate Competition (1992) | 20.1 | 103 |
| Power Factor (1992) | 20.1 | 146 |
| Qix (1991) (Telegames) [o1] | 20.1 | 118 |
| Qix (1991) (Telegames) | 20.1 | 118 |
| Raiden (1997) (Telegames) | 20.1 | 6 |
| Rampage (1991) | 20.1 | 142 |
| Rampart (1991) | 17.8 | 98 |
| Road Riot 4WD (Beta) (1994) | 22.4 | 146 |
| RoadBlasters (1990) | 20.1 | 52 |
| Robo-Squash (1990) [o1] | 20.1 | 6 |
| Robo-Squash (1990) | 20.1 | 6 |
| Robotron 2084 (1991) (Williams) | 20.1 | 366 |
| Rygar - Legendary Warrior (1990) | 20.1 | 20 |
| S.T.U.N. Runner (1991) | 20.1 | 121 |
| Scrapyard Dog (1991) | 20.1 | 147 |
| Shadow of the Beast (1992) | 20.1 | 122 |
| Shanghai (1990) [o1] | 20.1 | 45 |
| Shanghai (1990) | 20.1 | 45 |
| Steel Talons (1991) | 20.1 | 37 |
| Super Asteroids & Missile Command (1995) [o1] | 20.1 | 182 |
| Super Asteroids & Missile Command (1995) | 20.1 | 182 |
| Super Off-Road (1996) (Telegames) | 21.8 | 90 |
| Super Skweek (1991) | 20.1 | 101 |
| Switchblade II (1992) | 17.8 | 104 |
| T-Tris (1996) by Bastian Schick [a1] | 16.0 | 630 |
| T-Tris (1996) by Bastian Schick | 16.0 | 626 |
| Todd's Adventure in Slime World (1990) [o1] | 20.1 | 187 |
| Todd's Adventure in Slime World (1990) | 20.1 | 187 |
| Toki (1990) | 20.1 | 184 |
| Tournament Cyberball 2072 (1991) | 20.1 | 350 |
| Turbo Sub (1991) [a1] | 20.1 | 115 |
| Turbo Sub (1991) | 20.1 | 115 |
| Viking Child (1991) | 20.3 | 380 |
| Warbirds (1990) [o1] | 20.1 | 688 |
| Warbirds (1990) | 20.1 | 688 |
| World Class Soccer (1992) | 20.1 | 46 |
| Xenophobe (1990) [a1] | 20.1 | 45 |
| Xenophobe (1990) [a2] | 20.1 | 45 |
| Xenophobe (1990) [a3] | 20.1 | 45 |
| Xenophobe (1990) | 20.1 | 45 |
| Xybots (1991) | 20.1 | 171 |
| Zarlor Mercenary (1990) [o1] | 20.1 | 174 |
| Zarlor Mercenary (1990) | 20.1 | 174 |

</details>

<details>
<summary><strong>Atari 2600 · 15 arquivos com imagem</strong></summary>

| Arquivo | Duração (s) | Mudanças de imagem |
|---|---:|---:|
| 2 in 1 - Chess, Othello (Atari) (Prototype) | 20.0 | 174 |
| Assault (1983) (Bomb - Onbase) (CA281) (PAL) ~ | 24.0 | 1182 |
| Beany Bopper (1982) (20th Century Fox Video Games - Sirius Software, Grady Ward) (11002) ~ | 20.0 | 1195 |
| Boxen (AKA Boxing) (Videospielkassette - Ariola) (PGP234) (PAL) | 24.0 | 2 |
| Challenge of.... Nexar, The (Unknown) | 20.0 | 1066 |
| Cosmic Ark (Reaction) (1982) (Imagic, Rob Fulop) (720104-2A, IA3204P, EIX-008-04I) (PAL) [selectable starfield] | 24.0 | 963 |
| Defender (Hack) (Unknown) | 20.0 | 1041 |
| Dragonfire (Cheese) (1982) (Imagic, Bob Smith) (720020-2A, IA3611P) (PAL) | 24.0 | 926 |
| Escape from the Mindmaster (Labyrinth) (4 of 4) (1982) (Starpath Corporation, Dennis Caswell) (5) (AR-4200) (PAL) | 24.0 | 2 |
| Flippern (AKA Video Pinball) (Double-Game Package) (1983) (Otto Versand) (781698) (PAL) | 24.0 | 3 |
| Gangster Alley - Gangster Ruine (1982) (Spectravision - Spectravideo - Quelle) (SA-201 - 412.783 3) (PAL) | 24.0 | 450 |
| Halloween (1983) (Wizard Video Games - VSS - MicroGraphicImage, Robert Barber, Tim Martin) (007) (Prototype) | 20.0 | 1 |
| James Bond 007 (James Bond Agent 007) (12-08-1983) (Parker Brothers - On-Time Software, Joe Gaucher, Dan Kurczewski, Louis Marbel, Kathy Von) (PB5110) (Prototype) | 20.0 | 1 |
| King Kong (Unknown) | 20.0 | 2 |
| Malagai (1983) (Answer Software Corporation - TY Associates, Mike Wentz) (ASC1001) ~ | 20.0 | 1057 |

</details>

No Atari 2600, **2 in 1 – Chess, Othello** e **Boxen** ficaram sem imagem na amostra de seis segundos e exibiram vídeo no teste estendido.

Cartuchos de Atari 2600 com mapeadores como DPC, DPC+, CV, AR ou UA ainda podem apresentar falhas.

## Features (current build)

- Qt desktop UI with game library (list and cover views).
- Drag-and-drop ROM loading and command-line ROM argument.
- Cover art: local image selection (right-click cover) and optional online matching from libretro-thumbnails (opt-in in View menu).
- Per-system tabs: Jaguar, Lynx, Atari 2600, Jaguar CD.
- Pause/resume, reset, stop, fullscreen, screenshot capture.
- Diagnostics window and frame stepping (Ctrl+D).
- Preferences for folders, video, audio output/device, Lynx BIOS, TV region, and input mappings.
- Independent keyboard and gamepad mappings.
- Lynx save/load state (F5 save, F9 load). Jaguar and Atari 2600 state serialization is not implemented yet.
- SDL2 audio/input.

## Supported formats

| System | Extensions |
|---|---|
| Atari 2600 | `.a26`, `.bin`, `.rom` |
| Atari Lynx | `.lnx`, `.lyx`, `.o` (and `.bin`/`.rom` when Lynx header/content is detected) |
| Atari Jaguar | `.jag`, `.j64`, `.abs`, `.cof`, `.rom`, `.bin` |
| Jaguar CD | `.cue` with raw 2352-byte BIN tracks |

## Default controls

| Action | Keyboard | Gamepad |
|---|---|---|
| Directions | Arrow keys | D-pad / Left stick |
| 2600 Fire / A | Z / Space (2600 fire) | A / South |
| B | X | B / East |
| C (Jaguar) | C | X / West |
| L / Option 1 | A | LB |
| R / Option 2 | S | RB |
| Pause / Start | Enter | Start |
| Option / Select (console-specific) | Backspace / Tab | Back |
| Jaguar keypad | 0-9, `-`, `=` | D-pad/buttons as mapped |
| Open ROM | Ctrl+O | - |
| Preferences | Ctrl+, | - |
| Stop | F6 | - |
| Pause/Resume | F7 | - |
| Reload | F8 | - |
| Lynx Save State | F5 | - |
| Lynx Load State | F9 | - |
| Fullscreen | F11 | - |
| Screenshot | F12 | - |
| Diagnostics | Ctrl+D | - |

All bindings can be remapped in Settings.

## Running (Windows)

1. Build from source (instructions below) or use a local release package.
2. Place required runtime DLLs next to `irisemulator.exe` (Qt/SDL2), or run from a deployed folder.
3. Run `irisemulator.exe`.
4. Add ROM folders in Settings and open a game.

Notes:
- Atari Lynx BIOS: place `lynxboot.img` in `BIOS/lynxboot/lynxboot.img` or select it in Settings.
- ROMs and BIOS files are not provided by this project.

## Build from source (Windows x64)

Requirements:
- Visual Studio 2022 (C++ Desktop + Windows SDK)
- CMake 3.18+
- Qt 6.5+ (Widgets, Network, OpenGLWidgets) for MSVC x64
- SDL2 development package (MSVC)

The project expects SDL2 at `build/deps/SDL2-2.30.9/cmake` by default and looks for Qt under `build/deps/Qt/6.8.3/msvc2022_64` (or your `CMAKE_PREFIX_PATH`). Gearlynx is fetched automatically by CMake when missing; for offline builds pass `-DGEARLYNX_ROOT=path/to/Gearlynx`.

```powershell
cmake -S . -B build/desktop -G "Visual Studio 17 2022" -A x64 -DSDL2_DIR="$PWD/build/deps/SDL2-2.30.9/cmake"
cmake --build build/desktop --config Release
ctest --test-dir build/desktop -C Release --output-on-failure
cmake --install build/desktop --config Release --prefix "$PWD/out/IrisQt"
./out/IrisQt/irisemulator.exe
```

### Display and game checks

OpenGL is the default presentation path for [RTSS monitoring](docs/RivaTuner.md). Select software video in settings and restart, or set `IRIS_SOFTWARE_VIDEO=1` before launching.

Recent checks with automatic blitter selection reached combat in Fight for Life, the second puzzle in Flip Out! and ball launch on the Ruiner table in Ruiner Pinball. These are short gameplay checks. The Tower table and longer sessions still need verification.

### Jaguar boot and discs

In Settings → Consoles, choose an integrated Jaguar BIOS (M or K), a 128 KiB boot ROM, or direct startup. The BIOS runs before a clean cartridge reset at the entry address, with a 35-second timeout. RAM programs and headerless dumps launch directly. CPU and GPU scaling is optional and can affect games that rely on instruction timing.

The native CD reader supports raw 2352-byte BIN tracks next to a CUE sheet. It implements a subset of the [CD BIOS service table](https://asterick.github.io/jag-docs/cdrom/bios-api.html). The reader clocks 32-bit pairs at 44.1 or 88.2 kHz. It offers direct stereo playback, a Jerry SSI path for custom DSP code, and high-level buffer transfers. These have only been tested with synthetic data. Full drive control, compressed images and commercial compatibility are unfinished.

## Tests

The test executable is `iris_tests`:

```powershell
# from build output directory
./iris_tests.exe clock
./iris_tests.exe riot
./iris_tests.exe jaguar
```

Local ROM probes (manual, requires your own legally obtained files):

```powershell
$env:SDL_AUDIODRIVER = "dummy"
./iris_tests.exe lynx "path/to/game.lnx" 180
./iris_tests.exe 2600 "path/to/game.a26" 180
./iris_tests.exe j64-timed "path/to/game.jag" 1200
```

## Project layout

- `src/core/` - emulator cores (2600, Lynx integration, Jaguar integration)
- `src/ui/` - Qt desktop UI
- `src/input/` - SDL input handling
- `third_party/` - third-party core/source dependencies
- `data/` - app data (e.g. ROM folder list)
- `tests/` - automated/manual test harnesses

## Credits

- **Gorigamia** - lead development
- **Aleister93MarkV** - co-development / testing

### Third-party components

- [Gearlynx](https://github.com/drhelius/Gearlynx) by Ignacio Sanchez (drhelius) - Lynx core (GPL-3.0)
- Virtual Jaguar / Virtual Jaguar RX code used by the Jaguar integration (GPL-3.0; see upstream licenses)
- Qt 6 Widgets - UI
- SDL2 - audio/input
- The SHA-1 and title index in src/resources/game_catalog.tsv comes from [No-Intro metadata](https://github.com/libretro/libretro-database/tree/master/metadat/no-intro) for Jaguar, Lynx and Atari 2600.
- libretro-thumbnails metadata/filenames used for optional cover matching

## License

Iris Emulator is licensed under the **GNU General Public License v3.0**. See [LICENSE](LICENSE).

ROMs and BIOS files are not distributed with this repository.

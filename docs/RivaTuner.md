# Monitoramento com RivaTuner Statistics Server

1. Inicie o RTSS e o MSI Afterburner antes do Íris.
2. Em Configurações → Vídeo, use OpenGL • RivaTuner (RTSS), o padrão. Reinicie o Íris se mudar a saída.
3. Abra uma ROM. Se o painel não aparecer, adicione irisemulator.exe ao RTSS, habilite a exibição do OSD e use o nível de detecção Low. Confira a tecla de alternância do OSD no Afterburner.
4. No Afterburner, marque os sensores desejados na aba de monitoramento e habilite a exibição na tela para cada um. A disponibilidade depende do hardware.

FPS e tempo por quadro no RTSS medem a apresentação da janela. O valor em Hz do Íris indica os passos de emulação por segundo. Um jogo pode repetir a mesma imagem em vários passos. Para medir, mantenha a partida em foco e feche os menus. Deixe o limitador do RTSS em zero para evitar um segundo controle de velocidade.

A potência em watts da CPU e da GPU inclui outras atividades da máquina. A leitura de RAM por processo permite separar a memória do aplicativo.

Se o driver gráfico apresentar problemas, selecione Software • Qt e reinicie. Também é possível iniciar com a variável de ambiente IRIS_SOFTWARE_VIDEO=1 para recuperar o acesso às configurações. O modo software dispensa a apresentação OpenGL.

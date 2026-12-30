# Moonlight Qt 6.2.0 com microfone • teste Windows x64

## Comparação de 30/12/2026

Branch local `nonary-mic` em `C:\Utilitarios\moonlight-qt-nonary`. A base
`improvements` ficou em `fc24cd0c79a9c96b64e8790fc19f1dba2c907827`.
Código do pacote em `fd4053c97780981ccfd87aed310df53b7debc957`.
Comparei [Nonary Qt](https://github.com/Nonary/moonlight-qt/tree/064249bf8bb475c8580bc913a34aefb62ea8b811)
e [Nonary common-c](https://github.com/Nonary/moonlight-common-c/tree/f0de13cb6e6b7ac5b81c91ad4f9107398e86a024)
em diretórios separados. Mantive o common-c local em `ad19b37b32df59d6cf06e3e2f9fd02d1d037e5ec`.

| Etapa | Antes | Depois |
|---|---|---|
| Microfone · 9c0c27fd | O teste tinha uma cópia da regra de ativação. | Sessão e teste usam a mesma função. O transporte simulado verifica a sequência desde zero, tamanho, mono e 960 amostras a 48 kHz. A captura simulada cobre erro ao abrir, reinício e silêncio do transporte após parar. |
| Diagnóstico · 84f4fbde | Descartes do cliente apareciam como jitter da rede. O tempo do decoder incluía a fila. | Ctrl+Alt+Shift+S mostra lacunas estimadas na entrada, descartes do cliente, espera até a submissão ao FFmpeg, tempo até a saída e fila de apresentação. A nota de cadência usa RTP de 90 kHz por até 20 s. Sem evidência suficiente aparece N/A. |
| Prioridades · a0c80662 | DwmEnableMMCSS e prioridade SDL. | MMCSS Playback nas threads de vídeo do Windows, com liberação ao sair e alternativa SDL. Prioridades de áudio intactas. |
| Pacote · 870f369a | O script retornava sucesso quando Compress-Archive falhava nesta máquina. | Compactação pela biblioteca do .NET e erro propagado. Nenhuma política do sistema alterada. |
| Perfis · 8d104eea | Vídeo global e linha de comando. | Adaptação de 4aa59cf1. Abra o menu de contexto do jogo e selecione **Vídeo por jogo**. Campos vazios herdam a configuração global a cada lançamento. Resolução, FPS, bitrate e HDR isolados por UUID e ID. O bitrate vai de 500 a 150000 kbps ou até 500000 com desbloqueio. A CLI usa suas próprias preferências. |
| Tela · fd4053c9 | A verificação de frequência dependia da mudança de índice. | Eventos de tamanho ou tela também conferem a frequência no mesmo monitor. A janela minimizada no Windows não dispara essa recriação. O ciclo do microfone permanece na sessão. |

## Compatibilidade e adiamentos

- A captura começa depois do sucesso de LiStartConnection se `streammic` estiver ativo e o host anunciar 0x0100. O padrão continua desligado. A seleção usa `miccapturedevice`. Falha ao abrir mantém o jogo. A parada e a liberação precedem LiStopConnection. O emissor, Opus VOIP a 48 kbit/s, SDP e transporte não mudaram.
- O common-c do Nonary não oferece LiSendMicAudioFrame. A sondagem de relógio ocuparia 0x5510 e a vibração PCM usaria 0x04, ambos reservados aqui para a voz. Exigem negociação compatível no host e testes de retrocompatibilidade. Métricas de relógio remoto ficam pendentes.
- A seção 3, a 9.1 e a 10 de [architecture.md](https://github.com/Nonary/moonlight-qt/blob/064249bf8bb475c8580bc913a34aefb62ea8b811/architecture.md) distinguem preferência VRR, apresentação efetiva e frequência fixa. A cadência RTP mede a fonte. Ela não demonstra entrega física na tela. 26e7a442 depende do controlador VRR, da fila adaptativa e de feedback da apresentação para posicionar quadros em ciclos fixos. 8eca4da1 depende do apresentador Composition ausente nesta base. Mantive a apresentação atual, V-Sync e frame pacing.
- D3D11 já sincroniza os dispositivos de decodificação e renderização no desenho. Antecipar o sinal para cada saída requer transportar o valor da cerca com o quadro pela fila e validar descarte, reutilização de textura e resets na GPU. Adiado até validar o caminho atual. FSR Frame Smoothing requer apresentação agendada, VRR e medição do custo de latência. PyroWave exige oferta compatível do host.
- O áudio SDL já limita a fila em 50 ms e trata erro de enfileiramento. A comparação de h264bitstream foi idêntica e 6fc7e816 e c8b3e891 são ancestrais da base. Em FFmpeg, o ajuste SPS equivalente em release conserva verificações locais de debug. Mantidos nitidez D3D11, escala de alta qualidade e debanding Vulkan e intra refresh.

## Evidência e retorno

- Compilação limpa com `scripts\build-moonlight-mic-win.bat`, Qt 6.12.1, MSVC x64. O ZIP contém 286 arquivos, incluindo 73 DLLs. Comparação byte a byte aprovada. Na cópia extraída, `Moonlight.exe --version` imprimiu Moonlight 6.2.0 e saiu com código zero.
- Em diretórios de build separados, use qmake com CONFIG+=release e nmake release para `tests/moonlight-mic-tests.pro`, `tests/profiles.pro` e `tests/vrr/incomingtiming.pro`. Use SDL_AUDIODRIVER=dummy para microfone. QtTest teve 6 + 6 + 5 + 3 resultados aprovados incluindo inicialização e limpeza, sem falhas ou testes ignorados. Perfis incluem salvamento e recarga do microfone por StreamingPreferences. Cadência aprovada também com g++ C++17 em Linux.
- Verificações isoladas locais adicionais cobriram a janela Qt em português, salvar e reabrir, FPS inválido, cancelamento, formatação dos mesmos dados simulados nas duas versões e aceitação das prioridades MMCSS NORMAL e HIGH. Não há ganho de desempenho medido. Relatório local em `build\Antes-e-depois.pdf` e `build\Antes-e-depois.html`.
- Teste em `C:\Utilitarios\moonlight-qt-nonary\build\deploy-x64-release\Moonlight.exe`. Para uso continuado, extraia o ZIP em outra pasta própria antes de executar, pois o script recria deploy-x64-release. Abra a partir da pasta com portable.dat. Sem cópia de chaves ou preferências privadas. Pode ser preciso parear novamente.
- Para voltar, feche o teste e abra `C:\Utilitarios\moonlight-qt\build\MoonlightMicPortable-x64-6.2.0\Moonlight.exe`. Sem publicação, troca de instalação ou mudança no host.

| SHA-256 | Executável | ZIP |
|---|---|---|
| Original | `76012e7de6f0a2037f143bd6b456c542331a57be74779209536362c8961fd61f` | `868a2afa838f72d02f9b35d4b067b9196fcc82437aaca239c211b27a67befac5` |
| Teste | `dc4965faceaa8592dcf94fcc0caace132c8537431c5975b5c047d1cb6ee1db78` | `dce812715be8383988a6bd05a7ee6eeb4bf8cbef3709223fb68d05b5ddeef3f3` |

## Pendente de sessão real

1. Comparar a mesma cena, monitor, codec, resolução, FPS e bitrate em ambas as versões. Repetir sob carga com voz, D3D11 e Vulkan, V-Sync e frame pacing ligados e desligados, frequência fixa e VRR disponível. Somar espera e decodificação na nova versão para comparar com o valor antigo. Registrar FPS, descartes e fila.
2. Verificar pareamento, som do jogo e recepção de fala no aplicativo do host com microfone padrão e selecionado. Reconectar com a opção desligada e testar host sem suporte. Confirmar jogo funcional sem captura nem envio nos dois casos negativos.
3. Repetir com dispositivo indisponível e reconexões. Trocar monitor, frequência e saída de áudio durante a sessão. Verificar voz contínua sem duplicação e encerramento sem captura residual, travamento ou perda de pareamento.

# Red Ball 360 Definitive Edition

Um launcher para Xbox 360 (homebrew, `.xex`) com os jogos Red Ball em sequência:

| # | Jogo | Situação |
|---|------|----------|
| 1 | Red Ball – Mundo 1 (12 fases + 5 bônus) e Mundo 2 (16 fases) | **jogável** |
| 2 | Red Ball 2 (20 fases + 5 bônus) | **jogável** |
| 3 | Red Ball 3 (20 fases) | **jogável** |
| 4 | Red Ball 4 – Volumes 1 e 2 (15 fases cada); Volumes 3 a 5 | **jogável** (Volumes 1 e 2); demais EM BREVE |

No card do Red Ball 1, **(Y)** troca entre o Mundo 1 e o Mundo 2; no do Red Ball 4, **(Y)** passa para o próximo
volume. Cada mundo/volume abre quando o anterior é terminado.

Ao terminar um jogo aparece **"<jogo> completo!"** e uma contagem regressiva de 10 segundos para o próximo da lista
(A começa na hora, B volta ao launcher). Enquanto o próximo ainda estiver "em breve", a contagem termina com o aviso
"chega em breve!" e o launcher volta com o card dele selecionado.

## Novidades desta versão

- **Red Ball 2 completo:** as 20 fases e as 5 fases bônus da Tournament Edition, com todas as mecânicas (plataformas
  que andam, caem, somem e aparecem, água e líquido tóxico, roldanas, engrenagens, botões, o canhão e a tocha, o
  guindaste, a fase escura, o golfe e a porta com código), estrelas, checkpoints, pontuação, relógio, as 4 músicas
  originais e os quadrinhos da história (com legenda em português e espanhol). Depois da fase 20 vêm as 5 fases
  bônus, com a coroa na bola.
- **Seletor de fases com cadeados:** em todos os jogos, o (Y) Escolher fase aparece desde o início. As fases já
  alcançadas ficam livres para ir e voltar; as que ainda não foram passadas mostram um cadeado. As fases bônus
  ficam numa fileira separada (B1 a B5). O card de cada jogo mostra quantas fases e fases bônus ele tem.
- **Red Ball 2:** o seletor é o do jogo original: o mapa com o caminho pontilhado e os botões redondos (amarelo:
  liberada, cinza com cadeado: bloqueada, laranja: selecionada), a bandeira na próxima fase e a coroa quando as 20
  estão vencidas. As fases bônus ficam numa coluna na margem esquerda. LB/RB andam pelo caminho.
- **Red Ball 1:** as fases 13 a 17 aparecem como as 5 fases bônus, como no menu do jogo original.
- **Red Ball 1 – física nova da bola (Mundos 1 e 2):** a bola vermelha pula e cai como no Red Ball 1 de celular
  (Unity), com o pulo do `RedBallController` original (impulso, espera entre pulos e detecção de chão por 7 raios), a
  gravidade dele (9,81) e o material da bola (atrito 1, sem quique). A velocidade ao rolar e o controle no ar ficam
  num meio-termo entre o celular (rápido demais) e o Red Ball 1 em Flash (lento demais):

  | | Celular | Flash | **Este port** |
  |---|---|---|---|
  | Velocidade máxima no chão | 3,5 | 3,05 | **3,3** |
  | Aceleração no chão | 25 /s² | 9 /s² | **17,5 /s²** |
  | Controle no ar | 0,25 até 2 | 0,09 até 1,5 | **0,18 até 1,8** |

  (em unidades do Unity: a bola tem raio 0,208). Em cima de algo que se move (plataformas móveis, gangorras, bolas
  rolando, como a bola de ferro gigante da fase 15 do Mundo 2) o limite de velocidade conta a partir dessa
  superfície, então a bola acompanha e consegue se equilibrar. As fases do Mundo 1 do celular são as mesmas do
  Flash, na escala da bola (10,5 px = 0,208 unidade), e é nessa escala que a física roda nos dois mundos
  (`src/rb1/mobile_ball.h`).
- **Red Ball 1 – Mundo 2:** as 16 fases do segundo mundo da versão Unity (celular) do Red Ball 1, jogadas com a
  mesma bola e a mesma física do Mundo 1 deste port. Depois de zerar o Mundo 1, aperte (Y) no card do Red Ball no
  launcher para trocar entre Mundo 1 e Mundo 2 (o card mostra o mundo escolhido; antes de zerar o Mundo 1 o (Y)
  avisa que ele ainda está bloqueado). O Mundo 2 tem save, seletor de fases e títulos traduzidos, a
  câmera do Mundo 1 (mesmo zoom e mesmo acompanhamento suave) e as imagens do Mundo 1 em tudo que é igual nos dois
  (bola, bandeiras, checkpoints, espinhos, plataformas repetidas); o que é novo do Mundo 2 usa a textura dele.
- **Red Ball 1 – Mundo 2, correções:**
  - fase 6: os trampolins ficam onde o Unity os coloca e lançam a bola até a altura original (não há mais softlock
    na diagonal);
  - fases 7, 8 e 9: as cordas que seguram a plataforma, a bola e as bolas de madeira aparecem de novo;
  - fase 7: os espinhos das bolas giram junto com elas;
  - fase 11: a serra que anda sobre a plataforma móvel não para mais depois do primeiro ciclo, e as serras que
    rolam voltam ao começo do caminho;
  - fase 15: a bola consegue ficar em cima da bola de ferro gigante até a bandeira;
  - motores das dobradiças giram para o mesmo lado do Unity, e plataformas que mantêm o ângulo não tombam com a bola.
- **Red Ball 3 completo:** as 20 fases da Tournament Edition com todas as mecânicas (helicóptero, molas,
  plataformas de mão única e que quebram, ímã, serras, água), os quadrinhos do começo e do fim, o seletor de fases
  próprio e a luta contra o chefe na fase 20, com as barras de vida.
- **Red Ball 3 – correções:**
  - os dentes da bola vermelha e da bola rosa são brancos (no jogo, nos quadrinhos, no título e no card do launcher);
  - o rostinho da Red Ball na barra de vida da luta usa um sprite novo, com o sorriso e os dentes brancos;
  - na fase 20, depois de derrotar o chefe, a gaiola da namorada não fica mais presa no alçapão;
  - na pausa, as serras e a plataforma de saída da namorada não aparecem mais através do chão (o jogo é escurecido
    inteiro, em vez de cada peça ficar meio transparente); elas continuam aparecendo quando o chefe é derrotado.
- **Red Ball 4 – Volume 1:** as 15 fases do jogo em Flash (Tournament Edition), portadas do ActionScript com a
  arte e os sons do SWF: a física do original (Box2DFlash 2.1a, aqui Box2D 2.1 com a junta de corda), as fases
  seguidas sem parada (a bola entra na próxima com a mesma velocidade), checkpoints com bandeira, estrelas, água com
  flutuação, cordas, pontes, engrenagens, as caixas (a que rola e a de capacete, que fica brava ao ver a bola) e o
  chefe da fase 15 com as três etapas (corrida, caixas e pulos). Corações da bola e do chefe, pontuação com a melhor
  de cada fase, as 16 conquistas com a faixa do jogo e as três músicas que se revezam (a do chefe na fase 15).
  A animação de abertura abre o jogo novo e a animação final vem depois do chefe, com as músicas delas (B pula).
  O card do launcher usa a arte do menu do jogo (o logo, a bola, o quadrado preto e o cenário) e o seletor de fases é
  o do próprio jogo (SelectLevel): botões vermelhos numerados, a medalha de ouro, prata ou bronze de cada fase pela
  melhor pontuação, as fases ainda fechadas em cinza com cadeado.
  Os cinco volumes ficam num card só: (Y) troca de volume, e cada um abre ao terminar o anterior (os Volumes 3 a 5
  ainda estão "em breve"). Ao terminar um volume, a contagem leva ao próximo.
- **Red Ball 4 – Volume 2:** as 15 fases do Volume 2 em Flash (Tournament Edition), portadas do ActionScript do
  mesmo jeito, com as peças novas dele: troncos com bordas que a bola atravessa por baixo e pisa por cima, botões
  (que voltam ao soltar) e interruptores (que ficam apertados), portas e plataformas deslizantes ligadas a eles, com
  a luz piscando cada vez mais rápido antes de fechar, serras que rolam no trilho e cortam toras, a caixa ninja que
  pula sem parar e devolve o chute, e o chefe da fase 15 com as etapas dele (serras dos lados, caixas ninja caindo do
  céu e pulos que tremem a tela). As 16 conquistas do Volume 2, a música dele, as animações de abertura e final com
  as músicas delas e o seletor de fases do próprio jogo (o cenário da floresta, botões vermelhos, medalhas, cadeados).
  Save próprio (`rb4v2`), que abre o Volume 3 quando ele existir.
- **Tela de abertura** com o autor do port, BimaaDev.
- **Memória:** só os gráficos do jogo em uso ficam carregados; a música do Red Ball 2 é lida do disco aos poucos.
- **Saves por conta (gamertag):** cada jogador tem o próprio progresso. Ao entrar no launcher, ele vê se o controle
  usado já tem uma conta conectada e, se tiver, carrega essa conta sozinho ("Olá, <gamertag>!"). Só quando o controle
  não tem conta é que a tela de login do próprio Xbox 360 abre, ao entrar num jogo.
- **3 idiomas:** português (Brasil), inglês e espanhol, no launcher e no jogo (inclusive os textos dentro das fases).
- **Menu de configurações** no launcher e na pausa do jogo: volume da música e dos efeitos sonoros separados, idioma,
  pular apontando para cima e botão de pular.
- O atalho (Y) que desligava o som saiu: o volume agora fica nas configurações.
- **Sons no launcher:** música ambiente calma e efeitos no estilo do painel do Xbox 360 (mover, confirmar, voltar,
  abrir menu, começar o jogo, contagem). Seguem os volumes de música e de efeitos das configurações.
- **Fase 17:** a bola não fica mais "flutuando" nas quinas das estrelas da coroa.

## Rodar no Xbox 360 (RGH/JTAG)

Copie a pasta `release/RedBall360/` inteira (`default.xex` + `data/`) para o console (HDD ou USB) e abra
`default.xex` pelo seu dashboard/explorador. O progresso fica salvo por conta (gamertag): a conta já conectada no controle usado no launcher é carregada sozinha (sem ela, ao entrar num jogo, abre a tela de login do próprio Xbox), e o save fica no conteúdo dessa conta no HD (aparece em Armazenamento como "Red Ball 360 - progresso"). Um save antigo da pasta `saves/` é copiado para a primeira conta escolhida que ainda não tem save.

| Controle | No launcher | No jogo |
|---|---|---|
| Direcional / analógico | escolher o jogo | mover a bola (cima também pula, se ligado nas configurações; no Red Ball 2, baixo freia) |
| A | jogar / continuar | pular (o botão de pular pode ser trocado nas configurações); nos quadrinhos, virar a página |
| X | configurações (no aviso de continuar: novo jogo) | reiniciar a fase (do último checkpoint) |
| Y | no card do Red Ball: trocar entre Mundo 1 e Mundo 2 (depois de zerar o Mundo 1); no aviso de continuar: escolher fase (as não alcançadas ficam com cadeado) | – |
| START | jogar | pausa (continuar, reiniciar, configurações, sair) |
| BACK / B | voltar | sair para o launcher (pede confirmação) |

As **configurações** (X no launcher, ou Configurações na pausa do jogo) têm: idioma (português, inglês ou espanhol),
volume da música, volume dos efeitos sonoros, pular apontando para cima (liga/desliga) e o botão de pular (A, B, Y, LB
ou RB). Elas ficam salvas e valem para o launcher e para o jogo.

O relógio de speedrun da Tournament Edition foi mantido nos dois jogos; no Red Ball 1, zerar as 17 fases numa só
corrida guarda o melhor tempo. No Red Ball 2 a pontuação segue a original: +100 por estrela, −100 por morte ou
reinício.

## Rodar no PC (para testar)

Precisa de CMake e SDL3.

```
cmake -S . -B build/pc -DCMAKE_PREFIX_PATH=/caminho/do/SDL3
cmake --build build/pc -j
build/pc/redball360 --data data
```

Teclado: setas/WASD movem, Espaço/Z pula, R reinicia, M = Y, Enter pausa, Esc sai, F11 tela cheia. Controles USB
funcionam como no Xbox.

Modo de teste sem janela, com roteiro de teclas e screenshots (usado no desenvolvimento):

```
build/pc/redball360 --data data --script roteiro.txt [--dev]
```

Cada linha do roteiro é `tick comando argumento`: `down RIGHT`, `up RIGHT`, `tap A`, `shot saida.png`, `quit`. Com
`--dev`, RB pula a fase atual; no Red Ball 2, `RB_LEVEL=n` começa direto na fase n e `RB_NO_COMICS=1` pula os
quadrinhos; `RB_NO_SPLASH=1` pula a abertura.

## Compilar o `.xex`

Usa o [xsdk](https://github.com/xenosworks/xsdk): toolchain `powerpc-xsdk-elf` (GCC 15) instalada em `~/xsdk-gcc`
pelo `tools/toolchain/build.sh` do xsdk, `make` no xsdk para a `libxsdk.a`, e `glslang` no PATH para os shaders.

```
XSDK=/caminho/do/xsdk tools/xbox/package.sh
```

Isso gera `build/xbox/redball360.xex` e monta `release/RedBall360/` (o `.xex` como `default.xex` mais `data/`).

## Como funciona

- `src/engine/` – motor portátil em C++: uma árvore de display que imita a do Flash (MovieClips, matrizes, quadros,
  `hitTestObject`/`hitTestPoint`), mixer de áudio, fontes bitmap, e uma interface de renderização de quads com alfa
  pré-multiplicado.
- `third_party/box2d/` – Box2D 2.0 em C++, com o solver ajustado para o do Box2DFlash 2.0.1 que o jogo usa
  (`B2_FLASH_SOLVER` em `b2Settings.h`), então carros, trens e plataformas se comportam igual ao original.
- `src/rb1/` – Red Ball 1: `level.cpp` é a classe `Level` do jogo; `levels.cpp` são as 17 fases, convertidas do
  ActionScript 3 pelo `tools/as3conv/` e corrigidas à mão onde precisava; `rb1_game.cpp` é o `Game` (troca de fases,
  checkpoints, pausa, relógio). `w2_level.cpp` e `w2_game.cpp` são o Mundo 2: os scripts da versão Unity
  (LevelController, CheckPoint, plataformas, serras, pedras...) sobre o Box2D. `mobile_ball.h` é a bola dos dois
  mundos (o controle do `RedBallController` do celular).
- `src/rb2/` – Red Ball 2: `level.cpp` traz `Level`, `Player`, `GameObject`, os contatos e a flutuação na água;
  `levels.cpp` tem as 25 fases (os corpos, juntas e controladores vêm de `levels_gen.inc`, gerado do ActionScript
  pelo `tools/rb2/convert_levels.py`; a lógica própria de cada fase foi portada à mão); `fx.cpp` imita o Tweener e as
  partículas do jogo; `rb2_game.cpp` é o `Game` (fases, pontuação, pausa, quadrinhos, música, save).
- `src/rb3/` – Red Ball 3: `level.cpp` traz `Level`, a bola e os objetos do jogo (plataformas, molas, helicóptero,
  ímã, serras...); `levels.cpp` tem as 20 fases portadas do ActionScript, com a geometria em `level_geometry.inc`;
  `rb3_game.cpp` é o `Game` (fases, pontuação, pausa, quadrinhos, música, save). Usa o Box2D 2.1
  (`third_party/box2d21/`), com os contatos atualizados como no Box2DFlash 2.1a.
- `src/rb4/` – Red Ball 4: `scene.cpp` é um pequeno Unity (GameObjects, transformações, SpriteRenderer,
  Rigidbody2D/Collider2D/juntas sobre o Box2D 2.4 em `third_party/box2d24/`, PlayMaker FSM, sons por grupo);
  `behaviours.cpp`, `player.cpp`, `level.cpp` e `enemies.cpp` são os scripts do jogo portados do código
  decompilado (Il2CppDumper + Ghidra do `libil2cpp.so`); `rb4_game.cpp` é o módulo (um por volume: fases, pausa,
  HUD, save).
- `src/rb4f/` – Red Ball 4 Volumes 1 e 2 (Flash): `level.cpp` traz `Level`, a bola, as caixas, o chefe, a água, as
  estrelas e os buracos (o que muda no Volume 2 vem marcado por `VOLUME`); `objects2.cpp` tem as peças do Volume 2
  (botão, porta, plataforma, serra, caixa ninja, o chefe); `levels.cpp` e `levels2.cpp` têm as 15 fases de cada
  volume portadas do ActionScript (nomes ofuscados do SWF anotados); `rb4f_game.cpp` é o `Game` dos dois volumes
  (fases em sequência, reinício no checkpoint, HUD, conquistas, pausa, saves `rb4v1` e `rb4v2`).
- `src/launcher/` – o launcher, a ordem dos jogos e a contagem para o próximo.
- `platform/xbox/` – Xbox 360 com xsdk: shaders GLSL de sprite, quads em lotes na GPU, áudio por uma thread
  alimentadora, controles pelo XAM.
- `platform/pc/` – PC com SDL3.

### Assets

Os gráficos, sons e fases vêm do SWF original (`source/rb1/`), decompilado com o
[JPEXS Free Flash Decompiler](https://github.com/jindrapetrik/jpexs-decompiler):

```
python3 tools/assets/build_assets.py source/rb1/Red_Ball_-_Tournament_Edition.swf data/rb1 \
    --extra 723,774,803,685,686,766,681 --zoom 2 --jpexs /caminho/do/jpexs/dist
python3 tools/assets/make_font.py Kronika.ttf 44 data/common/ui DejaVuSans-Bold.ttf
python3 tools/assets/make_font.py DejaVuSansMono-Bold.ttf 34 data/common/mono
# textos das fases em português, inglês e espanhol (usa o swf.xml que o build_assets.py deixa em data/rb1/_work)
python3 tools/assets/level_texts.py data/rb1/_work/swf.xml data/rb1
python3 tools/launcher/make_launcher_art.py data/rb1 data/launcher
# música calma e efeitos sonoros do launcher (sintetizados, no estilo do painel do Xbox 360)
python3 tools/launcher/make_launcher_sounds.py data/launcher/sounds
```

O Mundo 2 do Red Ball 1 sai do APK da versão Unity (pasta `assets/bin/Data`): `tools/rb1w2/extract.py` (UnityPy e
TypeTreeGeneratorAPI) tira as cenas, prefabs, sprites e materiais para `source/rb1w2`, e `tools/rb1w2/convert.py
source/rb1w2 data/rb1w2` monta o atlas e as fases, na mesma escala do Mundo 1 (a bola com raio 0,208). O `convert.py` compara cada sprite com os símbolos
do Mundo 1 (`data/rb1`) e, quando o desenho é o mesmo, usa a imagem do Mundo 1; os sprites novos ficam com a textura
do Unity. Cada objeto sólido do cenário vira um corpo próprio no Box2D, para uma peça apoiada em outra não apagar a
borda de cima dela.

O Red Ball 2 sai do SWF dele (`source/rb2/`) com `tools/assets/build_rb2.sh` (as músicas ficam em mono para
tocar por streaming e as páginas dos quadrinhos numa resolução um pouco menor, para caber na memória).

O Red Ball 3 sai do SWF dele (`source/rb3/`) com `tools/assets/build_rb3.sh`, em três bibliotecas que o Xbox carrega
uma de cada vez: `data/rb3` (fases, fundo e objetos), `data/rb3_intro` e `data/rb3_end` (os quadrinhos). O mesmo
script gera o card, o seletor de fases e a abertura do launcher (`tools/launcher/make_rb3_*.py`, `make_splash.py`).
Duas variáveis de ambiente do renderizador (`tools/assets/Render.java`) corrigem a arte na hora de desenhar:
`RENDER_RECOLOR` troca uma cor de preenchimento de uma forma (os dentes vermelho-escuros viram brancos) e
`RENDER_BITMAP` troca uma imagem do SWF por um PNG do mesmo tamanho (o rosto da barra de vida, de
`source/rb3/hud_face_red.png`).

`build_assets.py` renderiza cada símbolo com o renderizador do JPEXS em 2x, empacota tudo em atlas de 2048x2048
(`atlasN.png`), grava a estrutura dos MovieClips em `scene.txt` e converte os sons para WAV 48 kHz.

O Volume 1 do Red Ball 4 sai do SWF em Flash (`source/rb4/`) com `tools/assets/build_rb4f.sh`: `data/rb4f` (o HUD
e os sons), uma biblioteca por fase (`data/rb4f_l01` a `data/rb4f_l15`), para o Xbox ter na memória só a fase em uso, e
as animações de abertura e final (`data/rb4f_intro`, `data/rb4f_end`). O Volume 2 sai do SWF dele com
`tools/assets/build_rb4f2.sh`, do mesmo jeito, em `data/rb4f2*`; o seletor de fases de cada volume sai de
`tools/launcher/make_rb4_select.py` e `make_rb4_select2.py`.

Os Volumes 3 a 5 do Red Ball 4 sairiam do APK Android (Unity 6, IL2CPP): `tools/rb4/convert.py` (UnityPy) lê as cenas `levelN`, os prefabs e
os dados do jogo e grava em `data/rb4/levelN/level.json` os GameObjects com seus componentes, um atlas por fase
(`atlasN.png` + `scene.txt`, as bordas de cada sprite estendidas em 1 pixel para o filtro não deixar emendas) e os sons
em WAV (as músicas em 32 kHz, tocadas por streaming). `data/rb4/common` tem a bola, o HUD e os dados compartilhados.

## Próximos jogos

Cada jogo é um `GameModule` (`src/engine/module.h`). Para liberar um volume do Red Ball 4: converter as fases dele
(`levelN` de 15·(V−1)+1 a 15·V) com `tools/rb4/convert.py`, portar os scripts novos que elas usam para `src/rb4/` e
aumentar `Rb4Game::kVolumesPorted` (`src/rb4/rb4_game.h`); o (Y) do card passa a abrir esse volume.

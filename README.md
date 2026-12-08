# Fazenda 3D

Fazenda 3D low poly em C++17 e OpenGL 3.3 Core, percorrida com WASD e mouse, onde o usuário interage com animais e explora o interior das construções. Projeto final da disciplina de Introdução à Computação Gráfica.

![Vista geral da fazenda de dia com sombras suaves e neblina](docs/fazenda-dia.jpg)

| Curral com animais animados e sombras (PCF 3×3) | Noite com lanterna Spotlight (`J` + `F`) |
| --- | --- |
| ![Curral com animais animados](docs/fazenda-curral.jpg) | ![Cena noturna com lanterna Spotlight](docs/fazenda-noite-lanterna.jpg) |

## Vídeo de demonstração

[![Vídeo de demonstração da fazenda (clique para abrir)](docs/fazenda-video-capa.jpg)](docs/fazenda-video.mp4)

O vídeo ([docs/fazenda-video.mp4](docs/fazenda-video.mp4), 1 min 22 s, 1280 × 720, com som) foi gravado direto do programa e mostra, em ordem:

| Tempo | O que aparece |
| --- | --- |
| 0:00 | Voo pela curva Catmull-Rom sobre as plantações, o curral, a casa, o celeiro e o moinho |
| 0:14 | Descida até o curral e entrada pela porteira, com os animais passeando (etapas 8 e 9) |
| 0:22 | Interação (E) com uma vaca e um porco: viram para a câmera, pulam (clipe Jump) e fazem o som |
| 0:35 | Caminhada até a casa; a porta abre girando na dobradiça, com som |
| 0:44 | Interior da casa: cama, tapete, mesa, cadeira e lampião com luz pontual |
| 0:53 | Saída da casa e pôr do sol: a luz fica laranja, as sombras se alongam e o céu escurece até a noite |
| 1:08 | Noite com a lanterna (Spotlight) iluminando os animais do curral |
| 1:16 | Chegada à casa, com o interior iluminado pelo lampião |

O projeto implementa as 9 etapas do plano original ([IMPLEMENTACAO.md](IMPLEMENTACAO.md)), incluindo a 9, que era opcional. Também tem recursos extras de Computação Gráfica: portas articuladas com interiores mobiliados e iluminados por Point Lights, sombras com Shadow Mapping e PCF, ciclo solar, lanterna Spotlight, neblina linear, passeio de câmera por curva Catmull-Rom e modo wireframe.

## Equipe

| Integrante | Responsabilidade principal |
| --- | --- |
| João Victor Freire | Base do projeto e etapas 1 a 7: build, janela, câmera, carregamento de modelos, cena por arquivo, céu, iluminação, colisão, interação e áudio; escolha e preparação dos assets |
| Ralf Ferreira | Etapas 8 e 9 (passeio e animação esquelética) e extras gráficos: sombras, ciclo solar, lanterna, neblina, curva Catmull-Rom, wireframe e otimizações de renderização |
| Vinicius Fernandes | Portas articuladas, interiores das construções (versões abertas, mobília e colisão oca) e luzes pontuais dos lampiões |

O detalhamento está em [O que cada integrante fez](#o-que-cada-integrante-fez) e em [Dificuldades e soluções](#dificuldades-e-soluções).

## Como rodar

### 1. Instalar as ferramentas

| Sistema | O que instalar |
| --- | --- |
| macOS | `xcode-select --install` e `brew install cmake` |
| Ubuntu/Debian | `sudo apt install build-essential cmake zlib1g-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev` |
| Windows | Visual Studio 2022 com a carga "Desenvolvimento para desktop com C++" (já traz o CMake) |

É preciso um compilador com C++17, CMake 3.16 ou mais novo e uma placa de vídeo com OpenGL 3.3. Python não é necessário: os arquivos do GLAD já estão gerados em `external/glad`.

### 2. Compilar

Na pasta do projeto:

```sh
cmake -S . -B build
cmake --build build -j
```

No Windows, para gerar a versão otimizada, use `cmake --build build --config Release -j` no segundo comando.

Na primeira vez, o CMake baixa as bibliotecas (cerca de 165 MB, quase tudo do Assimp) e compila tudo, o que leva alguns minutos. Depois disso, só o que mudou é recompilado.

### 3. Rodar

No macOS e no Linux:

```sh
./build/fazenda
```

No Windows, o executável fica em `build\Debug\fazenda.exe`, ou em `build\Release\fazenda.exe` na versão otimizada. O programa acha `shaders/` e `assets/` sozinho, de qualquer pasta.

No macOS, se a janela abrir atrás do terminal, clique nela para o jogo capturar o mouse.

### Controles

| Tecla | Ação |
| --- | --- |
| W A S D | Anda para frente, para a esquerda, para trás e para a direita |
| Shift | Corre (dobra a velocidade) |
| Mouse | Olha em volta |
| E | Interage com o animal na mira ou abre/fecha a porta da construção (Casa, Celeiro e Moinho) |
| J / K (segurar) | Abaixa o sol (pôr do sol e noite) / levanta o sol (volta ao dia) |
| F | Liga e desliga a lanterna presa à câmera |
| C | Liga e desliga o passeio de câmera pela curva (WASD também sai) |
| V | Liga e desliga o modo wireframe (só as arestas dos triângulos) |
| Esc | Fecha o programa |

O cursor fica escondido e preso na janela enquanto o programa roda. O título da janela mostra o FPS, os modos ligados (`[Tour]`, `[Lanterna]`, `[Wireframe]`) e, quando há um animal ou uma porta perto e na mira, o aviso `"E: interagir com <animal>"` ou `"E: abrir porta"` / `"E: fechar porta"`.

### Roteiro de teste

Ao abrir o programa, a câmera está no meio da fazenda olhando para a casa, o celeiro e o moinho. Para conferir cada parte:

1. **Janela e loop:** Esc fecha o programa.
2. **Câmera e chão:** WASD anda sobre a grama, Shift corre e o mouse gira a visão. Não dá para olhar além de quase reto para cima ou para baixo.
3. **Modelos:** construções, animais e plantas aparecem com as cores certas. Se algum arquivo faltar, aparece um cubo magenta e um aviso no console.
4. **Cena e céu:** o céu é uma foto 360°. Edite `assets/scene.txt` (por exemplo, mude o `x` do celeiro), salve e abra o programa de novo: a fazenda muda sem recompilar.
5. **Iluminação:** as faces voltadas para o sol (que fica no alto, à direita e às costas de quem começa o jogo) ficam mais claras que as do lado oposto. Dê a volta no celeiro para comparar a frente com os fundos.
6. **Colisão:** ande contra uma parede, uma cerca, uma árvore ou um animal. A câmera para e desliza ao longo do obstáculo. Na borda do terreno ela também para. Para entrar no curral, use a porteira aberta na frente dele.
7. **Interação:** chegue a até 3 unidades de um animal e mire nele. O título mostra "E: interagir com vaca" (ou porco, ovelha, cavalo, lhama). Aperte E: o animal vira para você, toca a animação de pulo (Jump) e faz o som. Durante a reação, novos E são ignorados.
8. **Passeio:** os animais ficam parados alguns segundos, escolhem um ponto a até 3 unidades da posição inicial e andam até ele. Os do curral nunca saem dele.
9. **Animação:** parados, os animais respiram e mexem a cabeça (Idle); andando, vaca e cavalo movem as pernas (Walk). Porco, ovelha e lhama não têm animação de andar no arquivo e passeiam com a Idle e um balanço feito em código. Duas ovelhas lado a lado não se mexem em sincronia: cada animal tem o seu tempo de animação.
10. **Sombras:** construções, cercas, árvores e animais projetam sombra no chão e uns nos outros. A borda da sombra é suave (PCF 3×3), e a sombra dos animais acompanha a animação.
11. **Ciclo do dia:** segure J e o sol desce: a luz fica laranja, as sombras se alongam, a neblina e o céu ficam alaranjados; abaixo do horizonte as sombras somem e o céu fica azul-escuro. Segure K para voltar ao dia.
12. **Lanterna e neblina:** à noite, aperte F: um cone de luz com borda suave sai da câmera e enfraquece com a distância. Olhando para a borda do terreno, os objetos distantes se misturam com a cor da neblina.
13. **Curva e wireframe:** C faz a câmera voar sobre a fazenda por uma curva Catmull-Rom fechada (uma volta a cada 32 s); C de novo ou WASD volta ao controle normal. V mostra as arestas dos triângulos.
14. **Portas e interiores:** aproxime-se da porta da Casa, do Celeiro (ala esquerda) ou do Moinho e aperte E: a porta gira suavemente em torno da dobradiça, com som, e libera a entrada. Lá dentro há piso próprio, mobília low poly encostada nas paredes e um lampião pendurado no teto com luz pontual quente (Point Light), visível de dia e à noite.

### Testes automáticos

A lógica que não depende de janela (colisão, escolha do animal da interação, passeio, separação dos animais, curva Catmull-Rom, ciclo do dia e animação esquelética) tem testes. Os testes de animação abrem os 5 FBX de verdade e conferem que a pose de repouso calculada com os ossos tem o mesmo tamanho, a mesma orientação e o mesmo apoio no chão que o modelo estático:

```sh
ctest --test-dir build --output-on-failure
```

### Opções da linha de comando

Úteis para testar e para tirar fotos da cena:

```sh
./build/fazenda --camera 0 45 32 -90 -50             # câmera em x y z, yaw e pitch (graus): vista de cima
./build/fazenda --scene outra_cena.txt                # usa outro arquivo de cena
./build/fazenda --sun -15 --spotlight                 # inicia à noite com a lanterna ligada
./build/fazenda --wireframe                           # inicia em modo wireframe
./build/fazenda --screenshot docs/captura.png         # salva o framebuffer em PNG e fecha
```

## Editar a fazenda

A fazenda é montada a partir de [assets/scene.txt](assets/scene.txt), um objeto por linha:

```text
# tipo   modelo                            x       y    z        rotY  escala  [abertura]
objeto   models/village/House_1_Open.obj  -6       0  -26         0     3
porta    models/village/House_1_Door.obj  -6.45    0  -23.5205    0     3       95
vaca     models/animals/Cow.fbx          -23       0  -13        30     0.0031
```

- `tipo`: `objeto` para o cenário estático, `porta` para portas articuladas na dobradiça (com ângulo de abertura opcional em graus, padrão `95`, e som `assets/sounds/porta.wav`) ou o nome do animal (`vaca`, `porco`, `ovelha`, `cavalo`, `lhama`), que aparece no aviso de interação e escolhe `assets/sounds/<tipo>.wav`.
- `modelo`: arquivo dentro de `assets/`. Cada arquivo é carregado uma única vez, mesmo que apareça em várias linhas.
- `x y z`: posição (1 unidade = 1 metro). O terreno vai de -50 a 50 em X e em Z; `y = 0` é o chão. A câmera começa em (0, 1,7, 0) olhando para -Z.
- `rotY`: giro em graus em torno do eixo vertical. Os animais olham para +Z com `rotY = 0`. `escala`: multiplica o tamanho do modelo; os FBX dos animais vêm em centímetros, por isso usam cerca de 0,003.

Basta salvar o arquivo e abrir o programa de novo. Linhas com erro são avisadas no console com o número da linha, e o console também mostra o tamanho de cada modelo carregado, o que ajuda a escolher a escala.

## O que foi feito

| Etapa | O que foi implementado | Responsável | Onde |
| --- | --- | --- | --- |
| 1 | CMake com dependências baixadas pelo FetchContent (versões e hashes fixos), janela GLFW com OpenGL 3.3 Core, loop com deltaTime e FPS no título | João Victor | `CMakeLists.txt`, `src/core/`, `src/main.cpp` |
| 2 | Shaders, câmera em primeira pessoa (WASD no plano XZ a 5 unidades/s, Shift dobra, pitch limitado a ±89°, altura 1,7) e chão de 100 × 100 com textura repetida | João Victor | `src/render/Shader`, `Texture`, `Mesh`, `src/scene/Camera`, `shaders/basic.*` |
| 3 | Leitura de glTF/FBX/OBJ com o Assimp: cor do material, cor por vértice e textura (embutida ou em arquivo); cubo magenta quando o arquivo falta | João Victor | `src/render/Model` |
| 4 | Cena lida de `assets/scene.txt`, com cache de modelos, e céu com uma foto 360° (HDRI) lida direto no shader | João Victor | `src/scene/Scene`, `Entity`, `src/render/Skybox`, `shaders/skybox.*` |
| 5 | Blinn-Phong com sol direcional, luz ambiente do céu e do chão e brilho especular fraco; texturas em sRGB e correção de gama | João Victor | `shaders/basic.frag`, `src/Config.h` |
| 6 | Colisão com círculos no plano XZ (vários por objeto comprido, sem frestas nas cercas; objetos com menos de 0,7 de altura não bloqueiam), em passos de até 0,1, e limite do terreno | João Victor | `src/scene/Collision`, `Entity`, `main.cpp` |
| 7 | Animais com nome, som e estado; E interage com o animal mais próximo a até 3 unidades e 30° da mira; o animal vira para a câmera, pula e toca o som com o miniaudio; aviso no título | João Victor | `src/scene/Animal`, `Interaction`, `src/audio/AudioSystem`, `src/core/Input` |
| 8 | Passeio autônomo: parado de 2 a 5 s (sorteado), depois anda a 1 unidade/s até um ponto sorteado num círculo de raio 3 em volta da posição inicial; a reação tem prioridade sobre o passeio; animais não se sobrepõem | Ralf | `src/scene/Wander`, `Animal`, `src/Config.h` |
| 9 | Animação esquelética com skinning na GPU: ossos, pesos (até 4 por vértice) e clipes lidos do FBX sem `PreTransformVertices`; quadros-chave interpolados (linear e slerp); cada animal tem o seu `Animator`; Idle parado, Walk andando (Idle para quem não tem Walk) e Jump uma vez na reação | Ralf | `src/anim/`, `src/render/SkinnedMesh`, `SkinnedModel`, `shaders/skinned.vert` |
| Extra | Sombras (Shadow Mapping + PCF 3×3), ciclo solar, lanterna Spotlight, neblina linear, passeio de câmera por curva Catmull-Rom, wireframe, desenho instanciado e opção `--screenshot` | Ralf | `src/render/ShadowMap`, `src/scene/DayCycle`, `Spline`, `shaders/shadow*`, `shaders/instanced.vert` |
| Extra | Portas articuladas na dobradiça, construções abertas com interior, mobília, colisão oca e Point Lights nos lampiões | Vinicius | `src/scene/Door`, `BuildingCollision.h`, `tools/`, `assets/models/interior/` |
| Extra | Opções `--scene` e `--camera`, testes automáticos (`ctest`) e correção de gama | João Victor | `src/main.cpp`, `tests/` |

## O que cada integrante fez

### João Victor Freire: base do projeto e etapas 1 a 7

- **Repositório e build:** CMake com todas as dependências (GLFW, GLAD, GLM, stb_image, Assimp e miniaudio) baixadas pelo FetchContent, com versões e hashes fixos, para todos compilarem a mesma coisa no macOS, no Linux e no Windows.
- **Janela, câmera e chão:** contexto OpenGL 3.3 Core, loop com deltaTime, câmera em primeira pessoa com mouse e WASD, shaders e chão com textura repetida.
- **Modelos e cena:** carregamento de modelos com o Assimp (cores de material, cores por vértice e texturas), cubo substituto para arquivos faltando, `assets/scene.txt` com cache de modelos e céu com foto 360°.
- **Iluminação:** Blinn-Phong com sol e luz ambiente do céu e do chão, texturas em sRGB e correção de gama.
- **Colisão:** objetos viram fileiras de círculos no chão, a câmera desliza ao longo deles e não sai do terreno.
- **Interação e áudio:** classe `Animal`, escolha do animal na mira, reação (giro e pulo), sons com o miniaudio e aviso no título.
- **Assets:** busca de pacotes com licença livre, escolha, conversão (sons de OGG para WAV) e montagem da fazenda no `scene.txt` com as escalas medidas.
- **Ferramentas de teste:** opções `--scene` e `--camera` e os primeiros testes automáticos (colisão e interação).

### Ralf Ferreira: etapas 8 e 9 e extras gráficos

- **Etapa 8 (passeio):** módulo `Wander` com sorteio uniforme de destinos dentro do círculo de cada animal, pausas de duração sorteada, separação entre animais e parada quando o animal esbarra em um obstáculo.
- **Etapa 9 (animação esquelética):** `Bone`, `Animation`, `Animator`, `SkinnedMesh`, `SkinnedModel` e `skinned.vert`; Idle, Walk e Jump conforme o estado; crossfade de 0,2 s entre clipes; balanço procedural para os animais sem clipe de Walk.
- **Extras gráficos:** Shadow Mapping com PCF, ciclo solar (`J`/`K`), lanterna Spotlight (`F`), neblina linear, passeio de câmera pela curva Catmull-Rom (`C`) e wireframe (`V`).
- **Desempenho:** desenho instanciado (instancing) dos objetos repetidos, cache das localizações de uniforms e colisão estática calculada uma única vez.
- **Sons e documentação:** sons de cavalo e lhama, opção `--screenshot`, capturas da cena e tabela de conceitos por aula.

### Vinicius Fernandes: portas, interiores e luzes pontuais

- **Construções abertas:** script `tools/generate_open_buildings.py`, que cria as versões `*_Open.obj` da Casa, do Celeiro e do Moinho (sem a folha da porta, com o vão recortado, piso e revestimento interno) e as portas separadas `*_Door.obj`.
- **Portas articuladas:** classe `Door`, que gira a porta em torno da dobradiça com animação suave e som, e pode ser aberta de fora e de dentro com E.
- **Colisão oca:** paredes das construções descritas como caixas (`BuildingCollision.h`), deixando o vão da porta livre, e colisão da folha da porta enquanto ela está fechada.
- **Interiores:** mobília low poly (cama, mesa, cadeira, tapete, cocho, mó, sacos de grãos e lampião) gerada pelo script `tools/generate_interior_props.py`, e luzes pontuais (Point Lights) nos lampiões.
- **Som da porta:** sintetizado pelo script `tools/generate_door_sound.py`.

## Dificuldades e soluções

### Base e etapas 1 a 7 (João Victor)

| Dificuldade | Solução |
| --- | --- |
| O GLAD é gerado por um programa em Python que depende do Jinja2, o que obrigaria todo mundo a instalar Python para compilar | Os arquivos do GLAD (OpenGL 3.3 Core) foram gerados uma vez e guardados em `external/glad`, com o comando para gerar de novo documentado |
| No CMake 4, o `CMakeLists.txt` antigo do GLM gerava avisos de versão obsoleta a cada configuração | Como o GLM só tem cabeçalhos, o projeto baixa o GLM sem executar o CMake dele (`SOURCE_SUBDIR`) e só aponta a pasta de includes |
| A zlib que vem com o Assimp não compila com o SDK recente do macOS (uma macro troca `fdopen` por `NULL`), e o código do Assimp gera milhares de avisos | No macOS e no Linux, o Assimp usa a zlib do sistema; no Windows, a que vem com ele. Os avisos foram desligados só no alvo do Assimp, para não esconder os do nosso código |
| Os pacotes de modelos do plano original (itch.io e Kenney) não têm link direto de download | Foram usados pacotes equivalentes da Quaternius no OpenGameArt, também CC0 (ver [Origem dos modelos e assets](#origem-dos-modelos-e-assets)) |
| O pacote de natureza antigo da Quaternius vem com todos os materiais em cinza (as cores se perderam na exportação para OBJ e FBX) | Árvores e arbustos foram trocados pelas árvores frutíferas e pelo arbusto do Crops Pack, que têm as cores corretas |
| Os FBX dos animais estão em centímetros: a vaca carregava com mais de 9 metros de comprimento | Escala de cerca de 0,003 no `scene.txt`, calculada a partir do tamanho que o programa mostra no console ao carregar cada modelo |
| Sem conversão sRGB → linear nas texturas e correção de gama na saída, as cores ficavam escuras e sem contraste | Texturas carregadas como `GL_SRGB8_ALPHA8`, iluminação calculada em valores lineares e `pow(color, 1/2.2)` no fim do `basic.frag` |
| Ao ganhar o foco da janela, o GLFW recentraliza o cursor, e esse salto girava a câmera | O movimento do mouse é ignorado enquanto a janela está sem foco e no quadro em que o foco volta |
| Cercas finas: um círculo só não cobria o objeto, e em quadros lentos a câmera podia atravessá-las | Objetos compridos viram uma fileira de círculos, e o movimento da câmera é dividido em passos de no máximo 0,1 unidade, com testes automáticos que tentam atravessar a cerca e a junção entre dois pedaços |
| O brilho especular deixava uma mancha esbranquiçada na grama quando se olhava na direção do sol | Brilho especular zerado só no chão |

### Etapas 8 e 9 e extras gráficos (Ralf)

| Dificuldade | Solução |
| --- | --- |
| O carregador estático (`Model`) usa `aiProcess_PreTransformVertices`, que aplica as transformações nos vértices e descarta ossos e animações | Caminho separado para os animais (`SkinnedModel` + `src/anim/`), mantendo a mesma escala e orientação do `scene.txt`; validado por testes que comparam as caixas envolventes dos 5 FBX nos dois caminhos |
| O clipe `Jump` dos FBX já sobe o corpo do animal; somado ao pulo feito em código na etapa 7, causava um pulo duplo | Animais animados tocam uma vez o clipe `Jump`; o pulo em código ficou só para quando o modelo animado não carrega |
| Porco, ovelha e lhama não têm clipe de Walk no arquivo | Eles passeiam com a Idle e um balanço procedural (pequena subida e inclinação lateral) enquanto andam |
| Trocar de clipe (Idle ↔ Walk) de uma vez dava um salto visível na pose | Crossfade de 0,2 s entre os clipes, interpolando posição e escala linearmente e rotação com slerp em quatérnios |
| Animais do mesmo curral podiam ficar um dentro do outro durante o passeio | Separação no plano XZ que afasta os animais sobrepostos sem tirá-los da área de cada um, e parada da caminhada ao esbarrar em obstáculo |
| Shadow acne (faixas escuras nas superfícies iluminadas) e bordas serrilhadas na sombra | Bias proporcional à inclinação entre a normal e o sol (`max(0.0025 * (1 - dot(N, L)), 0.0005)`), `GL_CLAMP_TO_BORDER` com borda 1,0 e filtragem PCF 3×3 |
| Com as sombras, a cena passou a ser desenhada duas vezes por quadro (passo de profundidade e passo normal), com mais de 100 objetos | Desenho instanciado dos objetos repetidos (cercas, milho, abóboras etc.), cache das localizações de uniforms e colisão estática calculada uma única vez |

### Portas e interiores (Vinicius)

| Dificuldade | Solução |
| --- | --- |
| As construções da Quaternius são fechadas, sem interior, e a porta faz parte da malha da parede | Script em Python que gera versões abertas (`*_Open.obj`): remove as 11 partes da folha da porta, recorta o vão e acrescenta piso e revestimento interno, sem alterar os arquivos originais |
| A porta precisava girar em torno da dobradiça, e não do centro do modelo | A folha da porta é salva separada (`*_Door.obj`) com a origem local no eixo da dobradiça, de modo que uma rotação em Y a abre para dentro |
| Por dentro, apareciam as costas ocas dos tijolos, vigas e batentes externos, e o piso brigava com o terreno (z-fighting) | Revestimento interno nas paredes e no teto do térreo, e piso interno levemente acima do chão (y = 0,02 local) |
| A colisão por círculos tratava cada construção como um bloco maciço, impedindo a entrada | Paredes ocas descritas como caixas no plano XZ (`BuildingCollision.h`), com o vão da porta livre, e colisão da folha da porta enquanto ela ainda cobre o vão |
| Mirar na porta tinha de funcionar de fora e de dentro da construção, inclusive no moinho, que está girado -30° | O ponto de mira é o centro da folha da porta, que acompanha o giro atual; as posições das dobradiças foram calculadas no sistema local de cada construção e convertidas para o mundo |
| Era preciso mobília no mesmo estilo e com as mesmas cores da vila | Móveis gerados por script, com normais por face e paleta de cores em valores lineares igual à dos `.mtl` da Quaternius |
| Os interiores ficavam escuros, principalmente à noite | Point Lights nos lampiões, com atenuação quadrática forte para iluminar só o cômodo (até 4 luzes no shader) |

## Origem dos modelos e assets

Todos os modelos prontos usados na construção do ambiente vêm de pacotes com licença livre. Os arquivos estão no repositório, e os créditos completos (incluindo as bibliotecas) estão em [CREDITS.md](CREDITS.md).

### Modelos prontos

| Elemento da cena | Arquivos usados | Pacote de origem | Autor | Licença |
| --- | --- | --- | --- | --- |
| Animais: vaca, porco, ovelha, cavalo e lhama (com esqueleto e animações) | `assets/models/animals/Cow.fbx`, `Pig.fbx`, `Sheep.fbx`, `Horse.fbx`, `Llama.fbx` | [LowPoly Animated Farm Animal Pack](https://opengameart.org/content/lowpoly-animated-farm-animal-pack) (OpenGameArt) | Quaternius | CC0 |
| Casa, celeiro (`Stable`), moinho, poço, carroça, feno, barris e cerca | `assets/models/village/House_1`, `Stable`, `Mill`, `Well`, `Cart`, `Hay`, `Barrel`, `Fence` (`.obj` + `.mtl`) | [LowPoly Medieval Village Pack](https://opengameart.org/content/lowpoly-medieval-village-pack) (OpenGameArt, versão de dezembro de 2020) | Quaternius | CC0 |
| Pedras | `assets/models/nature/Rock_1`, `Rock_2`, `Rock_3` | [LowPoly Medieval Village Pack](https://opengameart.org/content/lowpoly-medieval-village-pack) | Quaternius | CC0 |
| Milho, abóboras e alfaces | `assets/models/crops/Corn_4`, `Pumpkin_Crop`, `Lettuce_Crop` | [LowPoly Crops Pack](https://opengameart.org/content/lowpoly-crops-pack) (OpenGameArt, versão de janeiro de 2020) | Quaternius | CC0 |
| Macieiras, laranjeiras e arbustos | `assets/models/nature/Apple_4`, `Orange_4`, `BushBerries_4` | [LowPoly Crops Pack](https://opengameart.org/content/lowpoly-crops-pack) | Quaternius | CC0 |

### Modelos adaptados ou criados pela equipe

| Elemento da cena | Arquivos | Como foi feito |
| --- | --- | --- |
| Casa, celeiro e moinho abertos e as portas separadas | `assets/models/village/*_Open.obj` e `*_Door.obj` | Gerados por `tools/generate_open_buildings.py` a partir dos modelos originais da Quaternius |
| Mobília interna (cama, mesa, cadeira, tapete, cocho, mó, saco de grãos e lampião) | `assets/models/interior/` | Criados do zero por `tools/generate_interior_props.py` |

### Texturas, céu e sons

| Elemento | Arquivo | Origem | Autor | Licença |
| --- | --- | --- | --- | --- |
| Grama do chão | `assets/textures/ground.jpg` | [Grass 001](https://ambientcg.com/view?id=Grass001) (ambientCG, mapa de cor 1K) | ambientCG | CC0 |
| Céu (foto 360°) | `assets/textures/sky.hdr` | [Farm Field](https://polyhaven.com/a/farm_field) (Poly Haven, HDRI 4K) | Dimitrios Savva (foto) e Jarod Guest (processamento) | CC0 |
| Sons de vaca, porco e ovelha | `assets/sounds/vaca.wav`, `porco.wav`, `ovelha.wav` | [Farm animals](https://opengameart.org/content/farm-animals) (OpenGameArt), gravações no Mudchute Park and Farm, convertidas de OGG para WAV | Secretlondon | CC-BY-SA 3.0 (exige crédito) |
| Som do cavalo | `assets/sounds/cavalo.wav` | [Wiehern.ogg](https://commons.wikimedia.org/wiki/File:Wiehern.ogg) (Wikimedia Commons), convertido para WAV | Hü | Domínio público |
| Som da lhama | `assets/sounds/lhama.wav` | [Goat_in_Antefasy.wav](https://commons.wikimedia.org/wiki/File:Goat_in_Antefasy.wav) (Wikimedia Commons), com o tom ajustado | Gasybeaugosse2020 | CC0 |
| Som da porta | `assets/sounds/porta.wav` | Sintetizado por `tools/generate_door_sound.py` | Equipe do projeto | CC0 |

### Diferenças em relação à lista do plano original

- O plano previa o Animated Farm Animals e o Farm Buildings da Quaternius no itch.io, o Farm Animals Set da Vertexcat e o Nature Kit do Kenney. Esses sites não oferecem link direto de download, então foram usados pacotes da própria Quaternius no OpenGameArt, também CC0. Os animais são o mesmo pacote.
- As construções e a cerca vêm do Medieval Village Pack. As árvores e os arbustos vêm do Crops Pack, porque o pacote de natureza antigo da Quaternius vem sem as cores dos materiais.
- Galinha e pato (Vertexcat) não entraram, por falta de link direto de download.
- Os modelos estáticos usam OBJ, que não precisa de conversão, e os animais usam FBX, por causa das animações. Não foi preciso converter nada no Blender.
- Os sons foram convertidos de OGG para WAV, que o miniaudio lê sem bibliotecas extras.

Se um arquivo faltar, o programa avisa no console e usa um substituto: um cubo magenta no lugar do modelo, um xadrez verde no lugar da grama, um céu azul liso no lugar da foto 360° ou silêncio no lugar do som. Os caminhos da textura do chão, do céu, dos sons e do `scene.txt` ficam em `src/Config.h`.

## Conceitos de Computação Gráfica aplicados por aula

| Aula / Tema | Conceito aplicado no projeto | Onde |
| --- | --- | --- |
| Aula 02 — Transformações Lineares | Matrizes de translação, rotação e escala (`modelMatrix`), **rotação por pivô** nas portas articuladas (origem local no eixo vertical da dobradiça em `*_Door.obj`, interpolando o giro em Y), matriz de normais (`transpose(inverse(mat3(model)))`) e hierarquia de transformações nos ossos | `src/scene/Entity`, `src/scene/Door`, `src/anim/Animator`, `shaders/basic.vert` |
| Aula 03 — Luz e Cor | Pipeline em espaço linear com texturas sRGB decodificadas pelo OpenGL e correção de gama (`pow(color, 1/2.2)`) na saída do fragment shader | `src/render/Texture`, `shaders/basic.frag` |
| Aulas 05, 06 e 08 — Pipeline OpenGL e Visibilidade | OpenGL 3.3 Core com VAO/VBO/EBO, teste de profundidade (`GL_DEPTH_TEST` / Z-buffer) e visualização da rasterização em modo wireframe (`V`, `glPolygonMode(GL_LINE)`) | `src/core/Window`, `src/render/Mesh`, `src/main.cpp` |
| Aula 07 — Visualização 3D | Projeção perspectiva (`glm::perspective`), projeção ortográfica (`glm::ortho` para o sol), matriz de visualização (`glm::lookAt`) e câmera em primeira pessoa com `yaw`/`pitch` | `src/scene/Camera`, `src/render/ShadowMap` |
| Aula 09 — Iluminação | Modelo de reflexão de Blinn-Phong com múltiplas fontes: luz ambiente hemisférica (céu/chão), luz direcional móvel (sol com ciclo dia/pôr do sol/noite em `J`/`K`), **luzes pontuais omnidirecionais (Point Lights)** nos lampiões internos da Casa, Celeiro e Moinho (`MAX_POINT_LIGHTS = 4`, cor quente e atenuação quadrática localizada `1 / (1 + 0,28 d + 0,32 d²)`) e Spotlight na câmera (`F`) com cone suave (14° a 22°) e atenuação `1 / (1 + 0,07 d + 0,017 d²)` | `shaders/basic.frag`, `src/scene/DayCycle`, `src/scene/Scene`, `src/main.cpp` |
| Aula 10 — Sombreamento e Sombras | Sombreamento por fragmento (Phong/Blinn-Phong) e Shadow Mapping direcional em duas passagens: FBO de profundidade 2048 × 2048, passo de geometria para estáticos e animais com skinning, bias proporcional à inclinação contra shadow acne e filtragem PCF 3×3 para bordas suaves | `src/render/ShadowMap`, `shaders/shadow*.{vert,frag}`, `shaders/basic.frag`, `Scene::drawShadow` |
| Aula 11 — Texturas e Atmosfera | Mapeamento UV com repetição no terreno (`GL_REPEAT`), leitura de texturas embutidas e externas via `stb_image`, skybox panorâmico 360° HDRI com `uSkyTint` e neblina linear (`smoothstep` entre 42 e 115 unidades) aplicada antes do gama | `src/render/Texture`, `src/render/Skybox`, `shaders/skybox.frag`, `shaders/basic.frag` |
| Aula 12 — Curvas Paramétricas | Spline cúbica fechada de Catmull-Rom com 8 pontos de controle em 3D guiando o tour automático da câmera (`C`) sobre a fazenda | `src/scene/Spline`, `src/main.cpp` |
| Aula 13 — Volumes Envolventes | Caixas envolventes (AABB) dos modelos convertidas em círculos de colisão no plano XZ, decomposição em paredes ocas (`BuildingCollision.h`) com colisão dinâmica nas folhas das portas (`Door::blocksPassage`) e limites do terreno | `src/scene/Collision`, `src/scene/BuildingCollision.h`, `src/scene/Door`, `src/scene/Entity` |
| Aula 14 — Animação | Keyframing com busca binária, interpolação linear (posição/escala) e esférica (`glm::slerp` em quaternions), skinning na GPU de até 4 ossos por vértice, crossfade de 0,2 s entre clipes e comportamento autônomo com separação no curral | `src/anim/`, `src/render/SkinnedMesh`, `src/render/SkinnedModel`, `shaders/skinned.vert`, `src/scene/Wander` |

## Animação esquelética (etapa 9)

Os animais usam um caminho de carregamento próprio (`SkinnedModel`), porque o `Model` usa `aiProcess_PreTransformVertices`, que aplica as transformações nos vértices e descarta os ossos.

| Animal | Ossos | Animações (nome no arquivo, duração) |
| --- | --- | --- |
| Vaca (`Cow.fbx`) | 27 | `Armature\|Idle` 6,25 s, `Walk` 3,33 s, `WalkSlow` 2,08 s, `Run` 1,42 s, `Jump` 1,71 s, `Death` 1,25 s |
| Cavalo (`Horse.fbx`) | 28 | `Armature\|Idle` 6,25 s, `Walk` 2,67 s, `WalkSlow` 2,00 s, `Run` 0,83 s, `Jump` 1,50 s, `Death` 1,08 s |
| Porco (`Pig.fbx`) | 24 | `Armature\|Idle` 6,25 s e `Jump` 1,50 s |
| Ovelha (`Sheep.fbx`) | 24 | `Armature\|Idle` 6,25 s e `Jump` 1,12 s |
| Lhama (`Llama.fbx`) | 24 | `Armature\|Idle` 6,25 s e `Jump` 1,12 s |

Todos os clipes vêm com o prefixo `Armature|` do Blender; `findClip("Walk")` ignora o prefixo e não confunde `Walk` com `WalkSlow`.

Como funciona, a cada quadro:

1. `Animator::update` avança o tempo do clipe (em ticks) e desce a hierarquia de nós. Para cada nó, `Bone::update` interpola os quadros-chave (posição e escala lineares, rotação com slerp); sem canal na animação, vale a transformação do arquivo.
2. A matriz final de cada osso é `globalInverse * global * offset`: o `offset` leva o vértice do espaço da malha para o espaço do osso em repouso, e `global` leva do osso para o modelo na pose atual. Na pose de repouso o produto dá exatamente a transformação da malha, por isso o animal animado tem o mesmo tamanho e a mesma orientação do estático e usa a mesma escala do `scene.txt`.
3. As 100 matrizes vão para o shader em uma única chamada (`Shader::setMat4Array`), e `skinned.vert` mistura as matrizes dos até 4 ossos de cada vértice pelos pesos.

Detalhes dos arquivos: a raiz é a identidade; o nó `Armature` tem escala 100 e gira -90° em X (Blender com Z para cima); a malha da ovelha tem escala 65,5 e giro de 180° em X. As matrizes `offset` já incluem essas transformações, então não há correção manual.

O clipe Jump já faz o corpo subir e descer. Por isso, nos animais animados, a reação não move mais o animal em Y (seria um pulo duplo): ela dura uma vez o clipe Jump (1,1 a 1,7 s). Se o modelo animado não carregar, o animal usa o `Model` estático (ou o cubo magenta) e volta aos pulinhos feitos em código, com `kReactionDuration`.

## Possíveis melhorias

- **Animação de andar para porco, ovelha e lhama:** editar os arquivos FBX no Blender para adicionar ciclos de `Walk` próprios (hoje esses três modelos só trazem `Idle` e `Jump`).
- **Colisão mais precisa em construções:** trocar os círculos de colisão de objetos retangulares por caixas orientadas (OBB) no plano XZ, para acompanhar os cantos exatos das paredes.
- **Sombras em áreas maiores (Cascaded Shadow Maps):** dividir o frustum da câmera em 2 ou 3 cascatas de mapas de profundidade, para manter sombras nítidas perto do jogador e cobrir todo o terreno de 100 × 100.
- **Normal mapping e áudio espacial 3D:** adicionar mapas de normais ao chão e às construções no `basic.frag`, e usar o posicionamento 3D do miniaudio para o som dos animais variar de volume e direção conforme a distância da câmera.

## Limitações conhecidas

- Galinha e pato (pacote Vertexcat) não entraram porque o pacote não tem link direto de download.
- A colisão por círculos é uma aproximação: nos cantos dos prédios e embaixo da copa das árvores, a câmera para um pouco antes ou um pouco depois da superfície real.
- No macOS, o OpenGL é considerado obsoleto pela Apple, mas funciona (o sistema entrega OpenGL 4.1, que atende ao 3.3).

## Organização do código

| Pasta | Conteúdo |
| --- | --- |
| `src/main.cpp` | Loop principal: entrada, atualização (câmera, colisão, animais, interação) e desenho |
| `src/anim/` | Animação esquelética, sem OpenGL (por isso testada): `Bone` (quadros-chave e interpolação), `Animation` (hierarquia `NodeData`, `AnimationClip`, leitura de ossos e pesos), `Animator` (tempo do clipe e matrizes finais dos ossos) |
| `src/Config.h` | Constantes ajustáveis: janela, velocidades, câmera, luz, colisão, interação e caminhos dos assets |
| `src/core/` | `Window` (janela e contexto OpenGL), `Input` (teclado e mouse), `Time` (deltaTime e FPS), `Paths` (caminhos dos arquivos do projeto) |
| `src/render/` | `Shader`, `Texture` (imagens em sRGB), `Mesh` (triângulos na placa de vídeo), `Model` (lê glTF/FBX/OBJ com o Assimp; cubo se faltar), `SkinnedMesh` e `SkinnedModel` (malhas com ossos e modelo animado), `AssimpMaterial` (cor e textura dos materiais), `Skybox` (céu com foto 360°), `ShadowMap` (FBO de profundidade e matriz do sol) |
| `src/scene/` | `DayCycle` (cor e direção do sol a partir da elevação), `Spline` (curva Catmull-Rom), `Camera` (primeira pessoa), `Entity` (modelo com posição, giro, escala e círculos de colisão), `Door` (porta articulada por pivô na dobradiça), `BuildingCollision` (paredes ocas das construções abertas), `Animal` (nome, som, estado, reação e animação), `Scene` (lê o `scene.txt`, lotes instanciados e luzes dos lampiões), `Collision` (círculos e limites do terreno), `Interaction` (escolha do alvo na mira e giros), `Wander` (passeio autônomo) |
| `src/audio/` | `AudioSystem` (toca os sons com o miniaudio) |
| `shaders/` | `basic` (Blinn-Phong com sol, sombra PCF, lanterna Spotlight, Point Lights internas, neblina e correção de gama), `instanced.vert` e `shadow_instanced.vert` (desenho instanciado do cenário estático), `shadow.vert`, `shadow_skinned.vert` e `shadow.frag` (mapa de sombras), `skinned.vert` (skinning de até 4 ossos por vértice) e `skybox` (foto 360° e tom do céu) |
| `tools/` | Scripts Python offline para gerar as construções abertas e as portas (`generate_open_buildings.py`), os móveis internos (`generate_interior_props.py`) e o som da porta (`generate_door_sound.py`) |
| `assets/` | `scene.txt`, modelos, texturas e sons |
| `tests/` | Testes automáticos (`ctest`) |
| `external/glad/` | Carregador das funções do OpenGL, gerado pelo glad |

# Fazenda 3D

Fazenda 3D low poly em C++17 e OpenGL 3.3 Core, percorrida com WASD e mouse, onde o usuário interage com animais e explora o interior das construções. Projeto final da disciplina de Introdução à Computação Gráfica.

![Vista geral da fazenda de dia com sombras suaves e neblina](docs/fazenda-dia.jpg)

| Curral com animais animados e sombras (PCF 3×3) | Noite com lanterna Spotlight (`J` + `F`) |
| --- | --- |
| ![Curral com animais animados](docs/fazenda-curral.jpg) | ![Cena noturna com lanterna Spotlight](docs/fazenda-noite-lanterna.jpg) |

O plano original (requisitos, arquitetura e etapas) está em [IMPLEMENTACAO.md](IMPLEMENTACAO.md).

**Situação em dezembro de 2026:** todas as 9 etapas do plano original estão prontas (incluindo a 9, opcional), mais recursos extras de Computação Gráfica (portas articuladas com interiores mobiliados e iluminados por Point Lights, sombras com Shadow Mapping + PCF, ciclo solar, lanterna Spotlight, neblina linear, passeio de câmera por curva Catmull-Rom e modo wireframe).

| Etapa | Entrega | Situação |
| --- | --- | --- |
| 1 | CMake, janela e loop | Feita |
| 2 | Shaders, câmera e chão | Feita |
| 3 | Carregamento com Assimp | Feita |
| 4 | Cena por arquivo e skybox | Feita |
| 5 | Iluminação | Feita |
| 6 | Colisão e limites | Feita |
| 7 | Interação e áudio | Feita |
| 8 | Passeio dos animais | Feita |
| 9 (opcional) | Animação esquelética | Feita |
| Extras | Portas articuladas e interiores com Point Lights, sombras (PCF), ciclo solar, spotlight, neblina, spline Catmull-Rom e wireframe | Feita |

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
ou
cmake --build build --config Release -j
```

Na primeira vez, o CMake baixa as bibliotecas (cerca de 165 MB, quase tudo do Assimp) e compila tudo, o que leva alguns minutos. Depois disso, só o que mudou é recompilado.

### 3. Rodar

```sh
./build/fazenda
ou
.\build\Release\fazenda.exe
```

No Windows, o executável fica em `build\Debug\fazenda.exe` (ou em `build\Release\fazenda.exe`, compilando com `cmake --build build --config Release`). O programa acha `shaders/` e `assets/` sozinho, de qualquer pasta.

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

Ao abrir o programa, a câmera está no meio da fazenda olhando para a casa, o celeiro e o moinho. Para conferir cada etapa:

1. **Janela e loop:** Esc fecha o programa.
2. **Câmera e chão:** WASD anda sobre a grama, Shift corre e o mouse gira a visão. Não dá para olhar além de quase reto para cima ou para baixo.
3. **Modelos:** construções, animais e plantas aparecem com as cores certas. Se algum arquivo faltar, aparece um cubo magenta e um aviso no console.
4. **Cena e céu:** o céu é uma foto 360°. Edite `assets/scene.txt` (por exemplo, mude o `x` do celeiro), salve e abra o programa de novo: a fazenda muda sem recompilar.
5. **Iluminação:** as faces voltadas para o sol (que fica no alto, à direita e às costas de quem começa o jogo) ficam mais claras que as do lado oposto. Dê a volta no celeiro para comparar a frente com os fundos.
6. **Colisão:** ande contra uma parede, uma cerca, uma árvore ou um animal. A câmera para e desliza ao longo do obstáculo. Na borda do terreno ela também para. Para entrar no curral, use a porteira aberta na frente dele.
7. **Interação:** chegue a até 3 unidades de um animal e mire nele. O título mostra "E: interagir com vaca" (ou porco, ovelha, cavalo, lhama). Aperte E: o animal vira para você, toca a animação de pulo (Jump) e faz o som. Durante a reação, novos E são ignorados. Todos os 5 animais têm som.
8. **Passeio:** os animais ficam parados alguns segundos, escolhem um ponto a até 3 unidades da posição inicial e andam até ele. Os do curral nunca saem dele.
9. **Animação:** parados, os animais respiram e mexem a cabeça (Idle); andando, vaca e cavalo movem as pernas (Walk). Porco, ovelha e lhama não têm animação de andar no arquivo e passeiam com a Idle. Duas ovelhas lado a lado não se mexem em sincronia: cada animal tem o seu tempo de animação.
10. **Sombras:** construções, cercas, árvores e animais projetam sombra no chão e uns nos outros. A borda da sombra é suave (PCF 3x3), e a sombra dos animais acompanha a animação.
11. **Ciclo do dia:** segure J e o sol desce: a luz fica laranja, as sombras se alongam, a neblina e o céu ficam alaranjados; abaixo do horizonte as sombras somem e o céu fica azul-escuro. Segure K para voltar ao dia.
12. **Lanterna e neblina:** à noite, aperte F: um cone de luz com borda suave sai da câmera e enfraquece com a distância. Olhando para a borda do terreno, os objetos distantes se misturam com a cor da neblina.
13. **Curva e wireframe:** C faz a câmera voar sobre a fazenda por uma curva Catmull-Rom fechada (uma volta a cada 32 s); C de novo ou WASD volta ao controle normal. V mostra as arestas dos triângulos.
14. **Portas articuladas e interiores iluminados:** aproxime-se da porta da Casa, do Celeiro (ala esquerda) ou do Moinho e aperte E: a porta gira suavemente em torno do eixo da dobradiça com efeito sonoro (`porta.wav`) e libera a entrada no cômodo. Lá dentro há piso próprio, mobília low poly encostada nas paredes (com corredor livre para caminhar) e um lampião pendurado no teto com luz pontual quente (Point Light), visível tanto de dia quanto à noite (`J`).

### Testes automáticos

A lógica que não depende de janela (colisão, escolha do animal da interação, passeio, separação dos animais, curva Catmull-Rom, ciclo do dia e animação esquelética) tem testes. Os testes de animação abrem os 5 FBX de verdade e conferem que a pose de repouso calculada com os ossos tem o mesmo tamanho, a mesma orientação e o mesmo apoio no chão que o modelo estático:

```sh
ctest --test-dir build --output-on-failure
```

### Opções da linha de comando

Úteis para testar e para tirar fotos da cena para o relatório:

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

| Etapa | O que foi implementado | Onde |
| --- | --- | --- |
| 1 | CMake com dependências baixadas pelo FetchContent (versões e hashes fixos), janela GLFW com OpenGL 3.3 Core, loop com deltaTime e FPS no título | `CMakeLists.txt`, `src/core/`, `src/main.cpp` |
| 2 | Shaders, câmera em primeira pessoa (WASD no plano XZ a 5 unidades/s, Shift dobra, pitch limitado a ±89°, altura 1,7) e chão de 100 × 100 com textura repetida | `src/render/Shader`, `Texture`, `Mesh`, `src/scene/Camera`, `shaders/basic.*` |
| 3 | Leitura de glTF/FBX/OBJ com o Assimp: cor do material, cor por vértice e textura (embutida ou em arquivo); cubo magenta quando o arquivo falta | `src/render/Model` |
| 4 | Cena lida de `assets/scene.txt`, com cache de modelos, e céu com uma foto 360° (HDRI) lida direto no shader | `src/scene/Scene`, `Entity`, `src/render/Skybox`, `shaders/skybox.*` |
| 5 | Blinn-Phong com sol direcional, luz ambiente do céu e do chão e brilho especular fraco; texturas em sRGB e correção de gama | `shaders/basic.frag`, `src/Config.h` |
| 6 | Colisão com círculos no plano XZ (vários por objeto comprido, sem frestas nas cercas; objetos com menos de 0,7 de altura não bloqueiam), em passos de até 0,1, e limite do terreno | `src/scene/Collision`, `Entity`, `main.cpp` |
| 7 | Animais com nome, som e estado; E interage com o animal mais próximo a até 3 unidades e 30° da mira; o animal vira para a câmera, pula e toca o som com o miniaudio; aviso no título | `src/scene/Animal`, `Interaction`, `src/audio/AudioSystem`, `src/core/Input` |
| 8 | Passeio autônomo: parado de 2 a 5 s (sorteado), depois anda a 1 unidade/s até um ponto sorteado num círculo de raio 3 em volta da posição inicial; a reação tem prioridade sobre o passeio | `src/scene/Wander`, `Animal`, `src/Config.h` |
| 9 | Animação esquelética com skinning na GPU: ossos, pesos (até 4 por vértice) e clipes lidos do FBX sem `PreTransformVertices`; quadros-chave interpolados (linear e slerp); cada animal tem o seu `Animator`; Idle parado, Walk andando (Idle para quem não tem Walk) e Jump uma vez na reação | `src/anim/`, `src/render/SkinnedMesh`, `SkinnedModel`, `shaders/skinned.vert` |

Além do plano, foram acrescentados: as opções `--scene` e `--camera`, os testes automáticos (`tests/`) e a correção de gama (sem ela, as cores dos modelos ficavam escuras demais).

### Conceitos de Computação Gráfica aplicados por aula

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

## Principais problemas encontrados

- **Cores escuras nos modelos:** sem conversão sRGB → linear na leitura das texturas e correção de gama na saída do shader, a iluminação ficava escura e sem contraste. Foi resolvido carregando texturas como `GL_SRGB` e aplicando `pow(color, vec3(1.0 / 2.2))` em `shaders/basic.frag`.
- **Perda dos ossos com `aiProcess_PreTransformVertices`:** o carregador estático (`Model`) aplica as transformações da hierarquia direto nos vértices, o que descarta ossos e animações. Foi necessário criar um caminho separado (`SkinnedModel` + `src/anim/`) mantendo a mesma escala e orientação do `scene.txt` (validado em `tests/testes.cpp` comparando as caixas envolventes dos 5 FBX).
- **Shadow acne e bordas serrilhadas no Shadow Mapping:** a comparação direta de profundidade gerava faixas escuras nas superfícies iluminadas. Foi resolvido com bias proporcional ao ângulo entre a normal e o sol (`max(0.0025 * (1 - dot(N, L)), 0.0005)`), `GL_CLAMP_TO_BORDER` com borda `1.0` e filtragem PCF 3×3.
- **Cercas finas e pulo de colisão:** em quadros lentos, a câmera podia atravessar cercas finas. Foi resolvido decompondo objetos compridos em múltiplos círculos de colisão e dividindo o deslocamento da câmera em subpassos de no máximo `0,1` unidade.
- **Pulo duplo na reação dos animais:** o clipe `Jump` dos FBX já eleva o modelo em Y; somá-lo ao pulo senoidal da etapa 7 causava pulo duplo. Animais animados agora tocam uma execução do clipe `Jump`, mantendo o pulo em código apenas para o fallback estático.

## O que pode ser melhorado (e como melhorar)

- **Animação de andar para porco, ovelha e lhama:** editar os arquivos FBX no Blender para adicionar ciclos de `Walk` próprios (hoje esses três modelos só trazem `Idle` e `Jump`).
- **Colisão mais precisa em construções:** trocar os círculos de colisão de objetos retangulares (casa, celeiro) por caixas orientadas (OBB) no plano XZ para acompanhar os cantos exatos das paredes.
- **Sombras em áreas maiores (Cascaded Shadow Maps):** dividir o frustum da câmera em 2 ou 3 cascatas de mapas de profundidade para manter sombras nítidas perto do jogador e cobrir todo o terreno de 100 × 100.
- **Normal mapping e áudio espacial 3D:** adicionar mapas de normais ao chão e às construções no `basic.frag`, e usar posicionamento 3D do `miniaudio` para o som dos animais variar de volume e direção conforme a distância da câmera.

## Limitações conhecidas

- Galinha e pato (pacote Vertexcat) não entraram porque o pacote não tem link direto de download (ver [Assets](#assets)).
- A colisão por círculos é uma aproximação: nos cantos dos prédios e embaixo da copa das árvores, a câmera para um pouco antes ou um pouco depois da superfície real.
- No macOS, o OpenGL é considerado obsoleto pela Apple, mas funciona (o sistema entrega OpenGL 4.1, que atende ao 3.3).

## Assets

Todos os assets já estão no repositório, com autor e licença em [CREDITS.md](CREDITS.md). Se um arquivo faltar, o programa avisa no console e usa um substituto: um cubo magenta no lugar do modelo, um xadrez verde no lugar da grama, um céu azul liso no lugar da foto 360° ou silêncio no lugar do som.

| Pasta | Conteúdo | Formato |
| --- | --- | --- |
| `assets/models/animals/` | Vaca, porco, ovelha, cavalo e lhama | FBX (traz as animações) |
| `assets/models/village/` | Casa, celeiro (`Stable`), moinho (incluindo versões abertas `*_Open.obj` e portas `*_Door.obj`), poço, carroça, feno, barris e cerca | OBJ + MTL |
| `assets/models/interior/` | Mobília interna low poly: cama, mesa, cadeira, tapete, cocho, mó de pedra, saco de grãos e lampião de teto | OBJ + MTL |
| `assets/models/crops/` | Milho, abóbora e alface | OBJ + MTL |
| `assets/models/nature/` | Macieira, laranjeira, arbusto e pedras | OBJ + MTL |
| `assets/textures/` | `ground.jpg` (grama) e `sky.hdr` (foto 360° do céu) | JPG e HDR |
| `assets/sounds/` | `vaca.wav`, `porco.wav`, `ovelha.wav`, `cavalo.wav`, `lhama.wav` e `porta.wav` | WAV (PCM 16-bit mono 44,1 kHz) |

Diferenças em relação à lista do [IMPLEMENTACAO.md](IMPLEMENTACAO.md):

- Os pacotes do itch.io e do Kenney não têm link direto de download, então foram trocados por pacotes da própria Quaternius no OpenGameArt, também CC0. Os animais são o mesmo pacote. As construções e a cerca vêm do Medieval Village Pack, e as árvores e os arbustos vêm do Crops Pack, porque o pacote de natureza antigo da Quaternius vem sem as cores dos materiais.
- Os modelos estáticos usam OBJ, que não precisa de conversão, e os animais usam FBX, por causa das animações. Não foi preciso converter nada no Blender.
- Os sons foram convertidos de OGG para WAV, que o miniaudio lê sem bibliotecas extras.

Os caminhos da textura do chão, do céu, dos sons e do `scene.txt` ficam em `src/Config.h`.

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
| `tools/` | Scripts Python offline para gerar as construções abertas/portas (`generate_open_buildings.py`), os móveis internos (`generate_interior_props.py`) e o som da porta (`generate_door_sound.py`) |
| `assets/` | `scene.txt`, modelos, texturas e sons |
| `tests/` | Testes automáticos (`ctest`) |
| `external/glad/` | Carregador das funções do OpenGL, gerado pelo glad |

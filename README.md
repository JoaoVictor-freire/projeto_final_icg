# Fazenda 3D

Fazenda 3D low poly em C++17 e OpenGL 3.3 Core, percorrida com WASD e mouse, onde o usuário interage com animais. Projeto final da disciplina de Introdução à Computação Gráfica.

O plano original (requisitos, arquitetura e etapas) está em [IMPLEMENTACAO.md](IMPLEMENTACAO.md).

**Situação em 4 de dezembro de 2026:** as etapas 1 a 7 estão prontas. Faltam a etapa 8 (passeio dos animais) e a etapa 9, opcional (animação esquelética). O que falta e como fazer está em [O que falta](#o-que-falta).

| Etapa | Entrega | Situação |
| --- | --- | --- |
| 1 | CMake, janela e loop | Feita |
| 2 | Shaders, câmera e chão | Feita |
| 3 | Carregamento com Assimp | Feita |
| 4 | Cena por arquivo e skybox | Feita |
| 5 | Iluminação | Feita |
| 6 | Colisão e limites | Feita |
| 7 | Interação e áudio | Feita |
| 8 | Passeio dos animais | A fazer |
| 9 (opcional) | Animação esquelética | A fazer |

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

Na primeira vez, o CMake baixa as bibliotecas (cerca de 165 MB, quase tudo do Assimp) e compila tudo, o que leva alguns minutos. Depois disso, só o que mudou é recompilado.

### 3. Rodar

```sh
./build/fazenda
```

No Windows, o executável fica em `build\Debug\fazenda.exe` (ou em `build\Release\fazenda.exe`, compilando com `cmake --build build --config Release`). O programa acha `shaders/` e `assets/` sozinho, de qualquer pasta.

No macOS, se a janela abrir atrás do terminal, clique nela para o jogo capturar o mouse.

### Controles

| Tecla | Ação |
| --- | --- |
| W A S D | Anda para frente, para a esquerda, para trás e para a direita |
| Shift | Corre (dobra a velocidade) |
| Mouse | Olha em volta |
| E | Interage com o animal na mira |
| Esc | Fecha o programa |

O cursor fica escondido e preso na janela enquanto o programa roda. O título da janela mostra o FPS e, quando há um animal perto e na mira, o aviso "E: interagir com <animal>".

### Roteiro de teste

Ao abrir o programa, a câmera está no meio da fazenda olhando para a casa, o celeiro e o moinho. Para conferir cada etapa:

1. **Janela e loop:** Esc fecha o programa.
2. **Câmera e chão:** WASD anda sobre a grama, Shift corre e o mouse gira a visão. Não dá para olhar além de quase reto para cima ou para baixo.
3. **Modelos:** construções, animais e plantas aparecem com as cores certas. Se algum arquivo faltar, aparece um cubo magenta e um aviso no console.
4. **Cena e céu:** o céu é uma foto 360°. Edite `assets/scene.txt` (por exemplo, mude o `x` do celeiro), salve e abra o programa de novo: a fazenda muda sem recompilar.
5. **Iluminação:** as faces voltadas para o sol (que fica no alto, à direita e às costas de quem começa o jogo) ficam mais claras que as do lado oposto. Dê a volta no celeiro para comparar a frente com os fundos.
6. **Colisão:** ande contra uma parede, uma cerca, uma árvore ou um animal. A câmera para e desliza ao longo do obstáculo. Na borda do terreno ela também para. Para entrar no curral, use a porteira aberta na frente dele.
7. **Interação:** chegue a até 3 unidades de um animal e mire nele. O título mostra "E: interagir com vaca" (ou porco, ovelha, cavalo, lhama). Aperte E: o animal vira para você, dá dois pulinhos em 1 segundo e faz o som. Durante a reação, novos E são ignorados. Cavalo e lhama reagem sem som (ver [Limitações](#limitações-conhecidas)).

### Testes automáticos

A lógica que não depende de janela (colisão e escolha do animal da interação) tem testes:

```sh
ctest --test-dir build --output-on-failure
```

### Opções da linha de comando

Úteis para testar e para tirar fotos da cena para o relatório:

```sh
./build/fazenda --camera 0 45 32 -90 -50    # câmera em x y z, yaw e pitch (graus): vista de cima
./build/fazenda --scene outra_cena.txt       # usa outro arquivo de cena
```

## Editar a fazenda

A fazenda é montada a partir de [assets/scene.txt](assets/scene.txt), um objeto por linha:

```text
# tipo   modelo                       x    y    z    rotY  escala
objeto   models/village/Stable.obj   10    0  -28    0     3
vaca     models/animals/Cow.fbx     -23    0  -13   30     0.0031
```

- `tipo`: `objeto` para o cenário, ou o nome do animal (`vaca`, `porco`, `ovelha`, `cavalo`, `lhama`). O nome aparece no aviso de interação e escolhe o som, `assets/sounds/<tipo>.wav`.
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
| 7 | Animais com nome, som e estado; E interage com o animal mais próximo a até 3 unidades e 30° da mira; o animal vira para a câmera, pula por 1 s e toca o som com o miniaudio; aviso no título | `src/scene/Animal`, `Interaction`, `src/audio/AudioSystem`, `src/core/Input` |

Além do plano, foram acrescentados: as opções `--scene` e `--camera`, os testes automáticos (`tests/`) e a correção de gama (sem ela, as cores dos modelos ficavam escuras demais).

## O que falta

### Etapa 8: passeio dos animais

Requisito: os animais alternam entre parado e andando, dentro de uma área própria. Aceite: os animais andam sem sair da própria área.

O que já está pronto para isso:

- `AnimalState::Walk` já existe em `src/scene/Animal.h`, mas ainda não é usado. Hoje o `Animal::update` só trata a reação (`Reacting`).
- `turnTowards` e `yawTowards` (`src/scene/Interaction.h`) servem para o animal virar aos poucos na direção do destino.
- A colisão da câmera já usa as posições atuais dos animais a cada quadro (`Scene::collisionCircles`), então um animal andando já empurra a câmera.
- No `scene.txt`, os animais do curral estão a pelo menos 3,5 unidades das cercas. Uma área circular de raio 3 em volta da posição inicial mantém todos dentro do curral.

Um caminho possível:

1. Guardar a posição inicial do animal como centro da área e criar em `Config.h` constantes como raio da área (3), velocidade de caminhada (cerca de 1 unidade/s) e tempo parado (entre 2 e 5 s, sorteado).
2. Em `Idle`, contar o tempo; ao acabar, sortear um destino dentro do círculo e passar para `Walk`.
3. Em `Walk`, girar na direção do destino com `turnTowards` e andar com `deltaTime`; ao chegar, voltar para `Idle`.
4. Se o jogador apertar E durante o passeio, a reação tem prioridade. Ao terminar, o animal volta para `Idle`.
5. Acrescentar testes em `tests/testes.cpp` para a parte que não depende de OpenGL (por exemplo, o sorteio do destino nunca sai do círculo).

### Etapa 9 (opcional): animação esquelética

Requisito: as animações Idle e Walk tocam conforme o estado. Guia sugerido: [tutorial do LearnOpenGL](https://learnopengl.com/Guest-Articles/2020/Skeletal-Animation).

Animações que os arquivos trazem (conferido com o Assimp):

| Animal | Ossos | Animações (nome no arquivo, duração) |
| --- | --- | --- |
| Vaca (`Cow.fbx`) | 84 | `Armature\|Idle` 6,25 s, `Walk` 3,33 s, `WalkSlow` 2,08 s, `Run` 1,42 s, `Jump` 1,71 s, `Death` 1,25 s |
| Cavalo (`Horse.fbx`) | 56 | `Armature\|Idle` 6,25 s, `Walk` 2,67 s, `WalkSlow` 2,00 s, `Run` 0,83 s, `Jump` 1,50 s, `Death` 1,08 s |
| Porco (`Pig.fbx`) | 48 | Só `Armature\|Idle` 6,25 s e `Jump` 1,50 s |
| Ovelha (`Sheep.fbx`) | 48 | Só `Armature\|Idle` 6,25 s e `Jump` 1,12 s |
| Lhama (`Llama.fbx`) | 72 | Só `Armature\|Idle` 6,25 s e `Jump` 1,12 s |

Porco, ovelha e lhama não têm animação de andar: no passeio, podem usar Idle ou ficar sem animação. A animação `Jump` combina com a reação da etapa 7.

Pontos de atenção:

- `Model` usa `aiProcess_PreTransformVertices`, que "achata" os modelos e descarta os ossos. Os animais animados precisam de outro caminho de carregamento, sem essa opção, guardando os ossos e os pesos de cada vértice (até 4 por vértice).
- A struct `Vertex` (`src/render/Mesh.h`) não tem ossos nem pesos; o mais simples é criar uma struct e um shader à parte (`shaders/skinned.vert`, como prevê a estrutura do projeto em `src/anim/`).
- A vaca tem 84 ossos: o vetor de matrizes de ossos no shader precisa de pelo menos 100 posições.
- O pulo da etapa 7 é feito movendo o animal inteiro em Y (`Animal::update`); com a animação `Jump`, esse movimento pode ser trocado ou somado a ela.

## Limitações conhecidas

- Cavalo e lhama não têm som: o pacote de sons usado só tem vaca, porco, ovelha, cordeiro e pato. Para dar som a eles, basta colocar `cavalo.wav` e `lhama.wav` em `assets/sounds/`.
- Galinha e pato (pacote Vertexcat) não entraram porque o pacote não tem link direto de download (ver [Assets](#assets)).
- A colisão por círculos é uma aproximação: nos cantos dos prédios e embaixo da copa das árvores, a câmera para um pouco antes ou um pouco depois da superfície real.
- No macOS, o OpenGL é considerado obsoleto pela Apple, mas funciona (o sistema entrega OpenGL 4.1, que atende ao 3.3).

## Assets

Todos os assets já estão no repositório, com autor e licença em [CREDITS.md](CREDITS.md). Se um arquivo faltar, o programa avisa no console e usa um substituto: um cubo magenta no lugar do modelo, um xadrez verde no lugar da grama, um céu azul liso no lugar da foto 360° ou silêncio no lugar do som.

| Pasta | Conteúdo | Formato |
| --- | --- | --- |
| `assets/models/animals/` | Vaca, porco, ovelha, cavalo e lhama | FBX (traz as animações) |
| `assets/models/village/` | Casa, celeiro (`Stable`), moinho, poço, carroça, feno, barris e cerca | OBJ + MTL |
| `assets/models/crops/` | Milho, abóbora e alface | OBJ + MTL |
| `assets/models/nature/` | Macieira, laranjeira, arbusto e pedras | OBJ + MTL |
| `assets/textures/` | `ground.jpg` (grama) e `sky.hdr` (foto 360° do céu) | JPG e HDR |
| `assets/sounds/` | `vaca.wav`, `porco.wav` e `ovelha.wav` | WAV (convertidos de OGG) |

Diferenças em relação à lista do [IMPLEMENTACAO.md](IMPLEMENTACAO.md):

- Os pacotes do itch.io e do Kenney não têm link direto de download, então foram trocados por pacotes da própria Quaternius no OpenGameArt, também CC0. Os animais são o mesmo pacote. As construções e a cerca vêm do Medieval Village Pack, e as árvores e os arbustos vêm do Crops Pack, porque o pacote de natureza antigo da Quaternius vem sem as cores dos materiais.
- Os modelos estáticos usam OBJ, que não precisa de conversão, e os animais usam FBX, por causa das animações. Não foi preciso converter nada no Blender.
- Os sons foram convertidos de OGG para WAV, que o miniaudio lê sem bibliotecas extras.

Os caminhos da textura do chão, do céu, dos sons e do `scene.txt` ficam em `src/Config.h`.

## Organização do código

| Pasta | Conteúdo |
| --- | --- |
| `src/main.cpp` | Loop principal: entrada, atualização (câmera, colisão, animais, interação) e desenho |
| `src/Config.h` | Constantes ajustáveis: janela, velocidades, câmera, luz, colisão, interação e caminhos dos assets |
| `src/core/` | `Window` (janela e contexto OpenGL), `Input` (teclado e mouse), `Time` (deltaTime e FPS), `Paths` (caminhos dos arquivos do projeto) |
| `src/render/` | `Shader`, `Texture` (imagens em sRGB), `Mesh` (triângulos na placa de vídeo), `Model` (lê glTF/FBX/OBJ com o Assimp; cubo se faltar), `Skybox` (céu com foto 360°) |
| `src/scene/` | `Camera` (primeira pessoa), `Entity` (modelo com posição, giro, escala e círculos de colisão), `Animal` (nome, som, estado e reação), `Scene` (lê o `scene.txt`), `Collision` (círculos e limites do terreno), `Interaction` (escolha do animal e giros) |
| `src/audio/` | `AudioSystem` (toca os sons com o miniaudio) |
| `shaders/` | `basic` (Blinn-Phong, textura, cor do material e por vértice, correção de gama) e `skybox` (converte a direção do olhar em coordenadas da foto 360°) |
| `assets/` | `scene.txt`, modelos, texturas e sons |
| `tests/` | Testes automáticos (`ctest`) |
| `external/glad/` | Carregador das funções do OpenGL, gerado pelo glad |

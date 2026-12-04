# Fazenda 3D

Fazenda 3D low poly em C++17 e OpenGL 3.3 Core, percorrida com WASD e mouse, onde o usuário interage com animais. Projeto final da disciplina de Introdução à Computação Gráfica.

O plano completo (requisitos, arquitetura e etapas) está em [IMPLEMENTACAO.md](IMPLEMENTACAO.md).

## Requisitos

- Compilador com C++17
- CMake 3.16 ou mais novo
- Placa de vídeo com OpenGL 3.3
- Internet na primeira configuração: o CMake baixa as dependências sozinho (cerca de 160 MB, quase tudo do Assimp)

| Sistema | O que instalar |
| --- | --- |
| macOS | `xcode-select --install` e `brew install cmake` |
| Ubuntu/Debian | `sudo apt install build-essential cmake zlib1g-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev` |
| Windows | Visual Studio 2022 com a carga "Desenvolvimento para desktop com C++" (já traz o CMake) |

Python não é necessário para compilar: os arquivos do GLAD já estão gerados em `external/glad`.

## Como compilar e rodar

Na pasta do projeto:

```sh
cmake -S . -B build
cmake --build build -j
./build/fazenda
```

No Windows, o executável fica em `build\Debug\fazenda.exe`. Para uma versão otimizada, use `cmake --build build --config Release` e rode `build\Release\fazenda.exe`.

## Controles

| Tecla | Ação |
| --- | --- |
| W A S D | Anda para frente, para a esquerda, para trás e para a direita |
| Shift | Corre (dobra a velocidade) |
| Mouse | Olha em volta |
| Esc | Fecha o programa |

O cursor fica escondido e preso na janela enquanto o programa roda. O título da janela mostra o FPS atual.

## Editar a fazenda

A fazenda é montada a partir de [assets/scene.txt](assets/scene.txt), um objeto por linha:

```text
# tipo   modelo             x    y    z    rotY  escala
objeto   models/barn.glb    0    0  -30    0     1
vaca     models/cow.glb   -22    0  -16   30     1
```

- `tipo`: `objeto` para o cenário, ou o nome do animal (`vaca`, `porco`, `cavalo`, `galinha`, `pato`).
- `modelo`: arquivo dentro de `assets/`. Cada arquivo é carregado uma única vez, mesmo que apareça em várias linhas.
- `x y z`: posição. O terreno vai de -50 a 50 em X e em Z; `y = 0` é o chão. A câmera começa em (0, 1,7, 0) olhando para -Z.
- `rotY`: giro em graus em torno do eixo vertical. `escala`: multiplica o tamanho do modelo.

Basta salvar o arquivo e abrir o programa de novo, sem recompilar. Linhas com erro são avisadas no console com o número da linha. Ao carregar cada modelo, o console mostra o tamanho dele no arquivo, o que ajuda a escolher a escala.

## Assets

Os assets são baixados à mão e colocados com os nomes abaixo. Enquanto um arquivo faltar, o programa avisa no console e usa um substituto. Ao adicionar um asset, registre autor, link e licença em [CREDITS.md](CREDITS.md).

| Arquivo esperado | Onde baixar | Como preparar | Substituto |
| --- | --- | --- | --- |
| `assets/textures/ground.jpg` | [ambientCG Grass001](https://ambientcg.com/view?id=Grass001) (CC0), opção 1K-JPG | Extraia o `.zip` e renomeie o arquivo que termina em `_Color.jpg` | Xadrez verde |
| `assets/textures/sky.hdr` | [Poly Haven Farm Field](https://polyhaven.com/a/farm_field) (CC0), HDRI 4K em `.hdr` (25 MB; o 2K tem 6,5 MB, mas fica mais borrado) | Renomeie para `sky.hdr` | Céu azul liso |
| `assets/models/cow.glb`, `pig.glb`, `horse.glb` | [Quaternius Animated Farm Animals](https://quaternius.itch.io/lowpoly-animated-animals) (CC0) | Exporte para `.glb` (ver abaixo) | Cubo magenta |
| `assets/models/chicken.glb`, `duck.glb` | [Vertexcat Farm Animals Set](https://vertexcat.itch.io/farm-animals-set) (CC0) | Exporte para `.glb`; os animais estão todos no mesmo `.blend` | Cubo magenta |
| `assets/models/barn.glb`, `silo.glb`, `fence.glb` | [Quaternius Farm Buildings](https://quaternius.itch.io/lowpoly-farm-buildings) (CC0) | Escolha um celeiro, um silo e uma cerca; se o pacote não tiver cerca, use uma do Kenney Nature Kit | Cubo magenta |
| `assets/models/corn.glb`, `wheat.glb` | [Quaternius Crops Pack](https://opengameart.org/content/lowpoly-crops-pack) (CC0) | Escolha milho e trigo | Cubo magenta |
| `assets/models/tree.glb`, `rock.glb` | [Kenney Nature Kit](https://kenney.nl/assets/nature-kit) (CC0) | Escolha uma árvore e uma pedra | Cubo magenta |

Para exportar no Blender: abra o `.blend` (ou use File > Import > FBX), selecione o modelo e use File > Export > glTF 2.0, com o formato "glTF Binary (.glb)" e, em Include, "Selected Objects". O FBX também pode ser usado direto no `scene.txt`, mas o glTF é mais previsível na escala.

Depois de colocar os arquivos, ajuste `escala` e `y` no `scene.txt` até os modelos ficarem do tamanho certo e apoiados no chão.

Os caminhos da textura do chão, do céu e do `scene.txt` ficam em `src/Config.h`.

## Andamento

| Etapa | Entrega | Situação |
| --- | --- | --- |
| 1 | CMake, janela e loop | Feita |
| 2 | Shaders, câmera e chão | Feita |
| 3 | Carregamento com Assimp | Feita |
| 4 | Cena por arquivo e skybox | Feita |
| 5 | Iluminação | |
| 6 | Colisão e limites | |
| 7 | Interação e áudio | |
| 8 | Passeio dos animais | |
| 9 (opcional) | Animação esquelética | |

## Organização do código

| Pasta | Conteúdo |
| --- | --- |
| `src/main.cpp` | Loop principal: entrada, atualização e desenho |
| `src/Config.h` | Constantes ajustáveis (tamanho da janela, cores, velocidades, caminhos dos assets) |
| `src/core/` | `Window` (janela e contexto OpenGL), `Input` (teclado e mouse), `Time` (deltaTime e FPS), `Paths` (caminhos dos arquivos do projeto) |
| `src/render/` | `Shader` (compila os shaders), `Texture` (carrega imagens), `Mesh` (triângulos na placa de vídeo), `Model` (lê glTF/FBX/OBJ com o Assimp; cubo se faltar), `Skybox` (céu com foto 360°) |
| `src/scene/` | `Camera` (câmera em primeira pessoa), `Entity` (modelo com posição, giro e escala), `Scene` (lê o `scene.txt`) |
| `shaders/` | `basic` (cor com textura, cor do material e cor por vértice) e `skybox` (converte a direção do olhar em coordenadas da foto 360°) |
| `assets/` | `scene.txt` e os modelos, texturas e sons baixados pela equipe |
| `external/glad/` | Carregador das funções do OpenGL, gerado pelo glad |

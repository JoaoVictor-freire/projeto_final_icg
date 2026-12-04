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

A câmera não atravessa construções, cercas, árvores, pedras e animais, e não sai do terreno de 100 × 100. Para a colisão, cada objeto vira uma fileira de círculos no chão; objetos com menos de 0,7 de altura (alfaces, abóboras) não bloqueiam a passagem.

## Editar a fazenda

A fazenda é montada a partir de [assets/scene.txt](assets/scene.txt), um objeto por linha:

```text
# tipo   modelo                       x    y    z    rotY  escala
objeto   models/village/Stable.obj   10    0  -28    0     3
vaca     models/animals/Cow.fbx     -23    0  -13   30     0.0031
```

- `tipo`: `objeto` para o cenário, ou o nome do animal (`vaca`, `porco`, `ovelha`, `cavalo`, `lhama`).
- `modelo`: arquivo dentro de `assets/`. Cada arquivo é carregado uma única vez, mesmo que apareça em várias linhas.
- `x y z`: posição. O terreno vai de -50 a 50 em X e em Z; `y = 0` é o chão. A câmera começa em (0, 1,7, 0) olhando para -Z.
- `rotY`: giro em graus em torno do eixo vertical. `escala`: multiplica o tamanho do modelo.

Basta salvar o arquivo e abrir o programa de novo, sem recompilar. Linhas com erro são avisadas no console com o número da linha. Ao carregar cada modelo, o console mostra o tamanho dele no arquivo, o que ajuda a escolher a escala.

### Testes

A lógica que não depende de janela (por enquanto, a colisão) tem testes automáticos:

```sh
cmake --build build -j
ctest --test-dir build --output-on-failure
```

### Opções da linha de comando

Úteis para testar e para tirar fotos da cena para o relatório:

```sh
./build/fazenda --camera 0 45 32 -90 -50    # câmera em x y z, yaw e pitch (graus): vista de cima
./build/fazenda --scene outra_cena.txt       # usa outro arquivo de cena
```

## Assets

Todos os assets já estão no repositório, com autor e licença em [CREDITS.md](CREDITS.md). Se um arquivo faltar, o programa avisa no console e usa um substituto: um cubo magenta no lugar do modelo, um xadrez verde no lugar da grama ou um céu azul liso no lugar da foto 360°.

| Pasta | Conteúdo | Formato |
| --- | --- | --- |
| `assets/models/animals/` | Vaca, porco, ovelha, cavalo e lhama | FBX (traz as animações) |
| `assets/models/village/` | Casa, celeiro (`Stable`), moinho, poço, carroça, feno, barris e cerca | OBJ + MTL |
| `assets/models/crops/` | Milho, abóbora e alface | OBJ + MTL |
| `assets/models/nature/` | Macieira, laranjeira, arbusto e pedras | OBJ + MTL |
| `assets/textures/` | `ground.jpg` (grama) e `sky.hdr` (foto 360° do céu) | JPG e HDR |

Diferenças em relação à lista do [IMPLEMENTACAO.md](IMPLEMENTACAO.md):

- Os pacotes do itch.io e do Kenney não têm link direto de download, então foram trocados por pacotes da própria Quaternius no OpenGameArt, também CC0. Os animais são o mesmo pacote. As construções e a cerca vêm do Medieval Village Pack, e as árvores e arbustos vêm do Crops Pack, porque o pacote de natureza antigo da Quaternius vem sem as cores dos materiais.
- Galinha e pato (Vertexcat) não entraram por falta de link direto. Podem ser acrescentados depois: basta colocar os arquivos em `assets/models/` e incluir linhas no `scene.txt`.
- Os modelos estáticos usam OBJ, que não precisa de conversão, e os animais usam FBX, por causa das animações. Por isso não foi preciso converter nada no Blender.

Os caminhos da textura do chão, do céu e do `scene.txt` ficam em `src/Config.h`.

## Andamento

| Etapa | Entrega | Situação |
| --- | --- | --- |
| 1 | CMake, janela e loop | Feita |
| 2 | Shaders, câmera e chão | Feita |
| 3 | Carregamento com Assimp | Feita |
| 4 | Cena por arquivo e skybox | Feita |
| 5 | Iluminação | Feita |
| 6 | Colisão e limites | Feita |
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
| `src/scene/` | `Camera` (câmera em primeira pessoa), `Entity` (modelo com posição, giro, escala e círculos de colisão), `Scene` (lê o `scene.txt`), `Collision` (círculos no plano XZ e limites do terreno) |
| `tests/` | Testes automáticos da colisão (`ctest`) |
| `shaders/` | `basic` (Blinn-Phong com sol direcional, luz ambiente do céu e do chão, textura, cor do material e cor por vértice, correção de gama) e `skybox` (converte a direção do olhar em coordenadas da foto 360°) |
| `assets/` | `scene.txt` e os modelos, texturas e sons baixados pela equipe |
| `external/glad/` | Carregador das funções do OpenGL, gerado pelo glad |

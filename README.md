# Fazenda 3D

Fazenda 3D low poly em C++17 e OpenGL 3.3 Core, percorrida com WASD e mouse, onde o usuário interage com animais. Projeto final da disciplina de Introdução à Computação Gráfica.

O plano completo (requisitos, arquitetura e etapas) está em [IMPLEMENTACAO.md](IMPLEMENTACAO.md).

## Requisitos

- Compilador com C++17
- CMake 3.16 ou mais novo
- Placa de vídeo com OpenGL 3.3
- Internet na primeira configuração: o CMake baixa as dependências sozinho

| Sistema | O que instalar |
| --- | --- |
| macOS | `xcode-select --install` e `brew install cmake` |
| Ubuntu/Debian | `sudo apt install build-essential cmake libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev` |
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

## Assets

Os assets são baixados à mão e colocados na pasta indicada. Enquanto um arquivo faltar, o programa avisa no console e usa um substituto. Ao adicionar um asset, registre autor, link e licença em [CREDITS.md](CREDITS.md).

| Arquivo esperado | Onde baixar | Como preparar | Substituto |
| --- | --- | --- | --- |
| `assets/textures/ground.jpg` | [ambientCG Grass001](https://ambientcg.com/view?id=Grass001) (CC0), opção 1K-JPG | Extraia o `.zip` e renomeie o arquivo que termina em `_Color.jpg` | Xadrez verde |

Os nomes e caminhos ficam em `src/Config.h`; para usar outro arquivo, mude a constante lá.

## Andamento

| Etapa | Entrega | Situação |
| --- | --- | --- |
| 1 | CMake, janela e loop | Feita |
| 2 | Shaders, câmera e chão | Feita |
| 3 | Carregamento com Assimp | |
| 4 | Cena por arquivo e skybox | |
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
| `src/render/` | `Shader` (compila os shaders), `Texture` (carrega imagens), `Mesh` (triângulos na placa de vídeo) |
| `src/scene/` | `Camera` (câmera em primeira pessoa) |
| `shaders/` | `basic.vert` e `basic.frag`: posição na tela e cor com textura, cor do material e cor por vértice |
| `assets/` | Modelos, texturas e sons baixados pela equipe |
| `external/glad/` | Carregador das funções do OpenGL, gerado pelo glad |

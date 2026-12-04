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
| Esc | Fecha o programa |

O título da janela mostra o FPS atual.

## Andamento

| Etapa | Entrega | Situação |
| --- | --- | --- |
| 1 | CMake, janela e loop | Feita |
| 2 | Shaders, câmera e chão | |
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
| `src/Config.h` | Constantes ajustáveis (tamanho da janela, cores, velocidades) |
| `src/core/` | `Window` (janela e contexto OpenGL), `Input` (teclado e mouse), `Time` (deltaTime e FPS) |
| `external/glad/` | Carregador das funções do OpenGL, gerado pelo glad |

# Fazenda 3D em OpenGL: documento de implementação

Dec 4, 2026 · @João Victor

## Visão geral

Construir em C++ uma fazenda 3D low poly, percorrida com WASD e mouse, onde o usuário interage com animais. É o projeto de uma equipe para a disciplina de Introdução à Computação Gráfica.

**Premissas a confirmar com a disciplina:** C++17 e OpenGL 3.3 Core com shaders, sem `glBegin`/`glEnd`.

| Necessidade | Ferramenta |
| --- | --- |
| Build | CMake 3.16+ com FetchContent |
| Janela e entrada | GLFW |
| Funções OpenGL | GLAD (3.3 Core) |
| Matemática | GLM |
| Modelos | Assimp |
| Texturas | stb\_image |
| Áudio | miniaudio |

**Fora do escopo:** multiplayer, física completa, inventário, sistema de plantio e uso de game engines.

## Estrutura e arquitetura

Cada responsabilidade fica em um módulo próprio, para a equipe trabalhar em paralelo.

```text
fazenda/
  CMakeLists.txt
  README.md
  CREDITS.md
  src/
    main.cpp
    core/      Window, Input, Time
    render/    Shader, Texture, Mesh, Model, Skybox
    scene/     Camera, Entity, Animal, Scene
    audio/     AudioSystem
    anim/      Animator, Bone (etapa opcional)
  shaders/     basic, skybox, skinned (.vert/.frag)
  assets/      models/ textures/ sounds/
```

- `Entity`: modelo, posição, rotação, escala e raio de colisão.
- `Animal`: herda de `Entity`; tem nome, som, estado (`Idle`, `Walk`, `Reacting`) e `interact()`.
- `Scene`: lista de entidades, carregada de `assets/scene.txt`, uma por linha: `tipo modelo x y z rotY escala`.
- Loop: ler entrada, atualizar com `deltaTime`, desenhar cenário, animais e skybox.

## Requisitos

Os valores abaixo são pontos de partida e devem ficar em constantes fáceis de ajustar.

| Item | Comportamento |
| --- | --- |
| Movimento | WASD no plano XZ, 5 unidades/s; Shift dobra a velocidade |
| Câmera | Mouse gira; altura fixa de 1,7; pitch limitado a ±89° |
| Teclas | E interage; Esc fecha |
| Colisão | Círculos no plano XZ; a câmera não atravessa animais nem construções |
| Limites | A câmera não sai do terreno de 100 × 100 unidades |
| Interação | Animal mais próximo a até 3 unidades e dentro de 30° da mira |
| Reação | Vira para a câmera, toca o som e pula por 1 s; ignora novo E nesse período |
| Aviso | Título da janela mostra "E: interagir com \<animal>" |
| Passeio | Animais alternam parado e andando dentro de uma área própria |
| Iluminação | Phong ou Blinn-Phong com uma luz direcional (sol) e luz ambiente |
| Materiais | Suporte a textura, cor de material e cor por vértice |
| Cenário | Chão com textura repetida, skybox, celeiro, cercas, árvores e plantações |
| Desempenho | Meta de 60 FPS; cada modelo é carregado uma única vez |

## Assets e licenças

A equipe baixa os arquivos manualmente para `assets/`; os pacotes ainda não foram testados.

| Asset | Uso | Licença |
| --- | --- | --- |
| [Quaternius Animated Farm Animals](https://quaternius.itch.io/lowpoly-animated-animals) | Animais principais (FBX, OBJ, Blend) | CC0 |
| [Vertexcat Farm Animals Set](https://vertexcat.itch.io/farm-animals-set) | Galinha e pato (cores por vértice) | CC0 |
| [Quaternius Farm Buildings](https://quaternius.itch.io/lowpoly-farm-buildings) | Construções | CC0 |
| [Quaternius Crops Pack](https://opengameart.org/content/lowpoly-crops-pack) | Plantações | CC0 |
| [Kenney Nature Kit](https://kenney.nl/assets/nature-kit) | Árvores, pedras, folhagens | CC0 |
| [Poly Haven Farm Field](https://polyhaven.com/a/farm_field) | Céu | CC0 |
| [OpenGameArt Farm Animals](https://opengameart.org/content/farm-animals) | Sons dos animais | CC-BY-SA 3.0, exige crédito |

- A textura do chão ainda precisa ser escolhida.
- Preferir glTF (`.glb`), exportado pelo Blender a partir de FBX ou Blend. OBJ serve só para modelos estáticos.
- Registrar autor, link e licença de cada arquivo em `CREDITS.md`.
- Se um asset faltar, o programa avisa no console e desenha um cubo no lugar.

## Etapas e critérios de aceite

Implementar na ordem; cada etapa deve compilar e rodar antes da próxima.

| Etapa | Entrega | Aceite |
| --- | --- | --- |
| 1 | CMake, janela e loop | Janela abre com cor de fundo e fecha com Esc |
| 2 | Shaders, câmera e chão | WASD e mouse funcionam sobre o chão texturizado |
| 3 | Carregamento com Assimp | Um modelo aparece com cor ou textura correta; cubo se faltar |
| 4 | Cena por arquivo e skybox | Editar `scene.txt` muda a fazenda sem recompilar |
| 5 | Iluminação | Faces voltadas para o sol ficam mais claras |
| 6 | Colisão e limites | Câmera não atravessa objetos nem sai do terreno |
| 7 | Interação e áudio | E perto de um animal gera a reação e o som |
| 8 | Passeio dos animais | Animais andam sem sair da própria área |
| 9 (opcional) | Animação esquelética | Idle e Walk tocam conforme o estado |

Para a etapa 9, seguir o [tutorial do LearnOpenGL](https://learnopengl.com/Guest-Articles/2020/Skeletal-Animation) e conferir antes quais animações os arquivos realmente trazem.

## Instruções para o Claude Code

Exporte este documento em Markdown, salve como `IMPLEMENTACAO.md` na pasta do projeto e envie o prompt abaixo.

```text
Leia IMPLEMENTACAO.md e implemente o projeto.

Regras:
1. Antes de codar, verifique compilador, CMake, Python (usado para gerar o GLAD)
   e suporte a OpenGL 3.3. Informe o que faltar.
2. Faça uma etapa por vez, na ordem do documento. Compile, rode quando possível,
   diga como testar e espere minha confirmação antes da próxima.
3. Fixe as versões das dependências no CMake.
4. Não invente arquivos de assets: liste o que devo baixar e onde colocar.
   Até lá, use cubos como substitutos.
5. Código simples e comentado em português, para a equipe conseguir explicar.
6. Mantenha README.md (como compilar e controles) e CREDITS.md atualizados.
7. Se uma premissa do documento não funcionar, explique e proponha alternativa.

Comece pela etapa 1.
```

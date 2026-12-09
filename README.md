# Fazenda 3D

Fazenda 3D low poly em C++17 e OpenGL 2.1 (pipeline fixo), percorrida com WASD e mouse, onde o usuário interage com animais e explora o interior das construções. Projeto final da disciplina de Introdução à Computação Gráfica.

![Vista geral da fazenda de dia com sombras projetadas no chão e neblina](docs/fazenda-dia.jpg)

| Curral com animais animados e sombras planas | Noite com lanterna Spotlight (`J` + `F`) |
| --- | --- |
| ![Curral com animais animados](docs/fazenda-curral.jpg) | ![Cena noturna com lanterna Spotlight](docs/fazenda-noite-lanterna.jpg) |
| **Porta da casa aberta com `E`** | **Interior da casa à noite, iluminado pelo lampião (Point Light)** |
| ![Porta da casa aberta, com o interior à mostra](docs/fazenda-porta-aberta.jpg) | ![Quarto da casa à noite com cama, tapete e mesa](docs/fazenda-interior-noite.jpg) |
| **Pôr do sol com sombras longas (`J`)** | **Modo wireframe (`V`)** |
| ![Fazenda no pôr do sol com sombras planas compridas](docs/fazenda-por-do-sol.jpg) | ![Animais e casa desenhados só com as arestas dos triângulos](docs/fazenda-wireframe.jpg) |

## Vídeo de demonstração

[![Vídeo de demonstração da fazenda](docs/fazenda-video-capa.jpg)](docs/fazenda-video.mp4)

O projeto implementa as 9 etapas do plano original ([IMPLEMENTACAO.md](IMPLEMENTACAO.md)), incluindo a 9, que era opcional. Também tem recursos extras de Computação Gráfica: portas articuladas com interiores mobiliados e iluminados por Point Lights, sombras planas projetadas no chão com stencil buffer, ciclo solar, lanterna Spotlight, neblina linear, passeio de câmera por curva Catmull-Rom e modo wireframe.

## Equipe

| Integrante | Responsabilidade principal |
| --- | --- |
| João Victor Freire | Base do projeto e etapas 1 a 7: build, janela, câmera, carregamento de modelos, cena por arquivo, céu, iluminação, colisão, interação e áudio; escolha e preparação dos assets |
| Ralf Ferreira | Etapas 8 e 9 (passeio e animação esquelética), conversão da renderização para o OpenGL 2.1 com pipeline fixo e extras gráficos: sombras, ciclo solar, lanterna, neblina, curva Catmull-Rom, wireframe e otimizações de renderização |
| Vinicius Fernandes | Portas articuladas, interiores das construções (versões abertas, mobília e colisão oca) e luzes pontuais dos lampiões |

O detalhamento está em [O que cada integrante fez](#o-que-cada-integrante-fez) e em [Dificuldades e soluções](#dificuldades-e-soluções).

## Como rodar

### 1. Instalar as ferramentas

| Sistema | O que instalar |
| --- | --- |
| macOS | `xcode-select --install` e `brew install cmake` |
| Ubuntu/Debian | `sudo apt install build-essential cmake zlib1g-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev` |
| Windows | Visual Studio 2022 com a carga "Desenvolvimento para desktop com C++" (já traz o CMake) |

É preciso um compilador com C++17, CMake 3.16 ou mais novo e suporte a OpenGL 2.1 (pipeline fixo). O projeto usa o OpenGL do sistema via `src/render/GL.h`, sem carregador externo.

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

No Windows, o executável fica em `build\Debug\fazenda.exe`, ou em `build\Release\fazenda.exe` na versão otimizada. O programa acha `assets/` sozinho, de qualquer pasta.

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
10. **Sombras:** construções, cercas, árvores e animais projetam sombra plana sobre o chão (`y = 0`), com stencil buffer para evitar duplo escurecimento em áreas sobrepostas; a sombra dos animais acompanha a animação e é omitida à noite.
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
| 1 | CMake com dependências baixadas pelo FetchContent (versões e hashes fixos), janela GLFW com OpenGL 2.1 (pipeline fixo) e stencil de 8 bits, loop com deltaTime e FPS no título | João Victor; Ralf (OpenGL 2.1) | `CMakeLists.txt`, `src/core/`, `src/main.cpp` |
| 2 | Câmera em primeira pessoa (WASD no plano XZ a 5 unidades/s, Shift dobra, pitch limitado a ±89°, altura 1,7) e chão de 100 × 100 subdividido em malha (`Mesh::createGridPlane`) com textura repetida | João Victor; Ralf (grade do chão) | `src/render/GL.h`, `Texture`, `Mesh`, `src/scene/Camera` |
| 3 | Leitura de glTF/FBX/OBJ com o Assimp: cor do material, cor por vértice e textura (embutida ou em arquivo); cubo magenta quando o arquivo falta | João Victor | `src/render/Model` |
| 4 | Cena lida de `assets/scene.txt`, com cache de modelos, e céu em esfera UV (48 × 24) com foto 360° (`sky.hdr` lida em 8 bits via `stb_image`) | João Victor; Ralf (céu em esfera) | `src/scene/Scene`, `Entity`, `src/render/Skybox` |
| 5 | Iluminação do pipeline fixo (Gouraud por vértice) com sol direcional (`GL_LIGHT0`), luz ambiente global (`GL_LIGHT_MODEL_AMBIENT`), brilho especular separado (`GL_SEPARATE_SPECULAR_COLOR`) e materiais (`GL_COLOR_MATERIAL`) | João Victor; Ralf (pipeline fixo) | `src/main.cpp`, `src/render/Model`, `src/Config.h` |
| 6 | Colisão com círculos no plano XZ (vários por objeto comprido, sem frestas nas cercas; objetos com menos de 0,7 de altura não bloqueiam), em passos de até 0,1, e limite do terreno | João Victor | `src/scene/Collision`, `Entity`, `main.cpp` |
| 7 | Animais com nome, som e estado; E interage com o animal mais próximo a até 3 unidades e 30° da mira; o animal vira para a câmera, pula e toca o som com o miniaudio; aviso no título | João Victor | `src/scene/Animal`, `Interaction`, `src/audio/AudioSystem`, `src/core/Input` |
| 8 | Passeio autônomo: parado de 2 a 5 s (sorteado), depois anda a 1 unidade/s até um ponto sorteado num círculo de raio 3 em volta da posição inicial; a reação tem prioridade sobre o passeio; animais não se sobrepõem | Ralf | `src/scene/Wander`, `Animal`, `src/Config.h` |
| 9 | Animação esquelética com skinning na CPU (buffers pré-alocados e reutilizados a cada quadro): ossos, pesos (até 4 por vértice) e clipes lidos do FBX sem `PreTransformVertices`; quadros-chave interpolados (linear e slerp); cada animal tem o seu `Animator`; Idle parado, Walk andando (Idle para quem não tem Walk) e Jump uma vez na reação | Ralf | `src/anim/`, `src/render/SkinnedMesh`, `SkinnedModel` |
| Conversão | Renderização passada do OpenGL 3.3 Core com shaders para o OpenGL 2.1 com pipeline fixo, como pedido pela disciplina: vertex arrays com `glDrawElements` no lugar de VAO/VBO, pilha de matrizes, `glLight`/`glMaterial` no lugar do shader de Blinn-Phong, `glFog`, sombras planas no lugar do Shadow Mapping, skinning na CPU e céu em esfera texturizada | Ralf | `src/render/`, `src/main.cpp`, `CMakeLists.txt` |
| Extra | Sombras planas projetadas no chão com stencil buffer, ciclo solar, lanterna Spotlight (`GL_LIGHT1`), neblina linear (`GL_FOG`), passeio de câmera por curva Catmull-Rom, wireframe e opção `--screenshot` | Ralf | `src/main.cpp`, `src/scene/DayCycle`, `src/scene/Spline` |
| Extra | Portas articuladas na dobradiça, construções abertas com interior, mobília, colisão oca e Point Lights nos lampiões (`GL_LIGHT2`..`GL_LIGHT5`) | Vinicius | `src/scene/Door`, `BuildingCollision.h`, `tools/`, `assets/models/interior/` |
| Extra | Opções `--scene` e `--camera` e testes automáticos (`ctest`) | João Victor | `src/main.cpp`, `tests/` |

## O que cada integrante fez

### João Victor Freire: base do projeto e etapas 1 a 7

- **Repositório e build:** CMake com todas as dependências (GLFW, GLM, stb_image, Assimp e miniaudio) baixadas pelo FetchContent, com versões e hashes fixos, para todos compilarem a mesma coisa no macOS, no Linux e no Windows.
- **Janela, câmera e chão:** janela GLFW e loop com deltaTime (feitos em OpenGL 3.3 Core e depois adaptados pelo Ralf ao OpenGL 2.1), câmera em primeira pessoa com mouse e WASD e chão com textura repetida.
- **Modelos e cena:** carregamento de modelos com o Assimp (cores de material, cores por vértice e texturas), cubo substituto para arquivos faltando, `assets/scene.txt` com cache de modelos e céu com foto 360°.
- **Iluminação:** primeira versão da iluminação, em Blinn-Phong com sol direcional e luz ambiente do céu e do chão, com as cores e a direção do sol em `src/Config.h`. Na conversão para o pipeline fixo, o Ralf refez a iluminação com `glLight` e `glMaterial`, reaproveitando esses valores.
- **Colisão:** objetos viram fileiras de círculos no chão, a câmera desliza ao longo deles e não sai do terreno.
- **Interação e áudio:** classe `Animal`, escolha do animal na mira, reação (giro e pulo), sons com o miniaudio e aviso no título.
- **Assets:** busca de pacotes com licença livre, escolha, conversão (sons de OGG para WAV) e montagem da fazenda no `scene.txt` com as escalas medidas.
- **Ferramentas de teste:** opções `--scene` e `--camera` e os primeiros testes automáticos (colisão e interação).

### Ralf Ferreira: etapas 8 e 9, conversão para o pipeline fixo e extras gráficos

- **Conversão para o pipeline fixo:** a disciplina pediu o OpenGL 2.1 com pipeline fixo, como nas atividades práticas, e o projeto estava em OpenGL 3.3 Core com shaders. Toda a renderização foi reescrita: vertex arrays com `glDrawElements`, pilha de matrizes, `glLight` e `glMaterial`, `glFog`, céu em esfera texturizada, chão em grade e remoção do GLAD e dos shaders. A lógica (câmera, cena, colisão, interação, áudio e animação) continuou a mesma.
- **Etapa 8 (passeio):** módulo `Wander` com sorteio uniforme de destinos dentro do círculo de cada animal, pausas de duração sorteada, separação entre animais e parada quando o animal esbarra em um obstáculo.
- **Etapa 9 (animação esquelética):** `Bone`, `Animation`, `Animator`, `SkinnedMesh` (skinning na CPU com buffers pré-alocados) e `SkinnedModel`; Idle, Walk e Jump conforme o estado; crossfade de 0,2 s entre clipes; balanço procedural para os animais sem clipe de Walk.
- **Extras gráficos:** sombras planas projetadas no chão com stencil buffer, ciclo solar (`J`/`K`), lanterna Spotlight (`F`), neblina linear (`GL_FOG`), passeio de câmera pela curva Catmull-Rom (`C`) e wireframe (`V`).
- **Desempenho:** reutilização de buffers pré-alocados no skinning em CPU (sem alocação por quadro) e colisão estática calculada uma única vez, mantendo o jogo rodando suavemente a 60 FPS com VSync.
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
| No CMake 4, o `CMakeLists.txt` antigo do GLM gerava avisos de versão obsoleta a cada configuração | Como o GLM só tem cabeçalhos, o projeto baixa o GLM sem executar o CMake dele (`SOURCE_SUBDIR`) e só aponta a pasta de includes |
| A zlib que vem com o Assimp não compila com o SDK recente do macOS (uma macro troca `fdopen` por `NULL`), e o código do Assimp gera milhares de avisos | No macOS e no Linux, o Assimp usa a zlib do sistema; no Windows, a que vem com ele. Os avisos foram desligados só no alvo do Assimp, para não esconder os do nosso código |
| Os pacotes de modelos do plano original (itch.io e Kenney) não têm link direto de download | Foram usados pacotes equivalentes da Quaternius no OpenGameArt, também CC0 (ver [Origem dos modelos e assets](#origem-dos-modelos-e-assets)) |
| O pacote de natureza antigo da Quaternius vem com todos os materiais em cinza (as cores se perderam na exportação para OBJ e FBX) | Árvores e arbustos foram trocados pelas árvores frutíferas e pelo arbusto do Crops Pack, que têm as cores corretas |
| Os FBX dos animais estão em centímetros: a vaca carregava com mais de 9 metros de comprimento | Escala de cerca de 0,003 no `scene.txt`, calculada a partir do tamanho que o programa mostra no console ao carregar cada modelo |
| Ao ganhar o foco da janela, o GLFW recentraliza o cursor, e esse salto girava a câmera | O movimento do mouse é ignorado enquanto a janela está sem foco e no quadro em que o foco volta |
| Cercas finas: um círculo só não cobria o objeto, e em quadros lentos a câmera podia atravessá-las | Objetos compridos viram uma fileira de círculos, e o movimento da câmera é dividido em passos de no máximo 0,1 unidade, com testes automáticos que tentam atravessar a cerca e a junção entre dois pedaços |
| O brilho especular deixava uma mancha esbranquiçada na grama quando se olhava na direção do sol | Brilho especular zerado só no chão |

### Etapas 8 e 9, conversão e extras gráficos (Ralf)

| Dificuldade | Solução |
| --- | --- |
| O projeto estava em OpenGL 3.3 Core com shaders, mas a disciplina pediu o OpenGL 2.1 com pipeline fixo, como nas atividades práticas | Renderização reescrita com vertex arrays, pilha de matrizes, `glLight`/`glMaterial` e `glFog`; Shadow Mapping trocado por sombras planas e skinning levado para a CPU. Como a lógica já era separada do OpenGL, câmera, cena, colisão, interação e testes não mudaram |
| Na iluminação Gouraud (por vértice) do pipeline fixo, um chão com apenas 2 triângulos não recebia corretamente o cone da lanterna nem a luz dos lampiões | O terreno foi subdividido em uma malha regular (`Mesh::createGridPlane`) para oferecer vértices suficientes ao cálculo de iluminação |
| O carregador estático (`Model`) usa `aiProcess_PreTransformVertices`, que aplica as transformações nos vértices e descarta ossos e animações | Caminho separado para os animais (`SkinnedModel` + `src/anim/`), mantendo a mesma escala e orientação do `scene.txt`; validado por testes que comparam as caixas envolventes dos 5 FBX nos dois caminhos |
| O clipe `Jump` dos FBX já sobe o corpo do animal; somado ao pulo feito em código na etapa 7, causava um pulo duplo | Animais animados tocam uma vez o clipe `Jump`; o pulo em código ficou só para quando o modelo animado não carrega |
| Porco, ovelha e lhama não têm clipe de Walk no arquivo | Eles passeiam com a Idle e um balanço procedural (pequena subida e inclinação lateral) enquanto andam |
| Trocar de clipe (Idle ↔ Walk) de uma vez dava um salto visível na pose | Crossfade de 0,2 s entre os clipes, interpolando posição e escala linearmente e rotação com slerp em quatérnios |
| Animais do mesmo curral podiam ficar um dentro do outro durante o passeio | Separação no plano XZ que afasta os animais sobrepostos sem tirá-los da área de cada um, e parada da caminhada ao esbarrar em obstáculo |
| Sombras planas projetadas em `y = 0` causavam z-fighting com a grama, podiam vazar para fora do chão e escureciam duas vezes em áreas sobrepostas | `glPolygonOffset(-2, -2)`, escrita de profundidade desligada, `glColorMask` preservando o alpha e stencil buffer (`GL_EQUAL` + `GL_INCR`) restringindo o desenho ao terreno |
| No skinning em CPU, alocar novos vetores de vértices e normais deformadas a cada quadro pesaria no loop principal | `SkinnedMesh` pré-aloca e reutiliza os buffers `skinnedPositions_` e `skinnedNormals_`, e a colisão estática é calculada uma única vez |

### Portas e interiores (Vinicius)

| Dificuldade | Solução |
| --- | --- |
| As construções da Quaternius são fechadas, sem interior, e a porta faz parte da malha da parede | Script em Python que gera versões abertas (`*_Open.obj`): remove as 11 partes da folha da porta, recorta o vão e acrescenta piso e revestimento interno, sem alterar os arquivos originais |
| A porta precisava girar em torno da dobradiça, e não do centro do modelo | A folha da porta é salva separada (`*_Door.obj`) com a origem local no eixo da dobradiça, de modo que uma rotação em Y a abre para dentro |
| Por dentro, apareciam as costas ocas dos tijolos, vigas e batentes externos, e o piso brigava com o terreno (z-fighting) | Revestimento interno nas paredes e no teto do térreo, e piso interno levemente acima do chão (y = 0,02 local) |
| A colisão por círculos tratava cada construção como um bloco maciço, impedindo a entrada | Paredes ocas descritas como caixas no plano XZ (`BuildingCollision.h`), com o vão da porta livre, e colisão da folha da porta enquanto ela ainda cobre o vão |
| Mirar na porta tinha de funcionar de fora e de dentro da construção, inclusive no moinho, que está girado -30° | O ponto de mira é o centro da folha da porta, que acompanha o giro atual; as posições das dobradiças foram calculadas no sistema local de cada construção e convertidas para o mundo |
| Era preciso mobília no mesmo estilo e com as mesmas cores da vila | Móveis gerados por script, com normais por face e paleta de cores em valores lineares igual à dos `.mtl` da Quaternius |
| Os interiores ficavam escuros, principalmente à noite | Point Lights nos lampiões, com atenuação quadrática forte para iluminar só o cômodo (até 4 luzes em `GL_LIGHT2`..`GL_LIGHT5`) |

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

## Elementos de cada atividade prática usados no projeto

| Prática | Elementos usados no projeto | Onde |
| --- | --- | --- |
| Prática 01 — OpenGL básico | Contexto OpenGL 2.1, desenho de primitivas via `glDrawElements` com vertex arrays e double buffering (`Window::swapBuffers`) | `src/core/Window.cpp`, `src/render/Mesh.cpp` |
| Prática 02 — Visualização | Pilha de matrizes de projeção e visão (`glMatrixMode`, `glLoadMatrixf`, `glPushMatrix`/`glMultMatrixf`/`glPopMatrix`), câmera em primeira pessoa e transformações hierárquicas (dobradiça das portas e hierarquia de ossos) | `src/main.cpp`, `src/scene/Entity.cpp`, `src/scene/Camera.cpp`, `src/scene/Door.cpp`, `src/anim/Animator.cpp` |
| Prática 03 — Z-buffer e oclusão | Teste de profundidade (`GL_DEPTH_TEST`), controle de escrita no depth buffer (`glDepthMask`) para céu e sombras planas e stencil buffer (`GL_STENCIL_TEST`) | `src/main.cpp`, `src/render/Skybox.cpp` |
| Prática 04 — Iluminação | Sol direcional (`GL_LIGHT0`), lanterna spotlight (`GL_LIGHT1`) com cutoff/exponent/atenuação, luzes pontuais dos lampiões (`GL_LIGHT2`..`GL_LIGHT5`), materiais (`GL_COLOR_MATERIAL`, `glMaterialfv`) e sombreamento Gouraud | `src/main.cpp`, `src/render/Model.cpp` |
| Prática 05 — Texturas | Carga de texturas com `glTexImage2D`, mipmaps (`GL_GENERATE_MIPMAP`), repetição no chão (`GL_REPEAT`), `GL_MODULATE` e esfera panorâmica do céu | `src/render/Texture.cpp`, `src/render/Skybox.cpp` |
| Prática 06 — Curvas | Passeio automático de câmera em spline Catmull-Rom fechada | `src/scene/Spline.cpp`, `createTourPath` em `src/main.cpp` |

## Conceitos de Computação Gráfica aplicados por aula

| Aula / Tema | Conceito aplicado no projeto | Onde |
| --- | --- | --- |
| Aula 02 — Transformações Lineares | Matrizes de translação, rotação e escala (`modelMatrix`) aplicadas na pilha do pipeline fixo (`glPushMatrix`/`glMultMatrixf`/`glPopMatrix`), **rotação por pivô** nas portas articuladas (origem local no eixo vertical da dobradiça em `*_Door.obj`, interpolando o giro em Y), renormalização de normais (`GL_NORMALIZE`) e hierarquia de transformações nos ossos | `src/scene/Entity`, `src/scene/Door`, `src/anim/Animator`, `src/main.cpp` |
| Aula 03 — Luz e Cor | Cores dos materiais (`GL_COLOR_MATERIAL`), separação da componente especular (`GL_SEPARATE_SPECULAR_COLOR`) e combinação multiplicativa com texturas (`GL_MODULATE`) | `src/main.cpp`, `src/render/Texture`, `src/render/Model` |
| Aulas 05, 06 e 08 — Pipeline OpenGL e Visibilidade | OpenGL 2.1 (pipeline fixo) com vertex arrays em CPU (`glVertexPointer`, `glNormalPointer`, `glTexCoordPointer`, `glColorPointer`, `glDrawElements`), teste de profundidade (`GL_DEPTH_TEST` / Z-buffer), stencil buffer (`GL_STENCIL_TEST`) e visualização da rasterização em modo wireframe (`V`, `glPolygonMode(GL_LINE)`) | `src/core/Window`, `src/render/Mesh`, `src/main.cpp` |
| Aula 07 — Visualização 3D | Projeção perspectiva (`glm::perspective`), matriz de visualização (`glm::lookAt`), pilhas `GL_PROJECTION`/`GL_MODELVIEW` e câmera em primeira pessoa com `yaw`/`pitch` | `src/scene/Camera`, `src/main.cpp` |
| Aula 09 — Iluminação | Modelo de iluminação do pipeline fixo com múltiplas fontes: luz ambiente global (`GL_LIGHT_MODEL_AMBIENT`), luz direcional móvel (`GL_LIGHT0`, ciclo dia/pôr do sol/noite em `J`/`K`), **luzes pontuais omnidirecionais (Point Lights)** nos lampiões internos da Casa, Celeiro e Moinho (`GL_LIGHT2`..`GL_LIGHT5`, cor quente e atenuação `1 / (1 + 0,28 d + 0,32 d²)`) e Spotlight na câmera (`GL_LIGHT1`, tecla `F`) com cutoff de 22°, expoente 24 e atenuação `1 / (1 + 0,07 d + 0,017 d²)` | `src/main.cpp`, `src/scene/DayCycle`, `src/scene/Scene` |
| Aula 10 — Sombreamento e Sombras | Sombreamento por vértice (Gouraud, com iluminação nos dois lados via `GL_LIGHT_MODEL_TWO_SIDE`) e sombras planas projetadas sobre o chão (`y = 0`) por matriz direcional, com alpha blending, `glPolygonOffset`, preservação do alpha em `glColorMask` e stencil buffer (`GL_EQUAL` + `GL_INCR`) para não duplicar o escurecimento; omitidas à noite (`shadowStrength == 0`) | `src/main.cpp`, `Scene::drawGeometry` |
| Aula 11 — Texturas e Atmosfera | Mapeamento UV com repetição no terreno (`GL_REPEAT`), mipmaps (`GL_GENERATE_MIPMAP`), leitura de texturas embutidas e externas via `stb_image` (`GL_RGBA`, `GL_MODULATE`), esfera UV 48 × 24 para o céu 360° (`sky.hdr` em 8 bits, visão só com rotação e escrita de profundidade desligada) e neblina linear (`glEnable(GL_FOG)`, `GL_LINEAR` entre `kFogStart` = 42 e `kFogEnd` = 115) | `src/render/Texture`, `src/render/Skybox`, `src/main.cpp` |
| Aula 12 — Curvas Paramétricas | Spline cúbica fechada de Catmull-Rom com 8 pontos de controle em 3D guiando o tour automático da câmera (`C`) sobre a fazenda | `src/scene/Spline`, `src/main.cpp` |
| Aula 13 — Volumes Envolventes | Caixas envolventes (AABB) dos modelos convertidas em círculos de colisão no plano XZ, decomposição em paredes ocas (`BuildingCollision.h`) com colisão dinâmica nas folhas das portas (`Door::blocksPassage`) e limites do terreno | `src/scene/Collision`, `src/scene/BuildingCollision.h`, `src/scene/Door`, `src/scene/Entity` |
| Aula 14 — Animação | Keyframing com busca binária, interpolação linear (posição/escala) e esférica (`glm::slerp` em quaternions), skinning na CPU com buffers reutilizados de até 4 ossos por vértice, crossfade de 0,2 s entre clipes e comportamento autônomo com separação no curral | `src/anim/`, `src/render/SkinnedMesh`, `src/render/SkinnedModel`, `src/scene/Wander` |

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
3. `SkinnedMesh::computeSkinning` mistura na CPU as matrizes dos até 4 ossos de cada vértice pelos pesos, grava as posições e normais deformadas nos buffers pré-alocados (`skinnedPositions_` e `skinnedNormals_`) e envia o resultado com `glDrawElements`.

Detalhes dos arquivos: a raiz é a identidade; o nó `Armature` tem escala 100 e gira -90° em X (Blender com Z para cima); a malha da ovelha tem escala 65,5 e giro de 180° em X. As matrizes `offset` já incluem essas transformações, então não há correção manual.

O clipe Jump já faz o corpo subir e descer. Por isso, nos animais animados, a reação não move mais o animal em Y (seria um pulo duplo): ela dura uma vez o clipe Jump (1,1 a 1,7 s). Se o modelo animado não carregar, o animal usa o `Model` estático (ou o cubo magenta) e volta aos pulinhos feitos em código, com `kReactionDuration`.

## Possíveis melhorias

- **Iluminação por fragmento:** no pipeline fixo, o sombreamento é por vértice (Gouraud), o que deixa o cone da lanterna e o brilho especular dependentes da subdivisão das malhas; iluminação por fragmento traria bordas de luz bem mais nítidas.
- **Sombras em superfícies 3D e auto-sombreamento:** as sombras planas atuais são projetadas apenas sobre o plano do chão (`y = 0`), sem cobrir paredes, telhados nem outros objetos.
- **Skinning na GPU:** hoje a deformação dos vértices dos animais roda na CPU (`SkinnedMesh::computeSkinning`); mover esse cálculo para a GPU reduziria o custo ao escalar para muitos personagens.
- **Animação de andar para porco, ovelha e lhama:** editar os arquivos FBX no Blender para adicionar ciclos de `Walk` próprios (hoje esses três modelos só trazem `Idle` e `Jump`).
- **Colisão mais precisa em construções:** trocar os círculos de colisão de objetos retangulares por caixas orientadas (OBB) no plano XZ, para acompanhar os cantos exatos das paredes.
- **Áudio espacial 3D:** usar o posicionamento 3D do miniaudio para o som dos animais variar de volume e direção conforme a distância da câmera.

## Limitações conhecidas

- Galinha e pato (pacote Vertexcat) não entraram porque o pacote não tem link direto de download.
- A colisão por círculos é uma aproximação: nos cantos dos prédios e embaixo da copa das árvores, a câmera para um pouco antes ou um pouco depois da superfície real.
- No macOS, o OpenGL é considerado obsoleto pela Apple, mas funciona (o sistema entrega OpenGL 2.1 no perfil legado).

## Organização do código

| Pasta | Conteúdo |
| --- | --- |
| `src/main.cpp` | Loop principal: entrada, atualização (câmera, colisão, animais, interação), iluminação/neblina do pipeline fixo, sombras planas com stencil e desenho |
| `src/anim/` | Animação esquelética, sem OpenGL (por isso testada): `Bone` (quadros-chave e interpolação), `Animation` (hierarquia `NodeData`, `AnimationClip`, leitura de ossos e pesos), `Animator` (tempo do clipe e matrizes finais dos ossos) |
| `src/Config.h` | Constantes ajustáveis: janela, velocidades, câmera, luz, colisão, interação e caminhos dos assets |
| `src/core/` | `Window` (janela e contexto OpenGL 2.1 com stencil), `Input` (teclado e mouse), `Time` (deltaTime e FPS), `Paths` (caminhos dos arquivos do projeto) |
| `src/render/` | `GL.h` (cabeçalhos do OpenGL 2.1 do sistema), `Texture` (`GL_RGBA` com mipmaps via `GL_GENERATE_MIPMAP`, `GL_REPEAT` e `GL_MODULATE`), `Mesh` (vertex arrays em CPU com `glDrawElements` e grade do chão `createGridPlane`), `Model` (lê glTF/FBX/OBJ com o Assimp; cubo se faltar), `SkinnedMesh` e `SkinnedModel` (malhas com ossos e skinning na CPU com buffers reutilizados), `AssimpMaterial` (cor e textura dos materiais), `Skybox` (esfera UV 48 × 24 com foto 360°) |
| `src/scene/` | `DayCycle` (cor e direção do sol a partir da elevação), `Spline` (curva Catmull-Rom), `Camera` (primeira pessoa), `Entity` (modelo com posição, giro, escala e círculos de colisão), `Door` (porta articulada por pivô na dobradiça), `BuildingCollision` (paredes ocas das construções abertas), `Animal` (nome, som, estado, reação e animação), `Scene` (lê o `scene.txt`, cache de modelos e luzes dos lampiões), `Collision` (círculos e limites do terreno), `Interaction` (escolha do alvo na mira e giros), `Wander` (passeio autônomo) |
| `src/audio/` | `AudioSystem` (toca os sons com o miniaudio) |
| `tools/` | Scripts Python offline para gerar as construções abertas e as portas (`generate_open_buildings.py`), os móveis internos (`generate_interior_props.py`) e o som da porta (`generate_door_sound.py`) |
| `assets/` | `scene.txt`, modelos, texturas e sons |
| `tests/` | Testes automáticos (`ctest`) |

# Créditos

## Bibliotecas

| Biblioteca | Versão | Uso | Licença |
| --- | --- | --- | --- |
| [GLFW](https://www.glfw.org/) | 3.4 | Janela, contexto OpenGL, teclado e mouse | zlib/libpng |
| [glad](https://github.com/Dav1dde/glad) | 2.0.8 | Código gerado que carrega as funções do OpenGL 3.3 Core | (WTFPL ou CC0-1.0) e Apache-2.0 |
| [GLM](https://github.com/g-truc/glm) | 1.0.1 | Vetores e matrizes | MIT (ou Happy Bunny) |
| [stb_image](https://github.com/nothings/stb) | commit `6b5799b` | Leitura de imagens PNG, JPG e HDR | MIT ou domínio público |
| [Assimp](https://github.com/assimp/assimp) | 6.0.6 | Leitura de modelos glTF/GLB, FBX e OBJ | BSD-3-Clause |
| [miniaudio](https://github.com/mackron/miniaudio) | 0.11.26 | Áudio (sons dos animais e das portas) | Domínio público (Unlicense) ou MIT-0 |

## Assets

| Arquivos | Asset | Autor | Licença |
| --- | --- | --- | --- |
| `assets/textures/ground.jpg` | [Grass 001](https://ambientcg.com/view?id=Grass001) (mapa de cor, 1K) | ambientCG | CC0 |
| `assets/textures/sky.hdr` | [Farm Field](https://polyhaven.com/a/farm_field) (HDRI 4K) | Dimitrios Savva (foto) e Jarod Guest (processamento), Poly Haven | CC0 |
| `assets/models/animals/` | [LowPoly Animated Farm Animal Pack](https://opengameart.org/content/lowpoly-animated-farm-animal-pack) (Cow, Horse, Llama, Pig, Sheep) | Quaternius | CC0 |
| `assets/models/village/`, `assets/models/nature/Rock_*` | [LowPoly Medieval Village Pack](https://opengameart.org/content/lowpoly-medieval-village-pack) (versão de dezembro de 2020), incluindo variantes abertas (`*_Open.obj`) e folhas de porta (`*_Door.obj`) derivadas via `tools/generate_open_buildings.py` | Quaternius (originais) / Equipe do projeto (adaptação de interiores e portas) | CC0 |
| `assets/models/interior/` | Mobília e objetos internos low poly (`Bed`, `Table`, `Chair`, `Rug`, `Trough`, `Millstone`, `GrainSack`, `Lantern` e `interior.mtl`) gerados proceduralmente em `tools/generate_interior_props.py` | Equipe do projeto | CC0 |
| `assets/models/crops/`, `assets/models/nature/Apple_4`, `Orange_4`, `BushBerries_4` | [LowPoly Crops Pack](https://opengameart.org/content/lowpoly-crops-pack) (versão de janeiro de 2020) | Quaternius | CC0 |
| `assets/sounds/vaca.wav`, `porco.wav`, `ovelha.wav` | [Farm animals](https://opengameart.org/content/farm-animals) (Mudchute_cow_1, Mudchute_pig_1 e Mudchute_sheep_1, gravados no Mudchute Park and Farm), convertidos de OGG para WAV | Secretlondon ([Wikimedia Commons](http://commons.wikimedia.org/wiki/User:Secretlondon)), publicado no OpenGameArt por qubodup | CC-BY-SA 3.0 (exige crédito; versões modificadas sob a mesma licença) |
| `assets/sounds/cavalo.wav` | [Wiehern.ogg](https://commons.wikimedia.org/wiki/File:Wiehern.ogg) (relincho de cavalo), convertido de OGG para WAV | Hü ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Wiehern.ogg)) | Domínio público |
| `assets/sounds/lhama.wav` | [Goat_in_Antefasy.wav](https://commons.wikimedia.org/wiki/File:Goat_in_Antefasy.wav), adaptado em tom para a lhama (WAV mono 44,1 kHz) | Gasybeaugosse2020 ([Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Goat_in_Antefasy.wav)) | CC0 |
| `assets/sounds/porta.wav` | Som curto de porta e dobradiça de madeira sintetizado proceduralmente em `tools/generate_door_sound.py` (WAV PCM 16-bit mono 44,1 kHz) | Equipe do projeto | CC0 |

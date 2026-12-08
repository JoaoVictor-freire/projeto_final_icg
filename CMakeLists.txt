cmake_minimum_required(VERSION 3.16)
project(Fazenda3D LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Sem tipo de build escolhido, compila otimizado e com símbolos de depuração.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Tipo de build" FORCE)
endif()

# Arquivos baixados pelo FetchContent recebem a data da extração (evita aviso no CMake 3.24+).
if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()

include(FetchContent)

# ---------------------------------------------------------------------------
# Dependências (versões fixas; o hash garante que todos baixam o mesmo arquivo)
# ---------------------------------------------------------------------------

# Todas as bibliotecas são estáticas: entram dentro do executável e não é
# preciso copiar .dll/.so para rodar.
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

# GLFW 3.4: cria a janela e o contexto OpenGL, e lê teclado e mouse.
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
# No Linux, compila só o suporte a X11 (funciona também no Wayland via XWayland)
# e evita exigir os pacotes de desenvolvimento do Wayland.
set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
  glfw
  URL https://github.com/glfw/glfw/releases/download/3.4/glfw-3.4.zip
  URL_HASH SHA256=b5ec004b2712fd08e8861dc271428f048775200a2df719ccf575143ba749a3e9
)
FetchContent_MakeAvailable(glfw)

# GLAD 2.0.8: carrega as funções do OpenGL 3.3 Core.
# Os arquivos já gerados ficam em external/glad (ver external/glad/README.md),
# então ninguém da equipe precisa de Python para compilar.
add_library(glad STATIC external/glad/src/gl.c)
target_include_directories(glad PUBLIC external/glad/include)

# GLM 1.0.1: vetores e matrizes. É só de cabeçalhos, então basta baixar e
# apontar a pasta de includes. SOURCE_SUBDIR aponta para uma pasta que não
# existe de propósito: assim o CMakeLists do GLM (que gera avisos nas
# versões novas do CMake) não é executado.
FetchContent_Declare(
  glm
  URL https://github.com/g-truc/glm/archive/refs/tags/1.0.1.zip
  URL_HASH SHA256=09c5716296787e1f7fcb87b1cbdbf26814ec1288ed6259ccd30d5d9795809fa5
  SOURCE_SUBDIR nao-executar-cmake
)
FetchContent_MakeAvailable(glm)
add_library(glm INTERFACE)
target_include_directories(glm SYSTEM INTERFACE ${glm_SOURCE_DIR})

# stb_image: lê imagens PNG e JPG. O stb não tem versões numeradas, então
# fixamos um commit do repositório.
FetchContent_Declare(
  stb
  URL https://github.com/nothings/stb/archive/6b5799bae8a1fe3792691ef4b72ae26434c3e799.zip
  URL_HASH SHA256=3079d2677d9c37beaffa6ca2f7e24bc105cec9e54e05c3252846e4185d8355a1
)
FetchContent_MakeAvailable(stb)
add_library(stb INTERFACE)
# SYSTEM: não mostra os avisos de compilação do código do stb.
target_include_directories(stb SYSTEM INTERFACE ${stb_SOURCE_DIR})

# Assimp 6.0.6: lê modelos 3D. Só os importadores de glTF/GLB, FBX e OBJ são
# compilados, o que reduz bastante o tempo de build. O primeiro download tem
# cerca de 150 MB (o repositório traz muitos modelos de teste).
set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_GLTF_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_FBX_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_OBJ_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INJECT_DEBUG_POSTFIX OFF CACHE BOOL "" FORCE)
set(ASSIMP_IGNORE_GIT_HASH ON CACHE BOOL "" FORCE)
# zlib (compressão, usada pelo FBX): no Windows usa a cópia que vem com o
# Assimp; no macOS e no Linux usa a do sistema, porque essa cópia não
# compila com o SDK recente do macOS.
if(WIN32)
  set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE)
else()
  set(ASSIMP_BUILD_ZLIB OFF CACHE BOOL "" FORCE)
endif()
FetchContent_Declare(
  assimp
  URL https://github.com/assimp/assimp/archive/refs/tags/v6.0.6.zip
  URL_HASH SHA256=951667a2d0f2068456a34ef017645d82e0f3d0eabc36440384fbe3054f665407
)
FetchContent_MakeAvailable(assimp)
# O código do Assimp gera milhares de avisos nos compiladores novos. Como não
# são do nosso código, ficam desligados para não esconder os nossos.
foreach(target assimp zlibstatic)
  if(TARGET ${target})
    target_compile_options(${target} PRIVATE $<IF:$<CXX_COMPILER_ID:MSVC>,/w,-w>)
  endif()
endforeach()

# miniaudio 0.11.26: toca os sons dos animais. O miniaudio.c só liga a
# implementação do miniaudio.h; ele vira uma biblioteca própria, sem avisos.
# Como no GLM, SOURCE_SUBDIR evita rodar o CMakeLists do miniaudio.
FetchContent_Declare(
  miniaudio
  URL https://github.com/mackron/miniaudio/archive/refs/tags/0.11.26.zip
  URL_HASH SHA256=2c32ba8ffd31c1f1a3d0a7a8398dd6f44640848193e4b7a96a07b5c6ef1cf524
  SOURCE_SUBDIR nao-executar-cmake
)
FetchContent_MakeAvailable(miniaudio)
add_library(miniaudio STATIC ${miniaudio_SOURCE_DIR}/miniaudio.c)
target_include_directories(miniaudio SYSTEM PUBLIC ${miniaudio_SOURCE_DIR})
target_compile_options(miniaudio PRIVATE $<IF:$<C_COMPILER_ID:MSVC>,/w,-w>)
# No Linux o miniaudio carrega o driver de áudio em tempo de execução.
if(UNIX AND NOT APPLE)
  target_link_libraries(miniaudio PUBLIC dl pthread m)
endif()

# ---------------------------------------------------------------------------
# Programa
# ---------------------------------------------------------------------------

add_executable(fazenda
  src/main.cpp
  src/anim/Animation.cpp
  src/anim/Animator.cpp
  src/anim/Bone.cpp
  src/audio/AudioSystem.cpp
  src/core/Window.cpp
  src/core/Input.cpp
  src/core/Time.cpp
  src/render/AssimpMaterial.cpp
  src/render/Shader.cpp
  src/render/ShadowMap.cpp
  src/render/Texture.cpp
  src/render/Mesh.cpp
  src/render/Model.cpp
  src/render/SkinnedMesh.cpp
  src/render/SkinnedModel.cpp
  src/render/Skybox.cpp
  src/scene/Animal.cpp
  src/scene/Camera.cpp
  src/scene/Collision.cpp
  src/scene/DayCycle.cpp
  src/scene/Door.cpp
  src/scene/Entity.cpp
  src/scene/Interaction.cpp
  src/scene/Scene.cpp
  src/scene/Spline.cpp
  src/scene/Wander.cpp
)
target_include_directories(fazenda PRIVATE src)
target_link_libraries(fazenda PRIVATE glfw glad glm stb assimp miniaudio)
target_compile_definitions(fazenda PRIVATE
  # O GLFW não inclui os cabeçalhos OpenGL do sistema; quem fornece as funções é o GLAD.
  GLFW_INCLUDE_NONE
  # Pasta do projeto, para o programa achar shaders/ e assets/ de qualquer lugar.
  FAZENDA_ROOT_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)

if(MSVC)
  target_compile_options(fazenda PRIVATE /W4 /utf-8)
else()
  target_compile_options(fazenda PRIVATE -Wall -Wextra)
endif()

# ---------------------------------------------------------------------------
# Testes (só da lógica que não precisa de janela): ctest --test-dir build
# ---------------------------------------------------------------------------

enable_testing()
add_executable(fazenda_testes
  tests/testes.cpp
  src/anim/Animation.cpp
  src/anim/Animator.cpp
  src/anim/Bone.cpp
  src/scene/Collision.cpp
  src/scene/DayCycle.cpp
  src/scene/Interaction.cpp
  src/scene/Spline.cpp
  src/scene/Wander.cpp
)
target_include_directories(fazenda_testes PRIVATE src)
# src/anim não usa OpenGL: os testes leem os FBX de verdade com o Assimp.
target_link_libraries(fazenda_testes PRIVATE glm assimp)
target_compile_definitions(fazenda_testes PRIVATE FAZENDA_ROOT_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
if(MSVC)
  target_compile_options(fazenda_testes PRIVATE /W4 /utf-8)
else()
  target_compile_options(fazenda_testes PRIVATE -Wall -Wextra)
endif()
add_test(NAME testes COMMAND fazenda_testes)

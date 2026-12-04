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

# ---------------------------------------------------------------------------
# Programa
# ---------------------------------------------------------------------------

add_executable(fazenda
  src/main.cpp
  src/core/Window.cpp
  src/core/Input.cpp
  src/core/Time.cpp
)
target_include_directories(fazenda PRIVATE src)
target_link_libraries(fazenda PRIVATE glfw glad)
# O GLFW não inclui os cabeçalhos OpenGL do sistema; quem fornece as funções é o GLAD.
target_compile_definitions(fazenda PRIVATE GLFW_INCLUDE_NONE)

if(MSVC)
  target_compile_options(fazenda PRIVATE /W4 /utf-8)
else()
  target_compile_options(fazenda PRIVATE -Wall -Wextra)
endif()

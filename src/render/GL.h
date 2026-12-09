#pragma once

// No macOS, as funções do pipeline fixo do OpenGL 2.1 são marcadas como
// obsoletas pelo SDK do sistema. Esta macro silencia esses avisos na compilação.
#ifdef __APPLE__
#ifndef GL_SILENCE_DEPRECATION
#define GL_SILENCE_DEPRECATION
#endif
#endif

#include <GLFW/glfw3.h>

// Constantes do OpenGL 1.2/1.4 que podem faltar no cabeçalho GL 1.1 do Windows.
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#ifndef GL_GENERATE_MIPMAP
#define GL_GENERATE_MIPMAP 0x8191
#endif
#ifndef GL_LIGHT_MODEL_COLOR_CONTROL
#define GL_LIGHT_MODEL_COLOR_CONTROL 0x81F8
#endif
#ifndef GL_SEPARATE_SPECULAR_COLOR
#define GL_SEPARATE_SPECULAR_COLOR 0x81FA
#endif

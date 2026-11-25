// gl_api.cpp -- loads the desktop OpenGL functions the renderer uses.

#ifndef __ANDROID__

#include "gl_api.h"
#include <SDL.h>

#define GL_DEFINE(type, name) type p_##name;
GL_FUNCTIONS(GL_DEFINE)
GL_FUNCTIONS11(GL_DEFINE)

int gl_load(void)
{
	int ok = 1;
#define GL_LOAD_ONE(type, name) \
	p_##name = (type)SDL_GL_GetProcAddress(#name); \
	if (!p_##name) { SDL_Log("OpenGL: missing %s", #name); ok = 0; }
	GL_FUNCTIONS(GL_LOAD_ONE)
	GL_FUNCTIONS11(GL_LOAD_ONE)
	return ok;
}

#endif

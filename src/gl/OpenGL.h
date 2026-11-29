#ifndef PORTABLE_CANVAS_GL_HEADERS_2026_11_28_H
#define PORTABLE_CANVAS_GL_HEADERS_2026_11_28_H

// the Windows GL header only compiles after the Windows API types, while the
// shared GL code must include it without knowing the platform
#ifdef _WIN32
	#include <windows.h>
#endif
#include <GL/gl.h>

#endif

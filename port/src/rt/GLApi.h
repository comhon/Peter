// The types and constants of OpenGL 1.x (what <GL/gl.h> gave to the original driver D3GL0.CPP), and the software OpenGL 1.x
// (SoftGL.cpp) that the driver uses when the platform has no OpenGL.  The pointers to the functions (pgl...) are declared in D3GL0.H
// as in the original; they point either to the software implementation or to the OpenGL of the platform.
#ifndef GLAPI_H
#define GLAPI_H

typedef unsigned int	GLenum;
typedef unsigned int	GLbitfield;
typedef unsigned char	GLboolean;
typedef int				GLint;
typedef int				GLsizei;
typedef unsigned int	GLuint;
typedef float			GLfloat;
typedef double			GLclampd;
typedef float			GLclampf;
typedef void			GLvoid;

#ifndef GL_ZERO
#define GL_ZERO 0
#define GL_ONE 1
#define GL_SRC_COLOR 0x300
#define GL_ONE_MINUS_SRC_COLOR 0x301
#define GL_SRC_ALPHA 0x302
#define GL_ONE_MINUS_SRC_ALPHA 0x303
#define GL_DST_ALPHA 0x304
#define GL_ONE_MINUS_DST_ALPHA 0x305
#define GL_DST_COLOR 0x306
#define GL_ONE_MINUS_DST_COLOR 0x307
#define GL_SRC_ALPHA_SATURATE 0x308
#endif

// primitives
#define GL_POINTS 0
#define GL_LINES 1
#define GL_LINE_LOOP 2
#define GL_LINE_STRIP 3
#define GL_TRIANGLES 4
#define GL_TRIANGLE_STRIP 5
#define GL_TRIANGLE_FAN 6
#define GL_QUADS 7
#define GL_QUAD_STRIP 8
#define GL_POLYGON 9

// tests and functions
#define GL_NEVER 0x200
#define GL_LESS 0x201
#define GL_EQUAL 0x202
#define GL_LEQUAL 0x203
#define GL_GREATER 0x204
#define GL_NOTEQUAL 0x205
#define GL_GEQUAL 0x206
#define GL_ALWAYS 0x207

#define GL_KEEP 0x1E00
#define GL_REPLACE 0x1E01
#define GL_INCR 0x1E02
#define GL_DECR 0x1E03
#define GL_INVERT 0x150A

// buffers
#define GL_COLOR_BUFFER_BIT 0x4000
#define GL_DEPTH_BUFFER_BIT 0x100
#define GL_STENCIL_BUFFER_BIT 0x400

// capabilities
#define GL_LIGHTING 0x0B50
#define GL_LIGHT0 0x4000
#define GL_COLOR_MATERIAL 0x0B57
#define GL_TEXTURE_2D 0x0DE1
#define GL_FOG 0x0B60
#define GL_BLEND 0x0BE2
#define GL_ALPHA_TEST 0x0BC0
#define GL_DEPTH_TEST 0x0B71
#define GL_STENCIL_TEST 0x0B90
#define GL_CULL_FACE 0x0B44
#define GL_NORMALIZE 0x0BA1
#define GL_AUTO_NORMAL 0x0D80
#define GL_DITHER 0x0BD0
#define GL_LINE_SMOOTH 0x0B20
#define GL_LINE_STIPPLE 0x0B24
#define GL_POLYGON_SMOOTH 0x0B41
#define GL_POLYGON_STIPPLE 0x0B42

// faces, polygon modes, front face
#define GL_FRONT 0x404
#define GL_BACK 0x405
#define GL_FRONT_AND_BACK 0x408
#define GL_POINT 0x1B00
#define GL_LINE 0x1B01
#define GL_FILL 0x1B02
#define GL_CW 0x900
#define GL_CCW 0x901
#define GL_FLAT 0x1D00
#define GL_SMOOTH 0x1D01

// matrices
#define GL_MODELVIEW 0x1700
#define GL_PROJECTION 0x1701

// lights and materials
#define GL_AMBIENT 0x1200
#define GL_DIFFUSE 0x1201
#define GL_SPECULAR 0x1202
#define GL_POSITION 0x1203
#define GL_SPOT_DIRECTION 0x1204
#define GL_SPOT_EXPONENT 0x1205
#define GL_SPOT_CUTOFF 0x1206
#define GL_CONSTANT_ATTENUATION 0x1207
#define GL_LINEAR_ATTENUATION 0x1208
#define GL_QUADRATIC_ATTENUATION 0x1209
#define GL_EMISSION 0x1600
#define GL_SHININESS 0x1601
#define GL_LIGHT_MODEL_LOCAL_VIEWER 0x0B51
#define GL_LIGHT_MODEL_TWO_SIDE 0x0B52
#define GL_LIGHT_MODEL_AMBIENT 0x0B53

// fog
#define GL_FOG_DENSITY 0x0B62
#define GL_FOG_START 0x0B63
#define GL_FOG_END 0x0B64
#define GL_FOG_MODE 0x0B65
#define GL_FOG_COLOR 0x0B66
#define GL_EXP 0x0800
#define GL_EXP2 0x0801
#define GL_LINEAR 0x2601
#define GL_FOG_HINT 0x0C54

// hints
#define GL_PERSPECTIVE_CORRECTION_HINT 0x0C50
#define GL_POINT_SMOOTH_HINT 0x0C51
#define GL_LINE_SMOOTH_HINT 0x0C52
#define GL_POLYGON_SMOOTH_HINT 0x0C53
#define GL_FASTEST 0x1101
#define GL_NICEST 0x1102

// textures
#define GL_TEXTURE_ENV 0x2300
#define GL_TEXTURE_ENV_MODE 0x2200
#define GL_MODULATE 0x2100
#define GL_DECAL 0x2101
#define GL_REPLACE_ENV 0x1E01
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_NEAREST 0x2600
#define GL_NEAREST_MIPMAP_NEAREST 0x2700
#define GL_LINEAR_MIPMAP_NEAREST 0x2701
#define GL_NEAREST_MIPMAP_LINEAR 0x2702
#define GL_LINEAR_MIPMAP_LINEAR 0x2703
#define GL_CLAMP 0x2900
#define GL_REPEAT 0x2901
#define GL_RGBA 0x1908
#define GL_UNSIGNED_BYTE 0x1401
#define GL_UNSIGNED_SHORT 0x1403
#define GL_UNSIGNED_INT 0x1405
#define GL_FLOAT 0x1406
#define GL_VERTEX_ARRAY 0x8074
#define GL_NORMAL_ARRAY 0x8075
#define GL_COLOR_ARRAY 0x8076
#define GL_INDEX_ARRAY 0x8077
#define GL_TEXTURE_COORD_ARRAY 0x8078

// pixel storage, queries
#define GL_PACK_ALIGNMENT 0x0D05
#define GL_UNPACK_ALIGNMENT 0x0CF5
#define GL_MAX_TEXTURE_SIZE 0x0D33
#define GL_STENCIL_BITS 0x0D57

// the software implementation (SoftGL.cpp): sets the pointers; the render target is the memory buffer
void SoftGLBind();
void SoftGLBind11();								// the functions of OpenGL 1.1 (arrays and texture objects)
bool SoftGLSetSize(int width, int height);			// (re)creates the buffers of the render target
void SoftGLFree();									// frees the buffers
void SoftGLPresent(int left, int top);				// shows the colour buffer over the screen (PlatOverlay)
const unsigned int* SoftGLPixels();					// the colour buffer, top-down rows, 0xAARRGGBB

#endif

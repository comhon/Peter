// The fixed-function OpenGL 1.x on top of a programmable GPU API (GLES 2, desktop OpenGL 3.3 core, later Vulkan).
//
// The 3D drivers of the original (D3GL0.cpp, D3GL1.cpp) call the functions of OpenGL 1.0/1.1 through the pointers pgl...  Platforms that
// have only shaders (Android with OpenGL ES 2/3, macOS, the core profile of desktop OpenGL, Vulkan) get the pointers of this module:
// it keeps the state of the fixed pipeline (matrices, lights, material, fog, texture environment, alpha test ...), collects the vertices
// of glBegin/glEnd and of the vertex arrays and hands complete draws to a back end.  A back end has no knowledge of OpenGL 1.x, it
// only draws triangles, lines and points with the given state and with a set of generated shaders.
#ifndef GLFIXED_H
#define GLFIXED_H

#include "GLApi.h"

// the vertex handed to the back end: the position and the normal in the model space, the colour (the current colour or the colour array)
struct FxVertex
{
	float pos[3];
	float nor[3];
	float col[4];
	float tex[2];
};

struct FxLight
{
	bool on;
	float amb[4], dif[4], spec[4];
	float pos[4];				// the position in the eye space (w = 0: a direction)
	float dir[3];				// the direction of the spot in the eye space
	float expo, cut;			// the exponent and the cut off angle in degrees (180 = no spot)
	float att[3];
};

// the whole state of a draw
struct FxState
{
	// the transformation
	float mv[16], proj[16];		// OpenGL layout (column by column)
	float nrm[9];				// the matrix of the normals (row by row)

	// what the shaders do
	bool lighting, colorMaterial, texture2D, fog, alphaTest;
	int texEnv;					// GL_MODULATE, GL_DECAL, GL_REPLACE (GL_REPLACE_ENV)
	int alphaFunc;
	float alphaRef;
	int fogMode;				// GL_LINEAR, GL_EXP, GL_EXP2
	float fogDens, fogStart, fogEnd, fogCol[4];
	FxLight light[8];
	float globalAmb[4], matAmb[4], matDif[4], matSpec[4], matEmi[4], shine;

	// the fixed part of the pipeline
	bool depthTest, depthMask, blend, cull, stencilTest;
	int depthFunc, blendSrc, blendDst, cullFace, frontFace;
	bool cmask[4];
	int stFunc, stRef, stFail, stZFail, stZPass;
	unsigned stMask, stWrite;
	int vpx, vpy, vpw, vph;

	// the bound texture (0 = none) with its parameters; the filters are the ones that can be used with the levels that exist
	unsigned texture;
	int texMin, texMag, texWrapS, texWrapT;
};

class FxBackend
{
public:
	virtual ~FxBackend() {}

	virtual bool Init(int width, int height) = 0;		// the target is the current framebuffer of the platform
	virtual void Resize(int width, int height) = 0;
	virtual void Term() = 0;
	virtual int MaxTextureSize() { return 2048; }
	virtual int StencilBits() { return 8; }

	// the mask GL_COLOR_BUFFER_BIT, GL_DEPTH_BUFFER_BIT, GL_STENCIL_BUFFER_BIT; the write masks of the state are in effect
	virtual void Clear(unsigned mask, const float* color, float depth, int stencil, const FxState& st) = 0;

	// prim = GL_TRIANGLES, GL_LINES or GL_POINTS; idx = NULL for the vertices in the order
	virtual void Draw(const FxState& st, int prim, const FxVertex* v, int nv, const unsigned short* idx, int ni) = 0;

	// the textures are named by the numbers of the front end
	virtual void TexImage(unsigned id, int level, int w, int h, const unsigned char* rgba) = 0;
	virtual void TexDelete(unsigned id) = 0;
};

FxBackend* FxCreateGLES(bool core);					// the back end for OpenGL ES 2 / desktop OpenGL 3.3 core (the context is current)

// the front end
bool GLFixedBind(FxBackend* backend);				// sets the pgl... pointers of D3GL0.h and D3GL1.h; FALSE = the back end is not usable
bool GLFixedSetSize(int width, int height);
void GLFixedFree();									// ends the back end and frees what it holds

#endif

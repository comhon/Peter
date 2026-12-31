// Software OpenGL 1.x: the subset of the fixed function pipeline that the 3D driver of the runtime (D3GL0.cpp, from the original
// Peter) needs.  It renders into a memory buffer, so it works everywhere (and it is what the tests of the 3D programs run on).
//
// Implemented: matrix stacks, immediate mode (triangles, strips, fans, quads, polygons, lines), per vertex lighting (8 lights,
// directional, point and spot, material, colour material, global ambient, local viewer), fog (linear, exp, exp2, per pixel),
// clipping against the view volume, culling, flat and smooth shading, depth buffer (all functions), stencil buffer, alpha test,
// blending, colour mask, texture 2D (mipmaps, nearest and linear filters, repeat and clamp, modulate and decal), polygon mode
// line, perspective correct interpolation.  The rasterizer uses 8 bit sub pixel coordinates and the top left rule, so the
// neighbour triangles do not overlap (it matters for the shadow volumes drawn into the stencil buffer).
#include "Main.h"
#include <map>
#include <vector>
#include <algorithm>
#include <math.h>
#include <string.h>

namespace
{
	typedef unsigned int u32;
	typedef unsigned char u8;
	typedef long long i64;

	struct Vtx				// a vertex in the clip space with its attributes
	{
		float cx, cy, cz, cw;
		float r, g, b, a;
		float u, v;
		float fz;			// the distance for the fog
	};

	struct SVtx				// a vertex on the screen (the rows grow downwards)
	{
		float x, y, z, iw;
		float uw, vw, fzw;
		float r, g, b, a;
	};

	struct LightS
	{
		bool on;
		float amb[4], dif[4], spec[4];
		float pos[4];				// the position in the eye space (w = 0: direction)
		float dir[3];				// the direction of the spot in the eye space
		float expo, cut;			// the exponent and the cut off (degrees, 180 = no spot)
		float att[3];
	};

	struct TexLevel { int w, h; std::vector<u8> d; TexLevel() : w(0), h(0) {} };

	struct Texture
	{
		TexLevel lv[16];
		int count;
		int need;					// the number of the levels of the full chain of mipmaps
		int minF, magF, wrapS, wrapT;
		Texture() : count(0), need(1), minF(GL_NEAREST_MIPMAP_LINEAR), magF(GL_LINEAR), wrapS(GL_REPEAT), wrapT(GL_REPEAT) {}
	};

	struct Ctx
	{
		// buffers
		int W, H;
		std::vector<u32> color;
		std::vector<float> depth;
		std::vector<u8> stencil;

		// viewport
		int vpx, vpy, vpw, vph;

		// matrices
		float mv[16], proj[16];
		float mvStack[32][16], projStack[4][16];
		int mvSp, projSp;
		GLenum mode;
		float nrm[9];				// the matrix of normals (the inverse transposed of the model view matrix)
		bool nrmValid;

		// current attributes
		float col[4], nor[3], tex[2];

		// enables
		bool lighting, colorMaterial, texture2D, fog, blend, alphaTest, depthTest, stencilTest, cull;

		// lights and material
		LightS light[8];
		float globalAmb[4];
		float matAmb[4], matDif[4], matSpec[4], matEmi[4], shine;

		// fog
		int fogMode;
		float fogDens, fogStart, fogEnd, fogCol[4];
		std::vector<float> fogTab;
		bool fogTabValid;
		float fogTabMax;

		// pixel operations
		GLenum blendSrc, blendDst, alphaFunc, depthFunc, cullFace, frontFace, polyMode, shade;
		float alphaRef;
		bool depthMask;
		bool cmask[4];
		GLenum stFunc, stFail, stZFail, stZPass;
		int stRef;
		u32 stMask, stWrite;
		float clearCol[4];
		int clearStencil;

		// the texture
		Texture tx;					// the texture 0
		Texture* tp;				// the bound texture
		std::map<GLuint, Texture*> objs;
		GLuint nextTex;
		GLenum texEnv;

		// the arrays of OpenGL 1.1
		struct Arr { bool on; int size; GLenum type; int stride; const unsigned char* ptr; } va, na, ca, ta;

		// the assembly of the primitives
		GLenum prim;
		std::vector<Vtx> pv;
		int pvCount;
		bool inBegin;
	};

	Ctx G;

	// statistics for the tuning (printed by SoftGLPresent when the environment variable PETER_GLSTATS is set)
	long long StTri = 0, StScan = 0, StDepthPass = 0, StTex = 0;

	// ---------------------------------------------------------------------------------------------------------------
	// matrices (OpenGL: 16 floats, column by column)

	void Ident(float* m) { for (int i = 0; i < 16; i++) m[i] = ((i % 5) == 0) ? 1.0f : 0.0f; }

	void Mul(const float* a, const float* b, float* o)		// o = a * b
	{
		float t[16];
		for (int c = 0; c < 4; c++)
			for (int r = 0; r < 4; r++)
				t[c*4+r] = a[0*4+r]*b[c*4+0] + a[1*4+r]*b[c*4+1] + a[2*4+r]*b[c*4+2] + a[3*4+r]*b[c*4+3];
		memcpy(o, t, sizeof(t));
	}

	float* Cur() { return (G.mode == GL_PROJECTION) ? G.proj : G.mv; }

	void Dirty() { if (G.mode != GL_PROJECTION) G.nrmValid = false; }

	void UpdateNormalMatrix()
	{
		const float* m = G.mv;
		// the upper 3x3: a[row][col] = m[col*4+row]
		double a00 = m[0], a01 = m[4], a02 = m[8];
		double a10 = m[1], a11 = m[5], a12 = m[9];
		double a20 = m[2], a21 = m[6], a22 = m[10];
		double c00 = a11*a22 - a12*a21, c01 = a12*a20 - a10*a22, c02 = a10*a21 - a11*a20;
		double det = a00*c00 + a01*c01 + a02*c02;
		if (fabs(det) < 1e-20) det = 1e-20;
		double id = 1.0 / det;
		// the inverse transposed = the cofactor matrix divided by the determinant
		double c10 = a02*a21 - a01*a22, c11 = a00*a22 - a02*a20, c12 = a01*a20 - a00*a21;
		double c20 = a01*a12 - a02*a11, c21 = a02*a10 - a00*a12, c22 = a00*a11 - a01*a10;
		// n[row*3+col]
		G.nrm[0] = (float)(c00*id); G.nrm[1] = (float)(c01*id); G.nrm[2] = (float)(c02*id);
		G.nrm[3] = (float)(c10*id); G.nrm[4] = (float)(c11*id); G.nrm[5] = (float)(c12*id);
		G.nrm[6] = (float)(c20*id); G.nrm[7] = (float)(c21*id); G.nrm[8] = (float)(c22*id);
		G.nrmValid = true;
	}

	// ---------------------------------------------------------------------------------------------------------------
	// the state functions

	inline float Clamp01(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }

	void sglAlphaFunc(GLenum func, GLclampf ref) { G.alphaFunc = func; G.alphaRef = ref; }
	void sglBlendFunc(GLenum s, GLenum d) { G.blendSrc = s; G.blendDst = d; }
	void sglClearColor(GLclampf r, GLclampf g, GLclampf b, GLclampf a) { G.clearCol[0] = r; G.clearCol[1] = g; G.clearCol[2] = b; G.clearCol[3] = a; }
	void sglClearStencil(GLint s) { G.clearStencil = s; }
	void sglColorMask(GLboolean r, GLboolean g, GLboolean b, GLboolean a) { G.cmask[0] = r != 0; G.cmask[1] = g != 0; G.cmask[2] = b != 0; G.cmask[3] = a != 0; }
	void sglColor3f(GLfloat r, GLfloat g, GLfloat b) { G.col[0] = r; G.col[1] = g; G.col[2] = b; G.col[3] = 1; }
	void sglColor3fv(const GLfloat* v) { sglColor3f(v[0], v[1], v[2]); }
	void sglColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a) { G.col[0] = r; G.col[1] = g; G.col[2] = b; G.col[3] = a; }
	void sglColor4fv(const GLfloat* v) { sglColor4f(v[0], v[1], v[2], v[3]); }
	void sglCullFace(GLenum m) { G.cullFace = m; }
	void sglDepthFunc(GLenum f) { G.depthFunc = f; }
	void sglDepthMask(GLboolean f) { G.depthMask = (f != 0); }
	void sglDepthRange(GLclampd n, GLclampd f) { }
	void sglFrontFace(GLenum m) { G.frontFace = m; }
	void sglHint(GLenum t, GLenum m) { }
	void sglPixelStorei(GLenum p, GLint v) { }
	void sglPolygonMode(GLenum face, GLenum mode) { G.polyMode = mode; }
	void sglShadeModel(GLenum m) { G.shade = m; }
	void sglTexGeni(GLenum c, GLenum p, GLint v) { }
	void sglStencilOp(GLenum f, GLenum zf, GLenum zp) { G.stFail = f; G.stZFail = zf; G.stZPass = zp; }
	void sglStencilFunc(GLenum f, GLint ref, GLuint mask) { G.stFunc = f; G.stRef = ref; G.stMask = mask; }
	void sglStencilMask(GLuint m) { G.stWrite = m; }
	void sglViewport(GLint x, GLint y, GLsizei w, GLsizei h) { G.vpx = x; G.vpy = y; G.vpw = w; G.vph = h; }
	void sglNormal3fv(const GLfloat* v) { G.nor[0] = v[0]; G.nor[1] = v[1]; G.nor[2] = v[2]; }
	void sglTexCoord2fv(const GLfloat* v) { G.tex[0] = v[0]; G.tex[1] = v[1]; }

	void SetCap(GLenum cap, bool on)
	{
		switch (cap)
		{
		case GL_LIGHTING: G.lighting = on; break;
		case GL_COLOR_MATERIAL: G.colorMaterial = on; break;
		case GL_TEXTURE_2D: G.texture2D = on; break;
		case GL_FOG: G.fog = on; break;
		case GL_BLEND: G.blend = on; break;
		case GL_ALPHA_TEST: G.alphaTest = on; break;
		case GL_DEPTH_TEST: G.depthTest = on; break;
		case GL_STENCIL_TEST: G.stencilTest = on; break;
		case GL_CULL_FACE: G.cull = on; break;
		default:
			if ((cap >= GL_LIGHT0) && (cap < GL_LIGHT0 + 8)) G.light[cap - GL_LIGHT0].on = on;
		}
	}
	void sglEnable(GLenum cap) { SetCap(cap, true); }
	void sglDisable(GLenum cap) { SetCap(cap, false); }

	void sglMatrixMode(GLenum m) { G.mode = m; }
	void sglLoadIdentity() { Ident(Cur()); Dirty(); }
	void sglLoadMatrixf(const GLfloat* m) { memcpy(Cur(), m, 16 * sizeof(float)); Dirty(); }
	void sglMultMatrixf(const GLfloat* m) { Mul(Cur(), m, Cur()); Dirty(); }
	void sglPushMatrix()
	{
		if (G.mode == GL_PROJECTION) { if (G.projSp < 3) memcpy(G.projStack[G.projSp++], G.proj, 64); }
		else { if (G.mvSp < 31) memcpy(G.mvStack[G.mvSp++], G.mv, 64); }
	}
	void sglPopMatrix()
	{
		if (G.mode == GL_PROJECTION) { if (G.projSp > 0) memcpy(G.proj, G.projStack[--G.projSp], 64); }
		else { if (G.mvSp > 0) { memcpy(G.mv, G.mvStack[--G.mvSp], 64); G.nrmValid = false; } }
	}

	void sglLightfv(GLenum light, GLenum pname, const GLfloat* p)
	{
		int n = light - GL_LIGHT0;
		if ((n < 0) || (n > 7)) return;
		LightS& l = G.light[n];
		switch (pname)
		{
		case GL_AMBIENT: memcpy(l.amb, p, 16); break;
		case GL_DIFFUSE: memcpy(l.dif, p, 16); break;
		case GL_SPECULAR: memcpy(l.spec, p, 16); break;
		case GL_POSITION:
			{
				const float* m = G.mv;
				l.pos[0] = m[0]*p[0] + m[4]*p[1] + m[8]*p[2] + m[12]*p[3];
				l.pos[1] = m[1]*p[0] + m[5]*p[1] + m[9]*p[2] + m[13]*p[3];
				l.pos[2] = m[2]*p[0] + m[6]*p[1] + m[10]*p[2] + m[14]*p[3];
				l.pos[3] = p[3];
			}
			break;
		case GL_SPOT_DIRECTION:
			{
				if (!G.nrmValid) UpdateNormalMatrix();
				const float* q = G.nrm;
				l.dir[0] = q[0]*p[0] + q[1]*p[1] + q[2]*p[2];
				l.dir[1] = q[3]*p[0] + q[4]*p[1] + q[5]*p[2];
				l.dir[2] = q[6]*p[0] + q[7]*p[1] + q[8]*p[2];
			}
			break;
		case GL_SPOT_EXPONENT: l.expo = p[0]; break;
		case GL_SPOT_CUTOFF: l.cut = p[0]; break;
		case GL_CONSTANT_ATTENUATION: l.att[0] = p[0]; break;
		case GL_LINEAR_ATTENUATION: l.att[1] = p[0]; break;
		case GL_QUADRATIC_ATTENUATION: l.att[2] = p[0]; break;
		}
	}

	void sglLightModelfv(GLenum pname, const GLfloat* p)
	{
		if (pname == GL_LIGHT_MODEL_AMBIENT) memcpy(G.globalAmb, p, 16);
	}

	void sglMaterialfv(GLenum face, GLenum pname, const GLfloat* p)
	{
		switch (pname)
		{
		case GL_AMBIENT: memcpy(G.matAmb, p, 16); break;
		case GL_DIFFUSE: memcpy(G.matDif, p, 16); break;
		case GL_SPECULAR: memcpy(G.matSpec, p, 16); break;
		case GL_EMISSION: memcpy(G.matEmi, p, 16); break;
		case GL_SHININESS: G.shine = p[0]; break;
		}
	}

	void sglFogfv(GLenum pname, const GLfloat* p)
	{
		switch (pname)
		{
		case GL_FOG_MODE: G.fogMode = (int)p[0]; break;
		case GL_FOG_DENSITY: G.fogDens = p[0]; break;
		case GL_FOG_START: G.fogStart = p[0]; break;
		case GL_FOG_END: G.fogEnd = p[0]; break;
		case GL_FOG_COLOR: memcpy(G.fogCol, p, 16); break;
		}
		G.fogTabValid = false;
	}

	void sglGetIntegerv(GLenum pname, GLint* p)
	{
		switch (pname)
		{
		case GL_MAX_TEXTURE_SIZE: *p = 4096; break;
		case GL_STENCIL_BITS: *p = 8; break;
		default: *p = 0;
		}
	}

	// ---------------------------------------------------------------------------------------------------------------
	// textures

	void sglTexEnvi(GLenum target, GLenum pname, GLint param) { if (pname == GL_TEXTURE_ENV_MODE) G.texEnv = (GLenum)param; }

	void sglTexParameteri(GLenum target, GLenum pname, GLint param)
	{
		switch (pname)
		{
		case GL_TEXTURE_MAG_FILTER: G.tp->magF = param; break;
		case GL_TEXTURE_MIN_FILTER: G.tp->minF = param; break;
		case GL_TEXTURE_WRAP_S: G.tp->wrapS = param; break;
		case GL_TEXTURE_WRAP_T: G.tp->wrapT = param; break;
		}
	}

	void sglTexImage2D(GLenum target, GLint level, GLint comp, GLsizei w, GLsizei h, GLint border, GLenum format, GLenum type, const GLvoid* pix)
	{
		if ((level < 0) || (level > 15)) return;
		if ((w <= 0) || (h <= 0))
		{
			if (level < G.tp->count) G.tp->count = level;			// the end of the mipmaps
			return;
		}
		if ((format != GL_RGBA) || (type != GL_UNSIGNED_BYTE) || (pix == NULL)) return;

		TexLevel& L = G.tp->lv[level];
		size_t n = (size_t)w * h * 4;
		L.w = w; L.h = h;
		L.d.resize(n);
		memcpy(L.d.data(), pix, n);
		if (level == 0)
		{
			int need = 1, ww = w, hh = h;
			while ((ww > 1) || (hh > 1)) { ww >>= 1; hh >>= 1; if (ww < 1) ww = 1; if (hh < 1) hh = 1; need++; }
			G.tp->need = need;
		}
		if (level == 0) G.tp->count = 1;
		else if (level == G.tp->count) G.tp->count = level + 1;
	}

	inline int Wrap(int x, int n, int mode)
	{
		if (mode == GL_REPEAT)
		{
			if ((n & (n - 1)) == 0) return x & (n - 1);
			x %= n;
			return (x < 0) ? x + n : x;
		}
		return (x < 0) ? 0 : (x >= n ? n - 1 : x);
	}

	void SampleLevel(const TexLevel& L, float u, float v, bool linear, float* o)
	{
		if (!linear)
		{
			int x = Wrap((int)floorf(u * L.w), L.w, G.tp->wrapS);
			int y = Wrap((int)floorf(v * L.h), L.h, G.tp->wrapT);
			const u8* p = &L.d[((size_t)y * L.w + x) * 4];
			o[0] = p[0]; o[1] = p[1]; o[2] = p[2]; o[3] = p[3];
			return;
		}
		float fx = u * L.w - 0.5f, fy = v * L.h - 0.5f;
		float flx = floorf(fx), fly = floorf(fy);
		float tx = fx - flx, ty = fy - fly;
		int x0 = (int)flx, y0 = (int)fly;
		int xa = Wrap(x0, L.w, G.tp->wrapS), xb = Wrap(x0 + 1, L.w, G.tp->wrapS);
		int ya = Wrap(y0, L.h, G.tp->wrapT), yb = Wrap(y0 + 1, L.h, G.tp->wrapT);
		const u8* p00 = &L.d[((size_t)ya * L.w + xa) * 4];
		const u8* p10 = &L.d[((size_t)ya * L.w + xb) * 4];
		const u8* p01 = &L.d[((size_t)yb * L.w + xa) * 4];
		const u8* p11 = &L.d[((size_t)yb * L.w + xb) * 4];
		float w00 = (1 - tx) * (1 - ty), w10 = tx * (1 - ty), w01 = (1 - tx) * ty, w11 = tx * ty;
		for (int i = 0; i < 4; i++) o[i] = p00[i]*w00 + p10[i]*w10 + p01[i]*w01 + p11[i]*w11;
	}

	// the colour of the texture (0..255) for the coordinates and the level of detail (log2 of the scale)
	void Sample(float u, float v, float lod, float* o)
	{
		const Texture& T = *G.tp;
		if (T.count <= 0) { o[0] = o[1] = o[2] = o[3] = 255; return; }

		bool mipmap = (T.minF >= GL_NEAREST_MIPMAP_NEAREST) && (T.count > 1);

		// the whole chain is needed for the mipmaps: the incomplete chain is not used
		if (mipmap)
		{
			if (T.count < T.need) mipmap = false;
		}

		if (lod <= 0)								// magnification
		{
			SampleLevel(T.lv[0], u, v, T.magF == GL_LINEAR, o);
			return;
		}

		if (!mipmap)
		{
			SampleLevel(T.lv[0], u, v, (T.minF == GL_LINEAR) || (T.minF == GL_LINEAR_MIPMAP_NEAREST) || (T.minF == GL_LINEAR_MIPMAP_LINEAR), o);
			return;
		}

		bool linearLevel = (T.minF == GL_LINEAR_MIPMAP_NEAREST) || (T.minF == GL_LINEAR_MIPMAP_LINEAR);
		bool blendLevels = (T.minF == GL_NEAREST_MIPMAP_LINEAR) || (T.minF == GL_LINEAR_MIPMAP_LINEAR);
		float maxl = (float)(T.count - 1);
		if (lod > maxl) lod = maxl;
		if (!blendLevels)
		{
			int l = (int)(lod + 0.5f);
			if (l > T.count - 1) l = T.count - 1;
			SampleLevel(T.lv[l], u, v, linearLevel, o);
			return;
		}
		int l0 = (int)lod;
		float f = lod - l0;
		int l1 = (l0 < T.count - 1) ? l0 + 1 : l0;
		float a[4], b[4];
		SampleLevel(T.lv[l0], u, v, linearLevel, a);
		if (l1 == l0 || f < 0.001f) { memcpy(o, a, 16); return; }
		SampleLevel(T.lv[l1], u, v, linearLevel, b);
		for (int i = 0; i < 4; i++) o[i] = a[i] + (b[i] - a[i]) * f;
	}

	// ---------------------------------------------------------------------------------------------------------------
	// lighting

	void Light(const float* e, const float* n, float* out)
	{
		float amb[4], dif[4];
		if (G.colorMaterial) { memcpy(amb, G.col, 16); memcpy(dif, G.col, 16); }
		else { memcpy(amb, G.matAmb, 16); memcpy(dif, G.matDif, 16); }

		float r = G.matEmi[0] + G.globalAmb[0] * amb[0];
		float g = G.matEmi[1] + G.globalAmb[1] * amb[1];
		float b = G.matEmi[2] + G.globalAmb[2] * amb[2];

		float vx = -e[0], vy = -e[1], vz = -e[2];
		float vl = sqrtf(vx*vx + vy*vy + vz*vz);
		if (vl > 1e-12f) { vx /= vl; vy /= vl; vz /= vl; }

		for (int i = 0; i < 8; i++)
		{
			const LightS& L = G.light[i];
			if (!L.on) continue;

			float lx, ly, lz, att = 1;
			if (L.pos[3] == 0)
			{
				lx = L.pos[0]; ly = L.pos[1]; lz = L.pos[2];
				float ll = sqrtf(lx*lx + ly*ly + lz*lz);
				if (ll > 1e-12f) { lx /= ll; ly /= ll; lz /= ll; }
			}
			else
			{
				lx = L.pos[0] - e[0]; ly = L.pos[1] - e[1]; lz = L.pos[2] - e[2];
				float d = sqrtf(lx*lx + ly*ly + lz*lz);
				if (d > 1e-12f) { lx /= d; ly /= d; lz /= d; }
				float den = L.att[0] + L.att[1] * d + L.att[2] * d * d;
				att = (den > 1e-12f) ? 1.0f / den : 1.0f;

				if (L.cut != 180)
				{
					float sd = -(lx*L.dir[0] + ly*L.dir[1] + lz*L.dir[2]);
					float dl = sqrtf(L.dir[0]*L.dir[0] + L.dir[1]*L.dir[1] + L.dir[2]*L.dir[2]);
					if (dl > 1e-12f) sd /= dl;
					if (sd < cosf(L.cut * 3.14159265f / 180)) continue;
					att *= (L.expo > 0) ? powf(sd < 0 ? 0 : sd, L.expo) : 1.0f;
				}
			}

			float ndl = n[0]*lx + n[1]*ly + n[2]*lz;
			float ar = L.amb[0] * amb[0], ag = L.amb[1] * amb[1], ab = L.amb[2] * amb[2];
			float dr = 0, dg = 0, db = 0, sr = 0, sg = 0, sb = 0;
			if (ndl > 0)
			{
				dr = ndl * L.dif[0] * dif[0]; dg = ndl * L.dif[1] * dif[1]; db = ndl * L.dif[2] * dif[2];
				float hx = lx + vx, hy = ly + vy, hz = lz + vz;
				float hl = sqrtf(hx*hx + hy*hy + hz*hz);
				if (hl > 1e-12f)
				{
					float ndh = (n[0]*hx + n[1]*hy + n[2]*hz) / hl;
					if (ndh > 0)
					{
						float sp = (G.shine == 0) ? 1.0f : powf(ndh, G.shine);
						sr = sp * L.spec[0] * G.matSpec[0]; sg = sp * L.spec[1] * G.matSpec[1]; sb = sp * L.spec[2] * G.matSpec[2];
					}
				}
			}
			r += att * (ar + dr + sr); g += att * (ag + dg + sg); b += att * (ab + db + sb);
		}
		out[0] = Clamp01(r); out[1] = Clamp01(g); out[2] = Clamp01(b); out[3] = Clamp01(dif[3]);
	}

	// ---------------------------------------------------------------------------------------------------------------
	// the vertex

	void MakeVertex(float x, float y, float z, Vtx* v)
	{
		const float* m = G.mv;
		float ex = m[0]*x + m[4]*y + m[8]*z + m[12];
		float ey = m[1]*x + m[5]*y + m[9]*z + m[13];
		float ez = m[2]*x + m[6]*y + m[10]*z + m[14];
		float ew = m[3]*x + m[7]*y + m[11]*z + m[15];
		const float* p = G.proj;
		v->cx = p[0]*ex + p[4]*ey + p[8]*ez + p[12]*ew;
		v->cy = p[1]*ex + p[5]*ey + p[9]*ez + p[13]*ew;
		v->cz = p[2]*ex + p[6]*ey + p[10]*ez + p[14]*ew;
		v->cw = p[3]*ex + p[7]*ey + p[11]*ez + p[15]*ew;

		if (G.lighting)
		{
			if (!G.nrmValid) UpdateNormalMatrix();
			const float* q = G.nrm;
			float n[3] = {
				q[0]*G.nor[0] + q[1]*G.nor[1] + q[2]*G.nor[2],
				q[3]*G.nor[0] + q[4]*G.nor[1] + q[5]*G.nor[2],
				q[6]*G.nor[0] + q[7]*G.nor[1] + q[8]*G.nor[2] };
			float nl = sqrtf(n[0]*n[0] + n[1]*n[1] + n[2]*n[2]);
			if (nl > 1e-12f) { n[0] /= nl; n[1] /= nl; n[2] /= nl; }
			float e[3] = { ex, ey, ez };
			float c[4];
			Light(e, n, c);
			v->r = c[0]; v->g = c[1]; v->b = c[2]; v->a = c[3];
		}
		else
		{
			v->r = Clamp01(G.col[0]); v->g = Clamp01(G.col[1]); v->b = Clamp01(G.col[2]); v->a = Clamp01(G.col[3]);
		}

		v->u = G.tex[0];
		v->v = G.tex[1];
		v->fz = fabsf(ez);
	}

	// ---------------------------------------------------------------------------------------------------------------
	// fog

	void BuildFogTable()
	{
		const int N = 1024;
		G.fogTab.resize(N + 1);
		float zmax = (G.fogMode == GL_EXP) ? 6.0f / (G.fogDens > 1e-6f ? G.fogDens : 1e-6f)
					: (G.fogMode == GL_EXP2) ? 3.5f / (G.fogDens > 1e-6f ? G.fogDens : 1e-6f) : 1.0f;
		G.fogTabMax = zmax;
		for (int i = 0; i <= N; i++)
		{
			float z = zmax * i / N, f;
			if (G.fogMode == GL_EXP) f = expf(-G.fogDens * z);
			else f = expf(-(G.fogDens * z) * (G.fogDens * z));
			G.fogTab[i] = Clamp01(f);
		}
		G.fogTabValid = true;
	}

	inline float FogFactor(float z)
	{
		if (G.fogMode == GL_LINEAR)
		{
			float d = G.fogEnd - G.fogStart;
			return Clamp01((d != 0) ? (G.fogEnd - z) / d : 1.0f);
		}
		if (!G.fogTabValid) BuildFogTable();
		float x = z / G.fogTabMax * 1024.0f;
		if (x >= 1024.0f) return G.fogTab[1024];
		int i = (int)x;
		float t = x - i;
		return G.fogTab[i] + (G.fogTab[i + 1] - G.fogTab[i]) * t;
	}

	// ---------------------------------------------------------------------------------------------------------------
	// per pixel operations

	inline bool Compare(GLenum func, float a, float b)			// a (the new) func b (the stored)
	{
		switch (func)
		{
		case GL_NEVER: return false;
		case GL_LESS: return a < b;
		case GL_EQUAL: return a == b;
		case GL_LEQUAL: return a <= b;
		case GL_GREATER: return a > b;
		case GL_NOTEQUAL: return a != b;
		case GL_GEQUAL: return a >= b;
		}
		return true;
	}

	inline bool CompareI(GLenum func, int a, int b)
	{
		switch (func)
		{
		case GL_NEVER: return false;
		case GL_LESS: return a < b;
		case GL_EQUAL: return a == b;
		case GL_LEQUAL: return a <= b;
		case GL_GREATER: return a > b;
		case GL_NOTEQUAL: return a != b;
		case GL_GEQUAL: return a >= b;
		}
		return true;
	}

	inline u8 StencilOp(GLenum op, u8 cur)
	{
		switch (op)
		{
		case GL_ZERO: return 0;
		case GL_REPLACE: return (u8)G.stRef;
		case GL_INCR: return (cur < 255) ? cur + 1 : cur;
		case GL_DECR: return (cur > 0) ? cur - 1 : cur;
		case GL_INVERT: return ~cur;
		}
		return cur;
	}

	inline void ApplyStencil(size_t i, GLenum op)
	{
		u8 cur = G.stencil[i];
		u8 nv = StencilOp(op, cur);
		G.stencil[i] = (u8)((cur & ~G.stWrite) | (nv & G.stWrite));
	}

	inline void BlendFactor(GLenum f, const float* s, const float* d, float* o)
	{
		switch (f)
		{
		case GL_ZERO: o[0] = o[1] = o[2] = o[3] = 0; break;
		case GL_ONE: o[0] = o[1] = o[2] = o[3] = 1; break;
		case GL_SRC_COLOR: memcpy(o, s, 16); break;
		case GL_ONE_MINUS_SRC_COLOR: for (int i = 0; i < 4; i++) o[i] = 1 - s[i]; break;
		case GL_SRC_ALPHA: o[0] = o[1] = o[2] = o[3] = s[3]; break;
		case GL_ONE_MINUS_SRC_ALPHA: o[0] = o[1] = o[2] = o[3] = 1 - s[3]; break;
		case GL_DST_ALPHA: o[0] = o[1] = o[2] = o[3] = d[3]; break;
		case GL_ONE_MINUS_DST_ALPHA: o[0] = o[1] = o[2] = o[3] = 1 - d[3]; break;
		case GL_DST_COLOR: memcpy(o, d, 16); break;
		case GL_ONE_MINUS_DST_COLOR: for (int i = 0; i < 4; i++) o[i] = 1 - d[i]; break;
		case GL_SRC_ALPHA_SATURATE:
			{
				float f2 = (s[3] < 1 - d[3]) ? s[3] : 1 - d[3];
				o[0] = o[1] = o[2] = f2; o[3] = 1;
			}
			break;
		default: o[0] = o[1] = o[2] = o[3] = 1;
		}
	}

	inline u32 Pack(const float* c)
	{
		return ((u32)(Clamp01(c[3]) * 255 + 0.5f) << 24) | ((u32)(Clamp01(c[0]) * 255 + 0.5f) << 16) |
			((u32)(Clamp01(c[1]) * 255 + 0.5f) << 8) | (u32)(Clamp01(c[2]) * 255 + 0.5f);
	}

	// the final colour of a fragment (the colour without the texture, the texture, the fog), then the blending and the write
	inline void WriteColor(size_t i, float* c)
	{
		u32 old = G.color[i];
		if (G.blend)
		{
			float dst[4] = { ((old >> 16) & 255) / 255.0f, ((old >> 8) & 255) / 255.0f, (old & 255) / 255.0f, (old >> 24) / 255.0f };
			float sf[4], df[4];
			BlendFactor(G.blendSrc, c, dst, sf);
			BlendFactor(G.blendDst, c, dst, df);
			for (int k = 0; k < 4; k++) c[k] = c[k] * sf[k] + dst[k] * df[k];
		}
		u32 nv = Pack(c);
		if (!(G.cmask[0] && G.cmask[1] && G.cmask[2] && G.cmask[3]))
		{
			u32 mask = (G.cmask[3] ? 0xff000000u : 0) | (G.cmask[0] ? 0xff0000u : 0) | (G.cmask[1] ? 0xff00u : 0) | (G.cmask[2] ? 0xffu : 0);
			nv = (old & ~mask) | (nv & mask);
		}
		G.color[i] = nv;
	}

	// ---------------------------------------------------------------------------------------------------------------
	// the rasterizer

	struct Plane { float a, dx, dy; };

	inline Plane MakePlane(float a0, float a1, float a2, float x0, float y0, float x1, float y1, float x2, float y2, float inv)
	{
		Plane p;
		float d1 = a1 - a0, d2 = a2 - a0;
		p.dx = (d1 * (y2 - y0) - d2 * (y1 - y0)) * inv;
		p.dy = (d2 * (x1 - x0) - d1 * (x2 - x0)) * inv;
		p.a = a0;
		return p;
	}

	void FillTriangle(const SVtx& A, const SVtx& B, const SVtx& C, bool flat)
	{
		const SVtx* v[3] = { &A, &B, &C };

		i64 X[3], Y[3];
		for (int i = 0; i < 3; i++) { X[i] = (i64)floorf(v[i]->x * 256.0f + 0.5f); Y[i] = (i64)floorf(v[i]->y * 256.0f + 0.5f); }

		i64 area = (X[2] - X[0]) * (Y[1] - Y[0]) - (Y[2] - Y[0]) * (X[1] - X[0]);	// the edge function 0->1 at the vertex 2
		if (area == 0) return;
		if (area < 0) { std::swap(v[1], v[2]); std::swap(X[1], X[2]); std::swap(Y[1], Y[2]); area = -area; }

		int minx = (int)((std::min(X[0], std::min(X[1], X[2])) - 128) >> 8), maxx = (int)((std::max(X[0], std::max(X[1], X[2])) + 128) >> 8);
		int miny = (int)((std::min(Y[0], std::min(Y[1], Y[2])) - 128) >> 8), maxy = (int)((std::max(Y[0], std::max(Y[1], Y[2])) + 128) >> 8);
		if (minx < 0) minx = 0;
		if (miny < 0) miny = 0;
		if (maxx > G.W - 1) maxx = G.W - 1;
		if (maxy > G.H - 1) maxy = G.H - 1;
		if (minx > maxx || miny > maxy) return;

		// edges: e0 = 0->1, e1 = 1->2, e2 = 2->0
		i64 dx[3], dy[3], bias[3];
		for (int i = 0; i < 3; i++)
		{
			int j = (i + 1) % 3;
			dx[i] = X[j] - X[i]; dy[i] = Y[j] - Y[i];
			bool topleft = (dy[i] > 0) || ((dy[i] == 0) && (dx[i] < 0));
			bias[i] = topleft ? 0 : -1;
		}

		float fx0 = X[0] / 256.0f, fy0 = Y[0] / 256.0f, fx1 = X[1] / 256.0f, fy1 = Y[1] / 256.0f, fx2 = X[2] / 256.0f, fy2 = Y[2] / 256.0f;
		float den = (fx1 - fx0) * (fy2 - fy0) - (fx2 - fx0) * (fy1 - fy0);
		if (den == 0) return;
		float inv = 1.0f / den;

		const SVtx& p0 = *v[0]; const SVtx& p1 = *v[1]; const SVtx& p2 = *v[2];
		Plane pz = MakePlane(p0.z, p1.z, p2.z, fx0, fy0, fx1, fy1, fx2, fy2, inv);
		Plane piw = MakePlane(p0.iw, p1.iw, p2.iw, fx0, fy0, fx1, fy1, fx2, fy2, inv);
		bool tex = G.texture2D && (G.tp->count > 0);
		Plane puw = { 0, 0, 0 }, pvw = { 0, 0, 0 }, pfz = { 0, 0, 0 };
		if (tex)
		{
			puw = MakePlane(p0.uw, p1.uw, p2.uw, fx0, fy0, fx1, fy1, fx2, fy2, inv);
			pvw = MakePlane(p0.vw, p1.vw, p2.vw, fx0, fy0, fx1, fy1, fx2, fy2, inv);
		}
		if (G.fog) pfz = MakePlane(p0.fzw, p1.fzw, p2.fzw, fx0, fy0, fx1, fy1, fx2, fy2, inv);

		const SVtx& pc = flat ? *v[2] : p0;
		Plane pr, pg, pb, pa;
		if (flat)
		{
			pr = { pc.r, 0, 0 }; pg = { pc.g, 0, 0 }; pb = { pc.b, 0, 0 }; pa = { pc.a, 0, 0 };
		}
		else
		{
			pr = MakePlane(p0.r, p1.r, p2.r, fx0, fy0, fx1, fy1, fx2, fy2, inv);
			pg = MakePlane(p0.g, p1.g, p2.g, fx0, fy0, fx1, fy1, fx2, fy2, inv);
			pb = MakePlane(p0.b, p1.b, p2.b, fx0, fy0, fx1, fy1, fx2, fy2, inv);
			pa = MakePlane(p0.a, p1.a, p2.a, fx0, fy0, fx1, fy1, fx2, fy2, inv);
		}

		bool needColor = (G.cmask[0] || G.cmask[1] || G.cmask[2] || G.cmask[3]);
		bool mipTex = tex && (G.tp->minF >= GL_NEAREST_MIPMAP_NEAREST || G.tp->minF != G.tp->magF);
		float tw = tex ? (float)G.tp->lv[0].w : 1, th = tex ? (float)G.tp->lv[0].h : 1;

		StTri++;
		for (int y = miny; y <= maxy; y++)
		{
			i64 cy = ((i64)y << 8) + 128;
			i64 cx = ((i64)minx << 8) + 128;
			i64 e[3];
			for (int i = 0; i < 3; i++) e[i] = (cx - X[i]) * dy[i] - (cy - Y[i]) * dx[i];

			// the span of the row inside of the three half planes (an edge function is >= 0 inside; it grows by 256*dy for a step of a pixel)
			int lo = minx, hi = maxx;
			for (int i = 0; i < 3 && lo <= hi; i++)
			{
				i64 f = e[i] + bias[i], st = 256 * dy[i];
				if (st == 0) { if (f < 0) lo = hi + 1; }
				else if (st > 0) { if (f < 0) { i64 k = (-f + st - 1) / st; if (k > (i64)maxx - minx + 1) k = (i64)maxx - minx + 1; if (minx + (int)k > lo) lo = minx + (int)k; } }
				else { i64 n = -st; if (f < 0) { hi = lo - 1; } else { i64 k = f / n; if (k < (i64)maxx - minx && minx + (int)k < hi) hi = minx + (int)k; } }
			}
			if (lo > hi) continue;
			for (int i = 0; i < 3; i++) e[i] += (i64)(lo - minx) * 256 * dy[i];

			float ry = (y + 0.5f) - fy0;
			for (int x = lo; x <= hi; x++, e[0] += 256 * dy[0], e[1] += 256 * dy[1], e[2] += 256 * dy[2])
			{
				StScan++;

				float rx = (x + 0.5f) - fx0;
				size_t idx = (size_t)y * G.W + x;
				float z = pz.a + rx * pz.dx + ry * pz.dy;
				float iw = piw.a + rx * piw.dx + ry * piw.dy;

				float c[4] = { 0, 0, 0, 0 };
				bool haveColor = false;

				// the colour of the fragment (with the texture), when it is needed before the tests
				#define SHADE_FRAGMENT \
				{ \
					c[0] = pr.a + rx * pr.dx + ry * pr.dy; c[1] = pg.a + rx * pg.dx + ry * pg.dy; \
					c[2] = pb.a + rx * pb.dx + ry * pb.dy; c[3] = pa.a + rx * pa.dx + ry * pa.dy; \
					if (tex) \
					{ \
						float w = (iw != 0) ? 1.0f / iw : 0; \
						float uw = puw.a + rx * puw.dx + ry * puw.dy, vw = pvw.a + rx * pvw.dx + ry * pvw.dy; \
						float u = uw * w, vv = vw * w; \
						float lod = 0; \
						if (mipTex) \
						{ \
							float dudx = (puw.dx - u * piw.dx) * w, dvdx = (pvw.dx - vv * piw.dx) * w; \
							float dudy = (puw.dy - u * piw.dy) * w, dvdy = (pvw.dy - vv * piw.dy) * w; \
							float ax = (dudx * tw) * (dudx * tw) + (dvdx * th) * (dvdx * th); \
							float ay = (dudy * tw) * (dudy * tw) + (dvdy * th) * (dvdy * th); \
							float rho2 = ax > ay ? ax : ay; \
							if (rho2 > 1.0f) lod = 0.5f * log2f(rho2); \
						} \
						float t[4]; \
						Sample(u, vv, lod, t); \
						float k = 1.0f / 255.0f; \
						if (G.texEnv == GL_DECAL) \
						{ \
							float ta = t[3] * k; \
							c[0] = c[0] * (1 - ta) + t[0] * k * ta; c[1] = c[1] * (1 - ta) + t[1] * k * ta; c[2] = c[2] * (1 - ta) + t[2] * k * ta; \
						} \
						else if (G.texEnv == GL_REPLACE_ENV) \
						{ \
							c[0] = t[0] * k; c[1] = t[1] * k; c[2] = t[2] * k; c[3] = t[3] * k; \
						} \
						else \
						{ \
							c[0] *= t[0] * k; c[1] *= t[1] * k; c[2] *= t[2] * k; c[3] *= t[3] * k; \
						} \
					} \
					haveColor = true; \
				}

				// alpha test
				if (G.alphaTest)
				{
					SHADE_FRAGMENT
					if (!Compare(G.alphaFunc, c[3], G.alphaRef)) continue;
				}

				// stencil test
				if (G.stencilTest)
				{
					int sv = G.stencil[idx] & G.stMask;
					int rv = G.stRef & G.stMask;
					if (!CompareI(G.stFunc, rv, sv))
					{
						ApplyStencil(idx, G.stFail);
						continue;
					}
				}

				// depth test
				if (G.depthTest)
				{
					if (!Compare(G.depthFunc, z, G.depth[idx]))
					{
						if (G.stencilTest) ApplyStencil(idx, G.stZFail);
						continue;
					}
				}
				StDepthPass++; if (tex) StTex++;
				if (G.stencilTest) ApplyStencil(idx, G.stZPass);
				if (G.depthMask && G.depthTest) G.depth[idx] = z;
				else if (G.depthMask && !G.depthTest) G.depth[idx] = z;

				if (!needColor) continue;
				if (!haveColor) SHADE_FRAGMENT

				// fog
				if (G.fog)
				{
					float w = (iw != 0) ? 1.0f / iw : 0;
					float fz = (pfz.a + rx * pfz.dx + ry * pfz.dy) * w;
					float f = FogFactor(fz);
					c[0] = c[0] * f + G.fogCol[0] * (1 - f);
					c[1] = c[1] * f + G.fogCol[1] * (1 - f);
					c[2] = c[2] * f + G.fogCol[2] * (1 - f);
				}

				WriteColor(idx, c);
			}
		}
		#undef SHADE_FRAGMENT
	}

	// the line on the screen (the polygon mode line, the primitives LINES)
	void DrawLine(const SVtx& a, const SVtx& b)
	{
		float dx = b.x - a.x, dy = b.y - a.y;
		int n = (int)ceilf(fabsf(dx) > fabsf(dy) ? fabsf(dx) : fabsf(dy));
		if (n < 1) n = 1;
		for (int i = 0; i <= n; i++)
		{
			float t = (float)i / n;
			int x = (int)floorf(a.x + dx * t), y = (int)floorf(a.y + dy * t);
			if ((x < 0) || (y < 0) || (x >= G.W) || (y >= G.H)) continue;
			size_t idx = (size_t)y * G.W + x;
			float z = a.z + (b.z - a.z) * t;
			if (G.depthTest && !Compare(G.depthFunc == GL_LESS ? GL_LEQUAL : G.depthFunc, z, G.depth[idx])) continue;
			if (G.depthMask) G.depth[idx] = z;
			float c[4] = { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t };
			WriteColor(idx, c);
		}
	}

	// ---------------------------------------------------------------------------------------------------------------
	// triangle processing: clipping, projection, culling

	bool Project(const Vtx& v, SVtx* s)
	{
		if (v.cw <= 1e-12f) return false;
		float iw = 1.0f / v.cw;
		s->x = G.vpx + (v.cx * iw * 0.5f + 0.5f) * G.vpw;
		float yu = G.vpy + (v.cy * iw * 0.5f + 0.5f) * G.vph;
		s->y = (float)G.H - yu;
		s->z = v.cz * iw * 0.5f + 0.5f;
		s->iw = iw;
		s->uw = v.u * iw; s->vw = v.v * iw; s->fzw = v.fz * iw;
		s->r = v.r; s->g = v.g; s->b = v.b; s->a = v.a;
		return true;
	}

	inline float PlaneDist(const Vtx& v, int p)
	{
		switch (p)
		{
		case 0: return v.cw + v.cx;
		case 1: return v.cw - v.cx;
		case 2: return v.cw + v.cy;
		case 3: return v.cw - v.cy;
		case 4: return v.cw + v.cz;
		default: return v.cw - v.cz;
		}
	}

	inline Vtx Lerp(const Vtx& a, const Vtx& b, float t)
	{
		Vtx r;
		float* ra = (float*)&r; const float* pa = (const float*)&a; const float* pb = (const float*)&b;
		for (int i = 0; i < (int)(sizeof(Vtx) / sizeof(float)); i++) ra[i] = pa[i] + (pb[i] - pa[i]) * t;
		return r;
	}

	// the sign of the area of the triangle on the screen: > 0 = counterclockwise (the vertical axis up)
	inline float ScreenArea(const SVtx& a, const SVtx& b, const SVtx& c)
	{
		return -((b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y));		// the rows grow downwards
	}

	void DrawScreenTriangle(const SVtx& a, const SVtx& b, const SVtx& c, bool flat)
	{
		float ar = ScreenArea(a, b, c);
		if (ar == 0) return;
		if (G.cull)
		{
			bool front = (ar > 0) == (G.frontFace == GL_CCW);
			if ((G.cullFace == GL_FRONT_AND_BACK) || ((G.cullFace == GL_BACK) && !front) || ((G.cullFace == GL_FRONT) && front)) return;
		}

		if (G.polyMode == GL_FILL) FillTriangle(a, b, c, flat);
		else if (G.polyMode == GL_LINE)
		{
			SVtx l0 = a, l1 = b, l2 = c;
			if (flat) { l0.r = l1.r = c.r; l0.g = l1.g = c.g; l0.b = l1.b = c.b; l0.a = l1.a = c.a; l2 = c; }
			DrawLine(l0, l1); DrawLine(l1, l2); DrawLine(l2, l0);
		}
	}

	void Triangle(const Vtx& a, const Vtx& b, const Vtx& c)
	{
		bool flat = (G.shade == GL_FLAT);
		const Vtx* in[3] = { &a, &b, &c };

		// the trivial rejection and the test, if the clipping is needed
		int outAll = 0, outAny = 0;
		for (int p = 0; p < 6; p++)
		{
			int cnt = 0;
			for (int i = 0; i < 3; i++) if (PlaneDist(*in[i], p) < 0) cnt++;
			if (cnt == 3) return;
			if (cnt > 0) outAny = 1;
		}
		(void)outAll;

		if (!outAny)
		{
			SVtx s0, s1, s2;
			if (!Project(a, &s0) || !Project(b, &s1) || !Project(c, &s2)) return;
			DrawScreenTriangle(s0, s1, s2, flat);
			return;
		}

		Vtx poly[12], tmp[12];
		int n = 3;
		poly[0] = a; poly[1] = b; poly[2] = c;
		for (int p = 0; p < 6 && n >= 3; p++)
		{
			int m = 0;
			for (int i = 0; i < n; i++)
			{
				const Vtx& cur = poly[i];
				const Vtx& nxt = poly[(i + 1) % n];
				float dc = PlaneDist(cur, p), dn = PlaneDist(nxt, p);
				if (dc >= 0) tmp[m++] = cur;
				if ((dc >= 0) != (dn >= 0))
				{
					float t = dc / (dc - dn);
					tmp[m++] = Lerp(cur, nxt, t);
				}
			}
			n = m;
			memcpy(poly, tmp, sizeof(Vtx) * m);
		}
		if (n < 3) return;

		SVtx sv[12];
		for (int i = 0; i < n; i++) if (!Project(poly[i], &sv[i])) return;
		for (int i = 1; i + 1 < n; i++)
		{
			SVtx s0 = sv[0], s1 = sv[i], s2 = sv[i + 1];
			if (flat) { /* the colour of the last vertex of the original triangle: all the pieces keep their own */ }
			DrawScreenTriangle(s0, s1, s2, flat);
		}
	}

	void LineSeg(const Vtx& a, const Vtx& b)
	{
		Vtx p = a, q = b;
		for (int pl = 0; pl < 6; pl++)
		{
			float da = PlaneDist(p, pl), db = PlaneDist(q, pl);
			if (da < 0 && db < 0) return;
			if (da < 0) p = Lerp(p, q, da / (da - db));
			else if (db < 0) q = Lerp(p, q, da / (da - db));
		}
		SVtx s0, s1;
		if (Project(p, &s0) && Project(q, &s1)) DrawLine(s0, s1);
	}

	// ---------------------------------------------------------------------------------------------------------------
	// immediate mode

	void sglBegin(GLenum mode)
	{
		G.prim = mode;
		G.pv.clear();
		G.pvCount = 0;
		G.inBegin = true;
	}

	void AddVertex(const Vtx& v)
	{
		std::vector<Vtx>& pv = G.pv;
		pv.push_back(v);
		int n = (int)pv.size();

		switch (G.prim)
		{
		case GL_TRIANGLES:
			if (n == 3) { Triangle(pv[0], pv[1], pv[2]); pv.clear(); }
			break;

		case GL_TRIANGLE_STRIP:
			if (n >= 3)
			{
				if (G.pvCount & 1) Triangle(pv[1], pv[0], pv[2]); else Triangle(pv[0], pv[1], pv[2]);
				G.pvCount++;
				pv.erase(pv.begin());
			}
			break;

		case GL_TRIANGLE_FAN:
			if (n >= 3)
			{
				Triangle(pv[0], pv[1], pv[2]);
				pv.erase(pv.begin() + 1);
			}
			break;

		case GL_QUADS:
			if (n == 4) { Triangle(pv[0], pv[1], pv[2]); Triangle(pv[0], pv[2], pv[3]); pv.clear(); }
			break;

		case GL_QUAD_STRIP:
			if (n == 4)
			{
				Triangle(pv[0], pv[1], pv[3]); Triangle(pv[0], pv[3], pv[2]);
				pv.erase(pv.begin(), pv.begin() + 2);
			}
			break;

		case GL_LINES:
			if (n == 2) { LineSeg(pv[0], pv[1]); pv.clear(); }
			break;

		case GL_LINE_STRIP:
			if (n == 2) { LineSeg(pv[0], pv[1]); pv.erase(pv.begin()); }
			break;

		case GL_LINE_LOOP:
		case GL_POLYGON:
			break;			// at the end

		case GL_POINTS:
			{
				SVtx s;
				if (Project(v, &s)) DrawLine(s, s);
				pv.clear();
			}
			break;
		}
	}

	void sglEnd()
	{
		std::vector<Vtx>& pv = G.pv;
		int n = (int)pv.size();
		if (G.prim == GL_POLYGON)
		{
			for (int i = 1; i + 1 < n; i++) Triangle(pv[0], pv[i], pv[i + 1]);
		}
		else if (G.prim == GL_LINE_LOOP && n >= 2)
		{
			for (int i = 0; i + 1 < n; i++) LineSeg(pv[i], pv[i + 1]);
			LineSeg(pv[n - 1], pv[0]);
		}
		pv.clear();
		G.inBegin = false;
	}

	void sglVertex3f(GLfloat x, GLfloat y, GLfloat z) { Vtx v; MakeVertex(x, y, z, &v); AddVertex(v); }
	void sglVertex3fv(const GLfloat* p) { sglVertex3f(p[0], p[1], p[2]); }
	void sglVertex2f(GLfloat x, GLfloat y) { sglVertex3f(x, y, 0); }
	void sglVertex2i(GLint x, GLint y) { sglVertex3f((float)x, (float)y, 0); }

	// ---------------------------------------------------------------------------------------------------------------
	// clearing

	void sglClear(GLbitfield mask)
	{
		size_t n = (size_t)G.W * G.H;
		if (n == 0) return;

		if (mask & GL_COLOR_BUFFER_BIT)
		{
			u32 nv = Pack(G.clearCol);
			if (G.cmask[0] && G.cmask[1] && G.cmask[2] && G.cmask[3])
			{
				std::fill(G.color.begin(), G.color.end(), nv);
			}
			else
			{
				u32 m = (G.cmask[3] ? 0xff000000u : 0) | (G.cmask[0] ? 0xff0000u : 0) | (G.cmask[1] ? 0xff00u : 0) | (G.cmask[2] ? 0xffu : 0);
				for (size_t i = 0; i < n; i++) G.color[i] = (G.color[i] & ~m) | (nv & m);
			}
		}
		if ((mask & GL_DEPTH_BUFFER_BIT) && G.depthMask) std::fill(G.depth.begin(), G.depth.end(), 1.0f);
		if (mask & GL_STENCIL_BUFFER_BIT)
		{
			u8 v = (u8)G.clearStencil, m = (u8)G.stWrite;
			for (size_t i = 0; i < n; i++) G.stencil[i] = (G.stencil[i] & ~m) | (v & m);
		}
	}

	// ---------------------------------------------------------------------------------------------------------------
	// OpenGL 1.1: texture objects and the vertex arrays

	void sglGenTextures(GLsizei n, GLuint* t)
	{
		for (int i = 0; i < n; i++)
		{
			t[i] = G.nextTex++;
			G.objs[t[i]] = new Texture();
		}
	}

	void sglBindTexture(GLenum target, GLuint t)
	{
		if (t == 0) { G.tp = &G.tx; return; }
		Texture*& o = G.objs[t];
		if (o == NULL) o = new Texture();
		G.tp = o;
	}

	void sglDeleteTextures(GLsizei n, GLuint* t)
	{
		for (int i = 0; i < n; i++)
		{
			std::map<GLuint, Texture*>::iterator it = G.objs.find(t[i]);
			if (it == G.objs.end()) continue;
			if (G.tp == it->second) G.tp = &G.tx;
			delete it->second;
			G.objs.erase(it);
		}
	}

	Ctx::Arr* ArrOf(GLenum a)
	{
		switch (a)
		{
		case GL_VERTEX_ARRAY: return &G.va;
		case GL_NORMAL_ARRAY: return &G.na;
		case GL_COLOR_ARRAY: return &G.ca;
		case GL_TEXTURE_COORD_ARRAY: return &G.ta;
		}
		return NULL;
	}

	void sglEnableClientState(GLenum a) { Ctx::Arr* p = ArrOf(a); if (p) p->on = true; }
	void sglDisableClientState(GLenum a) { Ctx::Arr* p = ArrOf(a); if (p) p->on = false; }

	void SetArr(Ctx::Arr& a, GLint size, GLenum type, GLsizei stride, const GLvoid* ptr)
	{
		a.size = size; a.type = type; a.stride = stride; a.ptr = (const unsigned char*)ptr;
	}
	void sglVertexPointer(GLint size, GLenum type, GLsizei stride, const GLvoid* p) { SetArr(G.va, size, type, stride, p); }
	void sglNormalPointer(GLenum type, GLsizei stride, const GLvoid* p) { SetArr(G.na, 3, type, stride, p); }
	void sglColorPointer(GLint size, GLenum type, GLsizei stride, const GLvoid* p) { SetArr(G.ca, size, type, stride, p); }
	void sglTexCoordPointer(GLint size, GLenum type, GLsizei stride, const GLvoid* p) { SetArr(G.ta, size, type, stride, p); }
	void sglIndexPointer(GLenum type, GLsizei stride, const GLvoid* p) { }

	// the element of an array as floats (size of them, the rest 0, the colour alpha 1)
	void ArrGet(const Ctx::Arr& a, int i, int need, float* o)
	{
		int esz = (a.type == GL_FLOAT || a.type == GL_UNSIGNED_INT) ? 4 : (a.type == GL_UNSIGNED_SHORT ? 2 : 1);
		int stride = a.stride ? a.stride : esz * a.size;
		const unsigned char* p = a.ptr + (size_t)i * stride;
		for (int k = 0; k < need; k++)
		{
			if (k >= a.size) { o[k] = (k == 3) ? 1.0f : 0.0f; continue; }
			if (a.type == GL_FLOAT) { float f; memcpy(&f, p + 4 * k, 4); o[k] = f; }
			else if (a.type == GL_UNSIGNED_BYTE) o[k] = p[k] / 255.0f;
			else o[k] = 0;
		}
	}

	void sglArrayElement(GLint i)
	{
		float f[4];
		if (G.ta.on && G.ta.ptr) { ArrGet(G.ta, i, 2, f); G.tex[0] = f[0]; G.tex[1] = f[1]; }
		if (G.ca.on && G.ca.ptr) { ArrGet(G.ca, i, 4, f); G.col[0] = f[0]; G.col[1] = f[1]; G.col[2] = f[2]; G.col[3] = f[3]; }
		if (G.na.on && G.na.ptr) { ArrGet(G.na, i, 3, f); G.nor[0] = f[0]; G.nor[1] = f[1]; G.nor[2] = f[2]; }
		if (G.va.on && G.va.ptr) { ArrGet(G.va, i, 3, f); sglVertex3f(f[0], f[1], f[2]); }
	}

	void sglDrawArrays(GLenum mode, GLint first, GLsizei count)
	{
		sglBegin(mode);
		for (int i = 0; i < count; i++) sglArrayElement(first + i);
		sglEnd();
	}

	void sglDrawElements(GLenum mode, GLsizei count, GLenum type, const GLvoid* ind)
	{
		sglBegin(mode);
		for (int i = 0; i < count; i++)
		{
			GLint k;
			if (type == GL_UNSIGNED_INT) { GLuint u; memcpy(&u, (const unsigned char*)ind + 4 * (size_t)i, 4); k = (GLint)u; }
			else if (type == GL_UNSIGNED_SHORT) { unsigned short u; memcpy(&u, (const unsigned char*)ind + 2 * (size_t)i, 2); k = u; }
			else k = ((const unsigned char*)ind)[i];
			sglArrayElement(k);
		}
		sglEnd();
	}

	void Reset()
	{
		Ident(G.mv); Ident(G.proj);
		G.mvSp = G.projSp = 0;
		G.mode = GL_MODELVIEW;
		G.nrmValid = false;
		G.col[0] = G.col[1] = G.col[2] = G.col[3] = 1;
		G.nor[0] = 0; G.nor[1] = 0; G.nor[2] = 1;
		G.tex[0] = G.tex[1] = 0;
		G.lighting = G.colorMaterial = G.texture2D = G.fog = G.blend = G.alphaTest = G.depthTest = G.stencilTest = G.cull = false;
		for (int i = 0; i < 8; i++)
		{
			LightS& l = G.light[i];
			l.on = false;
			float z[4] = { 0, 0, 0, 1 }, w[4] = { 1, 1, 1, 1 };
			memcpy(l.amb, z, 16); memcpy(l.dif, i == 0 ? w : z, 16); memcpy(l.spec, i == 0 ? w : z, 16);
			l.pos[0] = 0; l.pos[1] = 0; l.pos[2] = 1; l.pos[3] = 0;
			l.dir[0] = 0; l.dir[1] = 0; l.dir[2] = -1;
			l.expo = 0; l.cut = 180; l.att[0] = 1; l.att[1] = 0; l.att[2] = 0;
		}
		float gam[4] = { 0.2f, 0.2f, 0.2f, 1 }, ma[4] = { 0.2f, 0.2f, 0.2f, 1 }, md[4] = { 0.8f, 0.8f, 0.8f, 1 }, ms[4] = { 0, 0, 0, 1 }, me[4] = { 0, 0, 0, 1 };
		memcpy(G.globalAmb, gam, 16); memcpy(G.matAmb, ma, 16); memcpy(G.matDif, md, 16); memcpy(G.matSpec, ms, 16); memcpy(G.matEmi, me, 16);
		G.shine = 0;
		G.fogMode = GL_EXP; G.fogDens = 1; G.fogStart = 0; G.fogEnd = 1;
		G.fogCol[0] = G.fogCol[1] = G.fogCol[2] = G.fogCol[3] = 0;
		G.fogTabValid = false;
		G.blendSrc = GL_ONE; G.blendDst = GL_ZERO; G.alphaFunc = GL_ALWAYS; G.alphaRef = 0;
		G.depthFunc = GL_LESS; G.cullFace = GL_BACK; G.frontFace = GL_CCW; G.polyMode = GL_FILL; G.shade = GL_SMOOTH;
		G.depthMask = true;
		G.cmask[0] = G.cmask[1] = G.cmask[2] = G.cmask[3] = true;
		G.stFunc = GL_ALWAYS; G.stFail = G.stZFail = G.stZPass = GL_KEEP; G.stRef = 0; G.stMask = 0xffffffffu; G.stWrite = 0xffffffffu;
		G.clearCol[0] = G.clearCol[1] = G.clearCol[2] = G.clearCol[3] = 0;
		G.clearStencil = 0;
		G.texEnv = GL_MODULATE;
		for (std::map<GLuint, Texture*>::iterator it = G.objs.begin(); it != G.objs.end(); ++it) delete it->second;
		G.objs.clear();
		G.tx = Texture();
		G.tp = &G.tx;
		G.nextTex = 1;
		G.va.on = G.na.on = G.ca.on = G.ta.on = false;
		G.va.size = 3; G.na.size = 3; G.ca.size = 4; G.ta.size = 2;
		G.va.type = G.na.type = G.ca.type = G.ta.type = GL_FLOAT;
		G.va.stride = G.na.stride = G.ca.stride = G.ta.stride = 0;
		G.va.ptr = G.na.ptr = G.ca.ptr = G.ta.ptr = NULL;
		G.prim = 0; G.pv.clear(); G.pvCount = 0; G.inBegin = false;
		G.vpx = 0; G.vpy = 0; G.vpw = G.W; G.vph = G.H;
	}
}

extern GLVERTEX2F pglVertex2f;

void SoftGLBind()
{
	pglAlphaFunc = sglAlphaFunc;
	pglBegin = sglBegin;
	pglBlendFunc = sglBlendFunc;
	pglClear = sglClear;
	pglClearColor = sglClearColor;
	pglClearStencil = sglClearStencil;
	pglColorMask = sglColorMask;
	pglColor3f = sglColor3f;
	pglColor3fv = (GLCOLOR3FV)sglColor3fv;
	pglColor4f = sglColor4f;
	pglColor4fv = (GLCOLOR4FV)sglColor4fv;
	pglCullFace = sglCullFace;
	pglDepthFunc = sglDepthFunc;
	pglDepthMask = sglDepthMask;
	pglDepthRange = sglDepthRange;
	pglDisable = sglDisable;
	pglEnable = sglEnable;
	pglEnd = sglEnd;
	pglFogfv = (GLFOGFV)sglFogfv;
	pglFrontFace = sglFrontFace;
	pglGetIntegerv = sglGetIntegerv;
	pglHint = sglHint;
	pglLightfv = (GLLIGHTFV)sglLightfv;
	pglLightModelfv = (GLLIGHTMODELFV)sglLightModelfv;
	pglLoadIdentity = sglLoadIdentity;
	pglLoadMatrixf = (GLLOADMATRIXF)sglLoadMatrixf;
	pglMaterialfv = (GLMATERIALFV)sglMaterialfv;
	pglMatrixMode = sglMatrixMode;
	pglMultMatrixf = (GLMULTMATRIXF)sglMultMatrixf;
	pglNormal3fv = (GLNORMAL3FV)sglNormal3fv;
	pglPixelStorei = sglPixelStorei;
	pglPolygonMode = sglPolygonMode;
	pglPopMatrix = sglPopMatrix;
	pglPushMatrix = sglPushMatrix;
	pglShadeModel = sglShadeModel;
	pglTexCoord2fv = (GLTEXCOORD2FV)sglTexCoord2fv;
	pglTexEnvi = sglTexEnvi;
	pglTexGeni = sglTexGeni;
	pglTexImage2D = (GLTEXIMAGE2D)sglTexImage2D;
	pglTexParameteri = sglTexParameteri;
	pglVertex2i = sglVertex2i;
	pglVertex2f = sglVertex2f;
	pglVertex3f = sglVertex3f;
	pglVertex3fv = (GLVERTEX3FV)sglVertex3fv;
	pglViewport = sglViewport;
	pglStencilOp = sglStencilOp;
	pglStencilFunc = sglStencilFunc;
	pglStencilMask = sglStencilMask;
}

void SoftGLBind11()
{
	pglArrayElement = sglArrayElement;
	pglBindTexture = sglBindTexture;
	pglColorPointer = sglColorPointer;
	pglDeleteTextures = sglDeleteTextures;
	pglDisableClientState = sglDisableClientState;
	pglDrawArrays = sglDrawArrays;
	pglDrawElements = sglDrawElements;
	pglEnableClientState = sglEnableClientState;
	pglGenTextures = sglGenTextures;
	pglIndexPointer = sglIndexPointer;
	pglNormalPointer = sglNormalPointer;
	pglTexCoordPointer = sglTexCoordPointer;
	pglVertexPointer = sglVertexPointer;
}

bool SoftGLSetSize(int width, int height)
{
	if ((width < 1) || (height < 1)) return false;
	bool first = G.color.empty();
	if (first || (width != G.W) || (height != G.H))
	{
		G.W = width; G.H = height;
		G.color.assign((size_t)width * height, 0);
		G.depth.assign((size_t)width * height, 1.0f);
		G.stencil.assign((size_t)width * height, 0);
	}
	if (first) Reset();
	return true;
}

void SoftGLFree()
{
	G.color.clear(); G.color.shrink_to_fit();
	G.depth.clear(); G.depth.shrink_to_fit();
	G.stencil.clear(); G.stencil.shrink_to_fit();
	G.W = G.H = 0;
	PlatOverlay(0, 0, 0, 0, NULL);					// the picture is gone: the platform stops showing it (and the player stops showing the controls of a 3D game)
}

const unsigned int* SoftGLPixels() { return G.color.empty() ? NULL : G.color.data(); }

// hands the picture to the platform (in the original, the window of the renderer shows the picture)
void SoftGLPresent(int left, int top)
{
	if (G.color.empty()) return;
	static int stats = -1;
	if (stats < 0) stats = (getenv("PETER_GLSTATS") != NULL);
	if (stats)
	{
		fprintf(stderr, "softgl: %lld triangles, %lld pixels tested, %lld passed (%lld textured)\n", StTri, StScan, StDepthPass, StTex);
		StTri = StScan = StDepthPass = StTex = 0;
	}
	PlatOverlay(left, top, G.W, G.H, (const DWORD*)G.color.data());
}

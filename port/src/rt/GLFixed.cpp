// The fixed-function OpenGL 1.x on top of a programmable GPU API: the front end (see GLFixed.h).
//
// It keeps the state of OpenGL 1.x, collects the vertices of glBegin/glEnd and of the vertex arrays, turns every primitive type into
// triangles, lines or points, and hands each draw with a copy of the whole state to a back end.  The lighting, the texture
// environment, the alpha test and the fog are done by the shaders of the back end (they give the results of the fixed pipeline).

#include "Main.h"
#include "GLFixed.h"
#include <vector>
#include <map>
#include <math.h>
#include <string.h>

extern GLVERTEX2F pglVertex2f;

namespace
{
	typedef unsigned int u32;

	struct Tex
	{
		int count;					// the number of the levels uploaded one after another from the level 0
		int need;					// the number of the levels of the complete chain
		int minF, magF, wrapS, wrapT;
		Tex() : count(0), need(1), minF(GL_NEAREST_MIPMAP_LINEAR), magF(GL_LINEAR), wrapS(GL_REPEAT), wrapT(GL_REPEAT) {}
	};

	struct Arr { bool on; int size; GLenum type; int stride; const unsigned char* ptr; };

	struct Ctx
	{
		FxBackend* be;
		int W, H;
		FxState st;

		float mvStack[32][16], projStack[4][16];
		int mvSp, projSp;
		GLenum mode;
		bool nrmValid;

		float col[4], nor[3], tex[2];			// the current attributes
		float clearCol[4];
		int clearStencil;
		GLenum polyMode;
		bool texEnabled;

		std::map<GLuint, Tex> texs;				// the texture objects (0 = the default)
		GLuint boundTex, nextTex;

		GLenum prim;							// glBegin
		std::vector<FxVertex> pv;
		bool inBegin;

		Arr va, na, ca, ta;
	};

	Ctx G;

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

	float* Cur() { return (G.mode == GL_PROJECTION) ? G.st.proj : G.st.mv; }
	void Dirty() { if (G.mode != GL_PROJECTION) G.nrmValid = false; }

	// the matrix of the normals: the inverse transposed upper 3x3 of the model view matrix (row by row)
	void UpdateNormalMatrix()
	{
		const float* m = G.st.mv;
		double a00 = m[0], a01 = m[4], a02 = m[8];
		double a10 = m[1], a11 = m[5], a12 = m[9];
		double a20 = m[2], a21 = m[6], a22 = m[10];
		double c00 = a11*a22 - a12*a21, c01 = a12*a20 - a10*a22, c02 = a10*a21 - a11*a20;
		double det = a00*c00 + a01*c01 + a02*c02;
		if (fabs(det) < 1e-20) det = 1e-20;
		double id = 1.0 / det;
		double c10 = a02*a21 - a01*a22, c11 = a00*a22 - a02*a20, c12 = a01*a20 - a00*a21;
		double c20 = a01*a12 - a02*a11, c21 = a02*a10 - a00*a12, c22 = a00*a11 - a01*a10;
		float* n = G.st.nrm;
		n[0] = (float)(c00*id); n[1] = (float)(c01*id); n[2] = (float)(c02*id);
		n[3] = (float)(c10*id); n[4] = (float)(c11*id); n[5] = (float)(c12*id);
		n[6] = (float)(c20*id); n[7] = (float)(c21*id); n[8] = (float)(c22*id);
		G.nrmValid = true;
	}

	// ---------------------------------------------------------------------------------------------------------------
	// the state

	void fxAlphaFunc(GLenum func, GLclampf ref) { G.st.alphaFunc = func; G.st.alphaRef = ref; }
	void fxBlendFunc(GLenum s, GLenum d) { G.st.blendSrc = s; G.st.blendDst = d; }
	void fxClearColor(GLclampf r, GLclampf g, GLclampf b, GLclampf a) { G.clearCol[0] = r; G.clearCol[1] = g; G.clearCol[2] = b; G.clearCol[3] = a; }
	void fxClearStencil(GLint s) { G.clearStencil = s; }
	void fxColorMask(GLboolean r, GLboolean g, GLboolean b, GLboolean a) { G.st.cmask[0] = r != 0; G.st.cmask[1] = g != 0; G.st.cmask[2] = b != 0; G.st.cmask[3] = a != 0; }
	void fxColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a) { G.col[0] = r; G.col[1] = g; G.col[2] = b; G.col[3] = a; }
	void fxColor3f(GLfloat r, GLfloat g, GLfloat b) { fxColor4f(r, g, b, 1); }
	void fxColor3fv(const GLfloat* v) { fxColor4f(v[0], v[1], v[2], 1); }
	void fxColor4fv(const GLfloat* v) { fxColor4f(v[0], v[1], v[2], v[3]); }
	void fxCullFace(GLenum m) { G.st.cullFace = m; }
	void fxDepthFunc(GLenum f) { G.st.depthFunc = f; }
	void fxDepthMask(GLboolean f) { G.st.depthMask = (f != 0); }
	void fxDepthRange(GLclampd n, GLclampd f) { }
	void fxFrontFace(GLenum m) { G.st.frontFace = m; }
	void fxHint(GLenum t, GLenum m) { }
	void fxPixelStorei(GLenum p, GLint v) { }
	void fxPolygonMode(GLenum face, GLenum mode) { G.polyMode = mode; }
	void fxShadeModel(GLenum m) { }
	void fxTexGeni(GLenum c, GLenum p, GLint v) { }
	void fxStencilOp(GLenum f, GLenum zf, GLenum zp) { G.st.stFail = f; G.st.stZFail = zf; G.st.stZPass = zp; }
	void fxStencilFunc(GLenum f, GLint ref, GLuint mask) { G.st.stFunc = f; G.st.stRef = ref; G.st.stMask = mask; }
	void fxStencilMask(GLuint m) { G.st.stWrite = m; }
	void fxViewport(GLint x, GLint y, GLsizei w, GLsizei h) { G.st.vpx = x; G.st.vpy = y; G.st.vpw = w; G.st.vph = h; }
	void fxNormal3fv(const GLfloat* v) { G.nor[0] = v[0]; G.nor[1] = v[1]; G.nor[2] = v[2]; }
	void fxTexCoord2fv(const GLfloat* v) { G.tex[0] = v[0]; G.tex[1] = v[1]; }

	void SetCap(GLenum cap, bool on)
	{
		switch (cap)
		{
		case GL_LIGHTING: G.st.lighting = on; break;
		case GL_COLOR_MATERIAL: G.st.colorMaterial = on; break;
		case GL_TEXTURE_2D: G.texEnabled = on; break;
		case GL_FOG: G.st.fog = on; break;
		case GL_BLEND: G.st.blend = on; break;
		case GL_ALPHA_TEST: G.st.alphaTest = on; break;
		case GL_DEPTH_TEST: G.st.depthTest = on; break;
		case GL_STENCIL_TEST: G.st.stencilTest = on; break;
		case GL_CULL_FACE: G.st.cull = on; break;
		default:
			if ((cap >= GL_LIGHT0) && (cap < GL_LIGHT0 + 8)) G.st.light[cap - GL_LIGHT0].on = on;
		}
	}
	void fxEnable(GLenum cap) { SetCap(cap, true); }
	void fxDisable(GLenum cap) { SetCap(cap, false); }

	void fxMatrixMode(GLenum m) { G.mode = m; }
	void fxLoadIdentity() { Ident(Cur()); Dirty(); }
	void fxLoadMatrixf(const GLfloat* m) { memcpy(Cur(), m, 16 * sizeof(float)); Dirty(); }
	void fxMultMatrixf(const GLfloat* m) { Mul(Cur(), m, Cur()); Dirty(); }
	void fxPushMatrix()
	{
		if (G.mode == GL_PROJECTION) { if (G.projSp < 3) memcpy(G.projStack[G.projSp++], G.st.proj, 64); }
		else { if (G.mvSp < 31) memcpy(G.mvStack[G.mvSp++], G.st.mv, 64); }
	}
	void fxPopMatrix()
	{
		if (G.mode == GL_PROJECTION) { if (G.projSp > 0) memcpy(G.st.proj, G.projStack[--G.projSp], 64); }
		else { if (G.mvSp > 0) { memcpy(G.st.mv, G.mvStack[--G.mvSp], 64); G.nrmValid = false; } }
	}

	void fxLightfv(GLenum light, GLenum pname, const GLfloat* p)
	{
		int n = light - GL_LIGHT0;
		if ((n < 0) || (n > 7)) return;
		FxLight& l = G.st.light[n];
		switch (pname)
		{
		case GL_AMBIENT: memcpy(l.amb, p, 16); break;
		case GL_DIFFUSE: memcpy(l.dif, p, 16); break;
		case GL_SPECULAR: memcpy(l.spec, p, 16); break;
		case GL_POSITION:
			{
				const float* m = G.st.mv;
				l.pos[0] = m[0]*p[0] + m[4]*p[1] + m[8]*p[2] + m[12]*p[3];
				l.pos[1] = m[1]*p[0] + m[5]*p[1] + m[9]*p[2] + m[13]*p[3];
				l.pos[2] = m[2]*p[0] + m[6]*p[1] + m[10]*p[2] + m[14]*p[3];
				l.pos[3] = p[3];
			}
			break;
		case GL_SPOT_DIRECTION:
			{
				if (!G.nrmValid) UpdateNormalMatrix();
				const float* q = G.st.nrm;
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

	void fxLightModelfv(GLenum pname, const GLfloat* p)
	{
		if (pname == GL_LIGHT_MODEL_AMBIENT) memcpy(G.st.globalAmb, p, 16);
	}

	void fxMaterialfv(GLenum face, GLenum pname, const GLfloat* p)
	{
		switch (pname)
		{
		case GL_AMBIENT: memcpy(G.st.matAmb, p, 16); break;
		case GL_DIFFUSE: memcpy(G.st.matDif, p, 16); break;
		case GL_SPECULAR: memcpy(G.st.matSpec, p, 16); break;
		case GL_EMISSION: memcpy(G.st.matEmi, p, 16); break;
		case GL_SHININESS: G.st.shine = p[0]; break;
		}
	}

	void fxFogfv(GLenum pname, const GLfloat* p)
	{
		switch (pname)
		{
		case GL_FOG_MODE: G.st.fogMode = (int)p[0]; break;
		case GL_FOG_DENSITY: G.st.fogDens = p[0]; break;
		case GL_FOG_START: G.st.fogStart = p[0]; break;
		case GL_FOG_END: G.st.fogEnd = p[0]; break;
		case GL_FOG_COLOR: memcpy(G.st.fogCol, p, 16); break;
		}
	}

	void fxGetIntegerv(GLenum pname, GLint* p)
	{
		switch (pname)
		{
		case GL_MAX_TEXTURE_SIZE: *p = G.be ? G.be->MaxTextureSize() : 2048; break;
		case GL_STENCIL_BITS: *p = G.be ? G.be->StencilBits() : 8; break;
		default: *p = 0;
		}
	}

	// ---------------------------------------------------------------------------------------------------------------
	// textures

	Tex& CurTex() { return G.texs[G.boundTex]; }

	void fxTexEnvi(GLenum target, GLenum pname, GLint param) { if (pname == GL_TEXTURE_ENV_MODE) G.st.texEnv = param; }

	void fxTexParameteri(GLenum target, GLenum pname, GLint param)
	{
		Tex& t = CurTex();
		switch (pname)
		{
		case GL_TEXTURE_MAG_FILTER: t.magF = param; break;
		case GL_TEXTURE_MIN_FILTER: t.minF = param; break;
		case GL_TEXTURE_WRAP_S: t.wrapS = param; break;
		case GL_TEXTURE_WRAP_T: t.wrapT = param; break;
		}
	}

	void fxTexImage2D(GLenum target, GLint level, GLint comp, GLsizei w, GLsizei h, GLint border, GLenum format, GLenum type, const GLvoid* pix)
	{
		if ((level < 0) || (level > 15)) return;
		Tex& t = CurTex();
		if ((w <= 0) || (h <= 0))
		{
			if (level < t.count) t.count = level;			// the end of the mipmaps
			return;
		}
		if ((format != GL_RGBA) || (type != GL_UNSIGNED_BYTE) || (pix == NULL)) return;

		if (level == 0)
		{
			int need = 1, ww = w, hh = h;
			while ((ww > 1) || (hh > 1)) { ww >>= 1; hh >>= 1; if (ww < 1) ww = 1; if (hh < 1) hh = 1; need++; }
			t.need = need;
			t.count = 1;
		}
		else if (level == t.count) t.count = level + 1;

		if (G.be) G.be->TexImage(G.boundTex, level, w, h, (const unsigned char*)pix);
	}

	void fxGenTextures(GLsizei n, GLuint* t)
	{
		for (int i = 0; i < n; i++) { t[i] = G.nextTex++; G.texs[t[i]] = Tex(); }
	}

	void fxBindTexture(GLenum target, GLuint t)
	{
		G.boundTex = t;
		if (G.texs.find(t) == G.texs.end()) G.texs[t] = Tex();
	}

	void fxDeleteTextures(GLsizei n, GLuint* t)
	{
		for (int i = 0; i < n; i++)
		{
			if (t[i] == 0) continue;
			if (G.texs.erase(t[i]) && G.be) G.be->TexDelete(t[i]);
			if (G.boundTex == t[i]) G.boundTex = 0;
		}
	}

	// the texture state of the draw: the filters that work with the levels that exist
	void SetTexture(FxState& st)
	{
		Tex& t = CurTex();
		st.texture = G.boundTex;
		st.texture2D = G.texEnabled && (t.count > 0);
		if (!st.texture2D) return;

		int minF = t.minF;
		bool mip = (minF >= GL_NEAREST_MIPMAP_NEAREST);
		if (mip && (t.count < t.need))
		{
			// the chain is incomplete: the base level only
			bool lin = (minF == GL_LINEAR_MIPMAP_NEAREST) || (minF == GL_LINEAR_MIPMAP_LINEAR);
			minF = lin ? GL_LINEAR : GL_NEAREST;
		}
		st.texMin = minF; st.texMag = t.magF; st.texWrapS = t.wrapS; st.texWrapT = t.wrapT;
	}

	// ---------------------------------------------------------------------------------------------------------------
	// the primitives

	// the order of the vertices of a primitive type as triangles, lines or points (the positions in the sequence 0..n-1)
	GLenum Assemble(GLenum mode, int n, std::vector<unsigned>& o)
	{
		GLenum res = GL_TRIANGLES;
		switch (mode)
		{
		case GL_TRIANGLES:
			for (int i = 0; i + 2 < n; i += 3) { o.push_back(i); o.push_back(i + 1); o.push_back(i + 2); }
			break;
		case GL_TRIANGLE_STRIP:
			for (int i = 0; i + 2 < n; i++)
			{
				if (i & 1) { o.push_back(i + 1); o.push_back(i); o.push_back(i + 2); }
				else { o.push_back(i); o.push_back(i + 1); o.push_back(i + 2); }
			}
			break;
		case GL_TRIANGLE_FAN:
		case GL_POLYGON:
			for (int i = 1; i + 1 < n; i++) { o.push_back(0); o.push_back(i); o.push_back(i + 1); }
			break;
		case GL_QUADS:
			for (int i = 0; i + 3 < n; i += 4)
			{
				o.push_back(i); o.push_back(i + 1); o.push_back(i + 2);
				o.push_back(i); o.push_back(i + 2); o.push_back(i + 3);
			}
			break;
		case GL_QUAD_STRIP:
			for (int i = 0; i + 3 < n; i += 2)
			{
				o.push_back(i); o.push_back(i + 1); o.push_back(i + 3);
				o.push_back(i); o.push_back(i + 3); o.push_back(i + 2);
			}
			break;
		case GL_LINES:
			res = GL_LINES;
			for (int i = 0; i + 1 < n; i += 2) { o.push_back(i); o.push_back(i + 1); }
			break;
		case GL_LINE_STRIP:
			res = GL_LINES;
			for (int i = 0; i + 1 < n; i++) { o.push_back(i); o.push_back(i + 1); }
			break;
		case GL_LINE_LOOP:
			res = GL_LINES;
			for (int i = 0; i + 1 < n; i++) { o.push_back(i); o.push_back(i + 1); }
			if (n > 2) { o.push_back(n - 1); o.push_back(0); }
			break;
		case GL_POINTS:
			res = GL_POINTS;
			for (int i = 0; i < n; i++) o.push_back(i);
			break;
		default:
			break;
		}

		// the polygon mode
		if ((res == GL_TRIANGLES) && (G.polyMode != GL_FILL))
		{
			std::vector<unsigned> t;
			t.swap(o);
			if (G.polyMode == GL_LINE)
			{
				res = GL_LINES;
				for (size_t i = 0; i + 2 < t.size(); i += 3)
				{
					o.push_back(t[i]); o.push_back(t[i + 1]);
					o.push_back(t[i + 1]); o.push_back(t[i + 2]);
					o.push_back(t[i + 2]); o.push_back(t[i]);
				}
			}
			else
			{
				res = GL_POINTS;
				o = t;
			}
		}
		return res;
	}

	// the state of a draw
	void PrepareState()
	{
		if (!G.nrmValid) UpdateNormalMatrix();
		SetTexture(G.st);
	}

	// draws the vertices v[0..nv-1] in the order of seq[0..ns-1] (NULL = the order of the vertices; ns is then the number of them)
	void Emit(GLenum mode, const FxVertex* v, int nv, const unsigned* seq, int ns)
	{
		if (!G.be || (nv <= 0) || (ns <= 0)) return;

		std::vector<unsigned> o;
		GLenum prim = Assemble(mode, ns, o);
		if (o.empty()) return;
		PrepareState();

		bool identity = (seq == NULL) && (mode == GL_TRIANGLES) && (prim == GL_TRIANGLES) && ((int)o.size() == nv);
		if (identity)
		{
			G.be->Draw(G.st, GL_TRIANGLES, v, nv, NULL, 0);
			return;
		}
		if (seq) for (size_t i = 0; i < o.size(); i++) o[i] = seq[o[i]];

		if (nv <= 65535)
		{
			std::vector<unsigned short> ix(o.size());
			for (size_t i = 0; i < o.size(); i++) ix[i] = (unsigned short)o[i];
			G.be->Draw(G.st, prim, v, nv, &ix[0], (int)ix.size());
		}
		else
		{
			// too many vertices for the 16 bit indices: the vertices in the order of the primitives
			std::vector<FxVertex> ex(o.size());
			for (size_t i = 0; i < o.size(); i++) ex[i] = v[o[i]];
			G.be->Draw(G.st, prim, &ex[0], (int)ex.size(), NULL, 0);
		}
	}

	// ---------------------------------------------------------------------------------------------------------------
	// glBegin ... glEnd

	void fxBegin(GLenum mode)
	{
		G.prim = mode;
		G.pv.clear();
		G.inBegin = true;
	}

	void AddVertex(float x, float y, float z)
	{
		FxVertex v;
		v.pos[0] = x; v.pos[1] = y; v.pos[2] = z;
		v.nor[0] = G.nor[0]; v.nor[1] = G.nor[1]; v.nor[2] = G.nor[2];
		memcpy(v.col, G.col, 16);
		v.tex[0] = G.tex[0]; v.tex[1] = G.tex[1];
		G.pv.push_back(v);
	}

	void fxEnd()
	{
		if (!G.pv.empty()) Emit(G.prim, &G.pv[0], (int)G.pv.size(), NULL, (int)G.pv.size());
		G.pv.clear();
		G.inBegin = false;
	}

	void fxVertex3f(GLfloat x, GLfloat y, GLfloat z) { AddVertex(x, y, z); }
	void fxVertex3fv(const GLfloat* p) { AddVertex(p[0], p[1], p[2]); }
	void fxVertex2f(GLfloat x, GLfloat y) { AddVertex(x, y, 0); }
	void fxVertex2i(GLint x, GLint y) { AddVertex((float)x, (float)y, 0); }

	// ---------------------------------------------------------------------------------------------------------------
	// OpenGL 1.1: the vertex arrays

	Arr* ArrOf(GLenum a)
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

	void fxEnableClientState(GLenum a) { Arr* p = ArrOf(a); if (p) p->on = true; }
	void fxDisableClientState(GLenum a) { Arr* p = ArrOf(a); if (p) p->on = false; }

	void SetArr(Arr& a, GLint size, GLenum type, GLsizei stride, const GLvoid* ptr)
	{
		a.size = size; a.type = type; a.stride = stride; a.ptr = (const unsigned char*)ptr;
	}
	void fxVertexPointer(GLint size, GLenum type, GLsizei stride, const GLvoid* p) { SetArr(G.va, size, type, stride, p); }
	void fxNormalPointer(GLenum type, GLsizei stride, const GLvoid* p) { SetArr(G.na, 3, type, stride, p); }
	void fxColorPointer(GLint size, GLenum type, GLsizei stride, const GLvoid* p) { SetArr(G.ca, size, type, stride, p); }
	void fxTexCoordPointer(GLint size, GLenum type, GLsizei stride, const GLvoid* p) { SetArr(G.ta, size, type, stride, p); }
	void fxIndexPointer(GLenum type, GLsizei stride, const GLvoid* p) { }

	void ArrGet(const Arr& a, int i, int need, float* o)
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

	void FromArrays(int i, FxVertex* v)
	{
		float f[4];
		if (G.va.on && G.va.ptr) { ArrGet(G.va, i, 3, f); v->pos[0] = f[0]; v->pos[1] = f[1]; v->pos[2] = f[2]; }
		else { v->pos[0] = v->pos[1] = v->pos[2] = 0; }
		if (G.na.on && G.na.ptr) { ArrGet(G.na, i, 3, f); v->nor[0] = f[0]; v->nor[1] = f[1]; v->nor[2] = f[2]; }
		else memcpy(v->nor, G.nor, 12);
		if (G.ca.on && G.ca.ptr) { ArrGet(G.ca, i, 4, f); memcpy(v->col, f, 16); }
		else memcpy(v->col, G.col, 16);
		if (G.ta.on && G.ta.ptr) { ArrGet(G.ta, i, 2, f); v->tex[0] = f[0]; v->tex[1] = f[1]; }
		else { v->tex[0] = G.tex[0]; v->tex[1] = G.tex[1]; }
	}

	void fxArrayElement(GLint i)
	{
		FxVertex v;
		FromArrays(i, &v);
		G.pv.push_back(v);
	}

	void fxDrawArrays(GLenum mode, GLint first, GLsizei count)
	{
		if (count <= 0) return;
		std::vector<FxVertex> vv(count);
		for (int i = 0; i < count; i++) FromArrays(first + i, &vv[i]);
		Emit(mode, &vv[0], count, NULL, count);
	}

	void fxDrawElements(GLenum mode, GLsizei count, GLenum type, const GLvoid* ind)
	{
		if (count <= 0) return;
		std::vector<unsigned> idx(count);
		unsigned lo = 0xffffffffu, hi = 0;
		for (int i = 0; i < count; i++)
		{
			unsigned k;
			if (type == GL_UNSIGNED_INT) { GLuint u; memcpy(&u, (const unsigned char*)ind + 4 * (size_t)i, 4); k = u; }
			else if (type == GL_UNSIGNED_SHORT) { unsigned short u; memcpy(&u, (const unsigned char*)ind + 2 * (size_t)i, 2); k = u; }
			else k = ((const unsigned char*)ind)[i];
			idx[i] = k;
			if (k < lo) lo = k;
			if (k > hi) hi = k;
		}
		int nv = (int)(hi - lo + 1);
		std::vector<FxVertex> vv(nv);
		for (int i = 0; i < nv; i++) FromArrays((int)lo + i, &vv[i]);
		for (int i = 0; i < count; i++) idx[i] -= lo;
		Emit(mode, &vv[0], nv, &idx[0], count);
	}

	// ---------------------------------------------------------------------------------------------------------------

	void fxClear(GLbitfield mask)
	{
		if (!G.be) return;
		G.be->Clear(mask, G.clearCol, 1.0f, G.clearStencil, G.st);
	}

	void Reset()
	{
		FxState& s = G.st;
		memset(&s, 0, sizeof(s));
		Ident(s.mv); Ident(s.proj);
		G.mvSp = G.projSp = 0;
		G.mode = GL_MODELVIEW;
		G.nrmValid = false;
		G.col[0] = G.col[1] = G.col[2] = G.col[3] = 1;
		G.nor[0] = 0; G.nor[1] = 0; G.nor[2] = 1;
		G.tex[0] = G.tex[1] = 0;
		s.texEnv = GL_MODULATE;
		s.alphaFunc = GL_ALWAYS;
		s.fogMode = GL_EXP; s.fogDens = 1; s.fogStart = 0; s.fogEnd = 1;
		for (int i = 0; i < 8; i++)
		{
			FxLight& l = s.light[i];
			float z[4] = { 0, 0, 0, 1 }, w[4] = { 1, 1, 1, 1 };
			memcpy(l.amb, z, 16); memcpy(l.dif, i == 0 ? w : z, 16); memcpy(l.spec, i == 0 ? w : z, 16);
			l.pos[0] = 0; l.pos[1] = 0; l.pos[2] = 1; l.pos[3] = 0;
			l.dir[0] = 0; l.dir[1] = 0; l.dir[2] = -1;
			l.expo = 0; l.cut = 180; l.att[0] = 1; l.att[1] = 0; l.att[2] = 0;
		}
		float gam[4] = { 0.2f, 0.2f, 0.2f, 1 }, ma[4] = { 0.2f, 0.2f, 0.2f, 1 }, md[4] = { 0.8f, 0.8f, 0.8f, 1 }, ms[4] = { 0, 0, 0, 1 }, me[4] = { 0, 0, 0, 1 };
		memcpy(s.globalAmb, gam, 16); memcpy(s.matAmb, ma, 16); memcpy(s.matDif, md, 16); memcpy(s.matSpec, ms, 16); memcpy(s.matEmi, me, 16);
		s.blendSrc = GL_ONE; s.blendDst = GL_ZERO;
		s.depthFunc = GL_LESS; s.cullFace = GL_BACK; s.frontFace = GL_CCW;
		s.depthMask = true;
		s.cmask[0] = s.cmask[1] = s.cmask[2] = s.cmask[3] = true;
		s.stFunc = GL_ALWAYS; s.stFail = s.stZFail = s.stZPass = GL_KEEP; s.stRef = 0; s.stMask = 0xffffffffu; s.stWrite = 0xffffffffu;
		s.vpx = 0; s.vpy = 0; s.vpw = G.W; s.vph = G.H;
		G.clearCol[0] = G.clearCol[1] = G.clearCol[2] = G.clearCol[3] = 0;
		G.clearStencil = 0;
		G.polyMode = GL_FILL;
		G.texEnabled = false;
		G.texs.clear();
		G.texs[0] = Tex();
		G.boundTex = 0; G.nextTex = 1;
		G.prim = 0; G.pv.clear(); G.inBegin = false;
		G.va.on = G.na.on = G.ca.on = G.ta.on = false;
		G.va.size = 3; G.na.size = 3; G.ca.size = 4; G.ta.size = 2;
		G.va.type = G.na.type = G.ca.type = G.ta.type = GL_FLOAT;
		G.va.stride = G.na.stride = G.ca.stride = G.ta.stride = 0;
		G.va.ptr = G.na.ptr = G.ca.ptr = G.ta.ptr = NULL;
	}
}

// ---------------------------------------------------------------------------------------------------------------

bool GLFixedBind(FxBackend* backend)
{
	GLFixedFree();
	G.be = backend;
	G.W = G.H = 0;
	Reset();

	pglAlphaFunc = fxAlphaFunc;
	pglBegin = fxBegin;
	pglBlendFunc = fxBlendFunc;
	pglClear = fxClear;
	pglClearColor = fxClearColor;
	pglClearStencil = fxClearStencil;
	pglColorMask = fxColorMask;
	pglColor3f = fxColor3f;
	pglColor3fv = (GLCOLOR3FV)fxColor3fv;
	pglColor4f = fxColor4f;
	pglColor4fv = (GLCOLOR4FV)fxColor4fv;
	pglCullFace = fxCullFace;
	pglDepthFunc = fxDepthFunc;
	pglDepthMask = fxDepthMask;
	pglDepthRange = fxDepthRange;
	pglDisable = fxDisable;
	pglEnable = fxEnable;
	pglEnd = fxEnd;
	pglFogfv = (GLFOGFV)fxFogfv;
	pglFrontFace = fxFrontFace;
	pglGetIntegerv = fxGetIntegerv;
	pglHint = fxHint;
	pglLightfv = (GLLIGHTFV)fxLightfv;
	pglLightModelfv = (GLLIGHTMODELFV)fxLightModelfv;
	pglLoadIdentity = fxLoadIdentity;
	pglLoadMatrixf = (GLLOADMATRIXF)fxLoadMatrixf;
	pglMaterialfv = (GLMATERIALFV)fxMaterialfv;
	pglMatrixMode = fxMatrixMode;
	pglMultMatrixf = (GLMULTMATRIXF)fxMultMatrixf;
	pglNormal3fv = (GLNORMAL3FV)fxNormal3fv;
	pglPixelStorei = fxPixelStorei;
	pglPolygonMode = fxPolygonMode;
	pglPopMatrix = fxPopMatrix;
	pglPushMatrix = fxPushMatrix;
	pglShadeModel = fxShadeModel;
	pglTexCoord2fv = (GLTEXCOORD2FV)fxTexCoord2fv;
	pglTexEnvi = fxTexEnvi;
	pglTexGeni = fxTexGeni;
	pglTexImage2D = (GLTEXIMAGE2D)fxTexImage2D;
	pglTexParameteri = fxTexParameteri;
	pglVertex2i = fxVertex2i;
	pglVertex2f = fxVertex2f;
	pglVertex3f = fxVertex3f;
	pglVertex3fv = (GLVERTEX3FV)fxVertex3fv;
	pglViewport = fxViewport;
	pglStencilOp = fxStencilOp;
	pglStencilFunc = fxStencilFunc;
	pglStencilMask = fxStencilMask;

	// OpenGL 1.1
	pglArrayElement = fxArrayElement;
	pglBindTexture = fxBindTexture;
	pglColorPointer = fxColorPointer;
	pglDeleteTextures = fxDeleteTextures;
	pglDisableClientState = fxDisableClientState;
	pglDrawArrays = fxDrawArrays;
	pglDrawElements = fxDrawElements;
	pglEnableClientState = fxEnableClientState;
	pglGenTextures = fxGenTextures;
	pglIndexPointer = fxIndexPointer;
	pglNormalPointer = fxNormalPointer;
	pglTexCoordPointer = fxTexCoordPointer;
	pglVertexPointer = fxVertexPointer;
	return true;
}

bool GLFixedSetSize(int width, int height)
{
	if (!G.be || (width < 1) || (height < 1)) return false;
	bool first = (G.W == 0);
	if (first)
	{
		if (!G.be->Init(width, height)) return false;
	}
	else if ((width != G.W) || (height != G.H)) G.be->Resize(width, height);
	G.W = width; G.H = height;
	if (first) { G.st.vpx = 0; G.st.vpy = 0; G.st.vpw = width; G.st.vph = height; }
	return true;
}

void GLFixedFree()
{
	if (G.be)
	{
		G.be->Term();
		delete G.be;
		G.be = NULL;
	}
	G.W = G.H = 0;
	G.texs.clear();
}

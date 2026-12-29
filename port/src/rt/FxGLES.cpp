// The back end of the fixed-function OpenGL 1.x (GLFixed.h) for OpenGL ES 2/3 and for the core profile of desktop OpenGL 3.3:
// the vertices go to a streaming buffer, the lighting, the texture environment, the alpha test and the fog are done by generated shaders.
// The functions of OpenGL are taken from the platform (PlatGLProc).

#include "Main.h"
#include "GLFixed.h"
#include <map>
#include <string>
#include <vector>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

namespace
{
	typedef char GLchar;
	typedef ptrdiff_t GLsizeiptr;

	#define GLX_VERTEX_SHADER 0x8B31
	#define GLX_FRAGMENT_SHADER 0x8B30
	#define GLX_COMPILE_STATUS 0x8B81
	#define GLX_LINK_STATUS 0x8B82
	#define GLX_INFO_LOG_LENGTH 0x8B84
	#define GLX_ARRAY_BUFFER 0x8892
	#define GLX_ELEMENT_ARRAY_BUFFER 0x8893
	#define GLX_STREAM_DRAW 0x88E0
	#define GLX_TEXTURE0 0x84C0
	#define GLX_CLAMP_TO_EDGE 0x812F
	#define GLX_UNSIGNED_SHORT 0x1403
	#define GLX_RGBA 0x1908
	#define GLX_LINES 1
	#define GLX_TRIANGLES 4
	#define GLX_POINTS 0

	struct Fn
	{
		unsigned (*CreateShader)(unsigned);
		void (*ShaderSource)(unsigned, int, const char* const*, const int*);
		void (*CompileShader)(unsigned);
		void (*GetShaderiv)(unsigned, unsigned, int*);
		void (*GetShaderInfoLog)(unsigned, int, int*, char*);
		void (*DeleteShader)(unsigned);
		unsigned (*CreateProgram)();
		void (*AttachShader)(unsigned, unsigned);
		void (*BindAttribLocation)(unsigned, unsigned, const char*);
		void (*LinkProgram)(unsigned);
		void (*GetProgramiv)(unsigned, unsigned, int*);
		void (*GetProgramInfoLog)(unsigned, int, int*, char*);
		void (*UseProgram)(unsigned);
		void (*DeleteProgram)(unsigned);
		int (*GetUniformLocation)(unsigned, const char*);
		void (*Uniform1f)(int, float);
		void (*Uniform1i)(int, int);
		void (*Uniform4f)(int, float, float, float, float);
		void (*Uniform1fv)(int, int, const float*);
		void (*Uniform4fv)(int, int, const float*);
		void (*UniformMatrix3fv)(int, int, unsigned char, const float*);
		void (*UniformMatrix4fv)(int, int, unsigned char, const float*);
		void (*EnableVertexAttribArray)(unsigned);
		void (*VertexAttribPointer)(unsigned, int, unsigned, unsigned char, int, const void*);
		void (*GenBuffers)(int, unsigned*);
		void (*DeleteBuffers)(int, const unsigned*);
		void (*BindBuffer)(unsigned, unsigned);
		void (*BufferData)(unsigned, GLsizeiptr, const void*, unsigned);
		void (*GenVertexArrays)(int, unsigned*);
		void (*BindVertexArray)(unsigned);
		void (*DeleteVertexArrays)(int, const unsigned*);
		void (*DrawElements)(unsigned, int, unsigned, const void*);
		void (*DrawArrays)(unsigned, int, int);
		void (*Enable)(unsigned);
		void (*Disable)(unsigned);
		void (*BlendFunc)(unsigned, unsigned);
		void (*DepthFunc)(unsigned);
		void (*DepthMask)(unsigned char);
		void (*ColorMask)(unsigned char, unsigned char, unsigned char, unsigned char);
		void (*CullFace)(unsigned);
		void (*FrontFace)(unsigned);
		void (*StencilFunc)(unsigned, int, unsigned);
		void (*StencilOp)(unsigned, unsigned, unsigned);
		void (*StencilMask)(unsigned);
		void (*Viewport)(int, int, int, int);
		void (*Clear)(unsigned);
		void (*ClearColor)(float, float, float, float);
		void (*ClearDepthf)(float);
		void (*ClearDepth)(double);
		void (*ClearStencil)(int);
		void (*GenTextures)(int, unsigned*);
		void (*DeleteTextures)(int, const unsigned*);
		void (*BindTexture)(unsigned, unsigned);
		void (*ActiveTexture)(unsigned);
		void (*TexImage2D)(unsigned, int, int, int, int, int, unsigned, unsigned, const void*);
		void (*TexParameteri)(unsigned, unsigned, int);
		void (*GetIntegerv)(unsigned, int*);
		unsigned (*GetError)();
	};

	struct TexInfo { unsigned name; int minF, magF, wrapS, wrapT; };

	struct Prog
	{
		unsigned id;
		int uMV, uProj, uNrm, uGAmb, uMAmb, uMDif, uMSpec, uMEmi, uShine;
		int uLAmb, uLDif, uLSpec, uLPos, uLAtt, uLSpot, uLExp;
		int uTex, uAlphaRef, uFogCol, uFogP;
	};

	class FxGLES : public FxBackend
	{
	public:
		FxGLES(bool core) : Core(core), Ok(false), Vbo(0), Ibo(0), Vao(0), CurProg(0), Valid(false) { memset(&F, 0, sizeof(F)); }

		bool Load();
		bool Init(int width, int height);
		void Resize(int width, int height) {}
		void Term();
		int MaxTextureSize();
		void Clear(unsigned mask, const float* color, float depth, int stencil, const FxState& st);
		void Draw(const FxState& st, int prim, const FxVertex* v, int nv, const unsigned short* idx, int ni);
		void TexImage(unsigned id, int level, int w, int h, const unsigned char* rgba);
		void TexDelete(unsigned id);

	private:
		bool Core, Ok;
		Fn F;
		unsigned Vbo, Ibo, Vao;
		std::map<unsigned, Prog> Progs;
		Prog* CurProg;
		std::map<unsigned, TexInfo> Texs;
		FxState Cur;				// the state that is set in the GL
		bool Valid;
		bool Debug;

		TexInfo& Tex(unsigned id);
		void Apply(const FxState& s);
		Prog* GetProg(const FxState& s);
		bool Build(Prog* p, unsigned key);
		unsigned Compile(unsigned type, const std::string& src);
		void SetUniforms(Prog* p, const FxState& s);
	};

	template<class T> bool Get(T& f, const char* name)
	{
		f = (T)PlatGLProc(name);
		return f != NULL;
	}

	bool FxGLES::Load()
	{
		bool ok = true;
		#define L(n) ok &= Get(F.n, "gl" #n)
		L(CreateShader); L(ShaderSource); L(CompileShader); L(GetShaderiv); L(GetShaderInfoLog); L(DeleteShader);
		L(CreateProgram); L(AttachShader); L(BindAttribLocation); L(LinkProgram); L(GetProgramiv); L(GetProgramInfoLog);
		L(UseProgram); L(DeleteProgram); L(GetUniformLocation);
		L(Uniform1f); L(Uniform1i); L(Uniform4f); L(Uniform1fv); L(Uniform4fv); L(UniformMatrix3fv); L(UniformMatrix4fv);
		L(EnableVertexAttribArray); L(VertexAttribPointer);
		L(GenBuffers); L(DeleteBuffers); L(BindBuffer); L(BufferData);
		L(DrawElements); L(DrawArrays);
		L(Enable); L(Disable); L(BlendFunc); L(DepthFunc); L(DepthMask); L(ColorMask); L(CullFace); L(FrontFace);
		L(StencilFunc); L(StencilOp); L(StencilMask); L(Viewport);
		L(Clear); L(ClearColor); L(ClearStencil);
		L(GenTextures); L(DeleteTextures); L(BindTexture); L(ActiveTexture); L(TexImage2D); L(TexParameteri);
		L(GetIntegerv); L(GetError);
		#undef L
		Get(F.ClearDepthf, "glClearDepthf");
		Get(F.ClearDepth, "glClearDepth");
		if (!F.ClearDepthf && !F.ClearDepth) ok = false;
		if (Core)
		{
			ok &= Get(F.GenVertexArrays, "glGenVertexArrays");
			ok &= Get(F.BindVertexArray, "glBindVertexArray");
			Get(F.DeleteVertexArrays, "glDeleteVertexArrays");
		}
		return ok;
	}

	bool FxGLES::Init(int width, int height)
	{
		Debug = (getenv("PETER_GLDEBUG") != NULL);
		if (!Load())
		{
			if (Debug) fprintf(stderr, "fxgl: functions of OpenGL missing\n");
			return false;
		}
		F.GenBuffers(1, &Vbo);
		F.GenBuffers(1, &Ibo);
		if (Core)
		{
			F.GenVertexArrays(1, &Vao);
			F.BindVertexArray(Vao);
		}
		F.ActiveTexture(GLX_TEXTURE0);
		Ok = true;
		Valid = false;
		return true;
	}

	void FxGLES::Term()
	{
		if (!Ok) return;
		for (std::map<unsigned, Prog>::iterator it = Progs.begin(); it != Progs.end(); ++it) F.DeleteProgram(it->second.id);
		Progs.clear();
		for (std::map<unsigned, TexInfo>::iterator it = Texs.begin(); it != Texs.end(); ++it) F.DeleteTextures(1, &it->second.name);
		Texs.clear();
		F.DeleteBuffers(1, &Vbo);
		F.DeleteBuffers(1, &Ibo);
		if (Core && Vao && F.DeleteVertexArrays) F.DeleteVertexArrays(1, &Vao);
		Ok = false;
	}

	int FxGLES::MaxTextureSize()
	{
		int v = 2048;
		if (Ok) F.GetIntegerv(0x0D33, &v);
		return v > 0 ? v : 2048;
	}

	// ---------------------------------------------------------------------------------------------------------------
	// the shaders

	unsigned FxGLES::Compile(unsigned type, const std::string& src)
	{
		unsigned s = F.CreateShader(type);
		const char* p = src.c_str();
		F.ShaderSource(s, 1, &p, NULL);
		F.CompileShader(s);
		int ok = 0;
		F.GetShaderiv(s, GLX_COMPILE_STATUS, &ok);
		if (!ok)
		{
			if (Debug)
			{
				char log[2048]; int n = 0;
				F.GetShaderInfoLog(s, sizeof(log) - 1, &n, log);
				log[n] = 0;
				fprintf(stderr, "fxgl: shader error: %s\n%s\n", log, src.c_str());
			}
			F.DeleteShader(s);
			return 0;
		}
		return s;
	}

	// the bits of the key of a program
	enum { K_LIGHT = 1, K_COLMAT = 2, K_TEX = 4, K_FOG = 0x20, K_ALPHA = 0x100 };

	unsigned MakeKey(const FxState& s)
	{
		unsigned k = 0;
		if (s.lighting) { k |= K_LIGHT; if (s.colorMaterial) k |= K_COLMAT; }
		if (s.texture2D)
		{
			k |= K_TEX;
			int e = (s.texEnv == GL_DECAL) ? 1 : (s.texEnv == GL_REPLACE_ENV ? 2 : 0);
			k |= (unsigned)e << 3;
		}
		if (s.fog)
		{
			k |= K_FOG;
			int m = (s.fogMode == GL_EXP) ? 1 : (s.fogMode == GL_EXP2 ? 2 : 0);
			k |= (unsigned)m << 6;
		}
		if (s.alphaTest && (s.alphaFunc != GL_ALWAYS))
		{
			k |= K_ALPHA;
			k |= (unsigned)(s.alphaFunc & 7) << 9;
		}
		return k;
	}

	bool FxGLES::Build(Prog* p, unsigned key)
	{
		bool lighting = (key & K_LIGHT) != 0, colmat = (key & K_COLMAT) != 0, tex = (key & K_TEX) != 0;
		int texEnv = (key >> 3) & 3;
		bool fog = (key & K_FOG) != 0;
		int fogMode = (key >> 6) & 3;
		bool alpha = (key & K_ALPHA) != 0;
		int alphaFunc = (key >> 9) & 7;

		std::string pre, vs, fs;
		if (Core) pre = "#version 330 core\n";
		else pre = "#version 100\n";

		// the vertex shader
		vs = pre;
		if (Core) vs += "#define attribute in\n#define varying out\n";
		vs +=
			"attribute vec3 aPos; attribute vec3 aNor; attribute vec4 aCol; attribute vec2 aTex;\n"
			"uniform mat4 uMV; uniform mat4 uProj;\n"
			"varying vec4 vCol; varying vec2 vTex; varying float vFog;\n";
		if (lighting)
		{
			vs +=
				"uniform mat3 uNrm; uniform vec4 uGAmb, uMAmb, uMDif, uMSpec, uMEmi; uniform float uShine;\n"
				"uniform vec4 uLAmb[8]; uniform vec4 uLDif[8]; uniform vec4 uLSpec[8]; uniform vec4 uLPos[8];\n"
				"uniform vec4 uLAtt[8]; uniform vec4 uLSpot[8]; uniform float uLExp[8];\n"
				"vec4 lightColor(vec3 e, vec3 n)\n"
				"{\n";
			vs += colmat ? "  vec4 amb = aCol; vec4 dif = aCol;\n" : "  vec4 amb = uMAmb; vec4 dif = uMDif;\n";
			vs +=
				"  vec3 sum = uMEmi.rgb + uGAmb.rgb * amb.rgb;\n"
				"  float vl = length(e);\n"
				"  vec3 vv = (vl > 1e-12) ? -e / vl : -e;\n"
				"  for (int i = 0; i < 8; i++)\n"
				"  {\n"
				"    if (uLAtt[i].w > 0.5)\n"
				"    {\n"
				"      vec3 l; float att = 1.0; bool ok = true;\n"
				"      if (uLPos[i].w == 0.0)\n"
				"      {\n"
				"        l = uLPos[i].xyz; float ll = length(l); if (ll > 1e-12) l = l / ll;\n"
				"      }\n"
				"      else\n"
				"      {\n"
				"        l = uLPos[i].xyz - e; float d = length(l); if (d > 1e-12) l = l / d;\n"
				"        float den = uLAtt[i].x + uLAtt[i].y * d + uLAtt[i].z * d * d;\n"
				"        att = (den > 1e-12) ? 1.0 / den : 1.0;\n"
				"        if (uLSpot[i].w > -1.5)\n"
				"        {\n"
				"          float sd = -dot(l, uLSpot[i].xyz); float dl = length(uLSpot[i].xyz); if (dl > 1e-12) sd = sd / dl;\n"
				"          if (sd < uLSpot[i].w) ok = false;\n"
				"          else if (uLExp[i] > 0.0) att = att * pow(max(sd, 0.0), uLExp[i]);\n"
				"        }\n"
				"      }\n"
				"      if (ok)\n"
				"      {\n"
				"        float ndl = dot(n, l);\n"
				"        vec3 c = uLAmb[i].rgb * amb.rgb;\n"
				"        if (ndl > 0.0)\n"
				"        {\n"
				"          c += ndl * uLDif[i].rgb * dif.rgb;\n"
				"          vec3 h = l + vv; float hl = length(h);\n"
				"          if (hl > 1e-12)\n"
				"          {\n"
				"            float ndh = dot(n, h) / hl;\n"
				"            if (ndh > 0.0) { float sp = (uShine == 0.0) ? 1.0 : pow(ndh, uShine); c += sp * uLSpec[i].rgb * uMSpec.rgb; }\n"
				"          }\n"
				"        }\n"
				"        sum += att * c;\n"
				"      }\n"
				"    }\n"
				"  }\n"
				"  return vec4(clamp(sum, 0.0, 1.0), clamp(dif.a, 0.0, 1.0));\n"
				"}\n";
		}
		vs +=
			"void main()\n"
			"{\n"
			"  vec4 eye = uMV * vec4(aPos, 1.0);\n"
			"  gl_Position = uProj * eye;\n"
			"  gl_PointSize = 1.0;\n"
			"  vTex = aTex;\n"
			"  vFog = abs(eye.z);\n";
		if (lighting)
			vs +=
				"  vec3 n = uNrm * aNor; float nl = length(n); if (nl > 1e-12) n = n / nl;\n"
				"  vCol = lightColor(eye.xyz, n);\n";
		else
			vs += "  vCol = clamp(aCol, 0.0, 1.0);\n";
		vs += "}\n";

		// the fragment shader
		fs = pre;
		if (Core) fs += "#define varying in\n#define texture2D texture\nout vec4 fragColor;\n";
		else fs += "#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\n";
		fs += "varying vec4 vCol; varying vec2 vTex; varying float vFog;\n";
		if (tex) fs += "uniform sampler2D uTex;\n";
		if (alpha) fs += "uniform float uAlphaRef;\n";
		if (fog) fs += "uniform vec4 uFogCol; uniform vec4 uFogP;\n";
		fs += "void main()\n{\n  vec4 c = vCol;\n";
		if (tex)
		{
			fs += "  vec4 t = texture2D(uTex, vTex);\n";
			if (texEnv == 0) fs += "  c = c * t;\n";
			else if (texEnv == 1) fs += "  c.rgb = c.rgb * (1.0 - t.a) + t.rgb * t.a;\n";
			else fs += "  c = t;\n";
		}
		if (alpha)
		{
			static const char* const ops[8] = { NULL, "<", "==", "<=", ">", "!=", ">=", NULL };	// GL_NEVER..GL_ALWAYS = 0x200..0x207
			if (alphaFunc == 0) fs += "  discard;\n";
			else if (ops[alphaFunc]) fs += std::string("  if (!(c.a ") + ops[alphaFunc] + " uAlphaRef)) discard;\n";
		}
		if (fog)
		{
			// uFogP = (density, start, end, 1/(end-start) or 0)
			if (fogMode == 0) fs += "  float f = (uFogP.w == 0.0) ? 1.0 : clamp((uFogP.z - vFog) * uFogP.w, 0.0, 1.0);\n";
			else if (fogMode == 1) fs += "  float f = clamp(exp(-uFogP.x * vFog), 0.0, 1.0);\n";
			else fs += "  float g = uFogP.x * vFog; float f = clamp(exp(-g * g), 0.0, 1.0);\n";
			fs += "  c.rgb = c.rgb * f + uFogCol.rgb * (1.0 - f);\n";
		}
		fs += Core ? "  fragColor = c;\n}\n" : "  gl_FragColor = c;\n}\n";

		unsigned v = Compile(GLX_VERTEX_SHADER, vs);
		unsigned f = v ? Compile(GLX_FRAGMENT_SHADER, fs) : 0;
		if (!v || !f) { if (v) F.DeleteShader(v); return false; }

		unsigned pr = F.CreateProgram();
		F.AttachShader(pr, v);
		F.AttachShader(pr, f);
		F.BindAttribLocation(pr, 0, "aPos");
		F.BindAttribLocation(pr, 1, "aNor");
		F.BindAttribLocation(pr, 2, "aCol");
		F.BindAttribLocation(pr, 3, "aTex");
		F.LinkProgram(pr);
		F.DeleteShader(v);
		F.DeleteShader(f);
		int ok = 0;
		F.GetProgramiv(pr, GLX_LINK_STATUS, &ok);
		if (!ok)
		{
			if (Debug)
			{
				char log[2048]; int n = 0;
				F.GetProgramInfoLog(pr, sizeof(log) - 1, &n, log);
				log[n] = 0;
				fprintf(stderr, "fxgl: link error: %s\n", log);
			}
			F.DeleteProgram(pr);
			return false;
		}

		p->id = pr;
		#define U(n) F.GetUniformLocation(pr, n)
		p->uMV = U("uMV"); p->uProj = U("uProj"); p->uNrm = U("uNrm");
		p->uGAmb = U("uGAmb"); p->uMAmb = U("uMAmb"); p->uMDif = U("uMDif"); p->uMSpec = U("uMSpec"); p->uMEmi = U("uMEmi"); p->uShine = U("uShine");
		p->uLAmb = U("uLAmb"); p->uLDif = U("uLDif"); p->uLSpec = U("uLSpec"); p->uLPos = U("uLPos"); p->uLAtt = U("uLAtt");
		p->uLSpot = U("uLSpot"); p->uLExp = U("uLExp");
		p->uTex = U("uTex"); p->uAlphaRef = U("uAlphaRef"); p->uFogCol = U("uFogCol"); p->uFogP = U("uFogP");
		#undef U
		return true;
	}

	Prog* FxGLES::GetProg(const FxState& s)
	{
		unsigned key = MakeKey(s);
		std::map<unsigned, Prog>::iterator it = Progs.find(key);
		if (it != Progs.end()) return it->second.id ? &it->second : NULL;
		Prog p;
		memset(&p, 0, sizeof(p));
		if (!Build(&p, key)) p.id = 0;
		Progs[key] = p;
		return Progs[key].id ? &Progs[key] : NULL;
	}

	void FxGLES::SetUniforms(Prog* p, const FxState& s)
	{
		F.UniformMatrix4fv(p->uMV, 1, 0, s.mv);
		F.UniformMatrix4fv(p->uProj, 1, 0, s.proj);
		if (p->uNrm >= 0)
		{
			// the matrix of the normals is stored row by row, the matrices of the GL go column by column (and OpenGL ES 2 cannot transpose)
			float nt[9];
			for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) nt[c*3+r] = s.nrm[r*3+c];
			F.UniformMatrix3fv(p->uNrm, 1, 0, nt);
			F.Uniform4fv(p->uGAmb, 1, s.globalAmb);
			F.Uniform4fv(p->uMAmb, 1, s.matAmb);
			F.Uniform4fv(p->uMDif, 1, s.matDif);
			F.Uniform4fv(p->uMSpec, 1, s.matSpec);
			F.Uniform4fv(p->uMEmi, 1, s.matEmi);
			F.Uniform1f(p->uShine, s.shine);
			float amb[32], dif[32], spec[32], pos[32], att[32], spot[32], expo[8];
			for (int i = 0; i < 8; i++)
			{
				const FxLight& l = s.light[i];
				memcpy(amb + 4*i, l.amb, 16); memcpy(dif + 4*i, l.dif, 16); memcpy(spec + 4*i, l.spec, 16); memcpy(pos + 4*i, l.pos, 16);
				att[4*i] = l.att[0]; att[4*i+1] = l.att[1]; att[4*i+2] = l.att[2]; att[4*i+3] = l.on ? 1.0f : 0.0f;
				spot[4*i] = l.dir[0]; spot[4*i+1] = l.dir[1]; spot[4*i+2] = l.dir[2];
				spot[4*i+3] = (l.cut != 180) ? cosf(l.cut * 3.14159265f / 180) : -2.0f;
				expo[i] = l.expo;
			}
			F.Uniform4fv(p->uLAmb, 8, amb); F.Uniform4fv(p->uLDif, 8, dif); F.Uniform4fv(p->uLSpec, 8, spec); F.Uniform4fv(p->uLPos, 8, pos);
			F.Uniform4fv(p->uLAtt, 8, att); F.Uniform4fv(p->uLSpot, 8, spot); F.Uniform1fv(p->uLExp, 8, expo);
		}
		if (p->uTex >= 0) F.Uniform1i(p->uTex, 0);
		if (p->uAlphaRef >= 0) F.Uniform1f(p->uAlphaRef, s.alphaRef);
		if (p->uFogCol >= 0)
		{
			F.Uniform4fv(p->uFogCol, 1, s.fogCol);
			float d = s.fogEnd - s.fogStart;
			F.Uniform4f(p->uFogP, s.fogDens, s.fogStart, s.fogEnd, (d != 0) ? 1.0f / d : 0.0f);
		}
	}

	// ---------------------------------------------------------------------------------------------------------------
	// the state of the pipeline

	void FxGLES::Apply(const FxState& s)
	{
		#define CHG(x) (!Valid || (Cur.x != s.x))
		if (!Valid || (Cur.vpx != s.vpx) || (Cur.vpy != s.vpy) || (Cur.vpw != s.vpw) || (Cur.vph != s.vph)) F.Viewport(s.vpx, s.vpy, s.vpw, s.vph);
		if (CHG(depthTest)) { if (s.depthTest) F.Enable(0x0B71); else F.Disable(0x0B71); }
		if (CHG(depthFunc)) F.DepthFunc(s.depthFunc);
		if (CHG(depthMask)) F.DepthMask(s.depthMask);
		if (CHG(blend)) { if (s.blend) F.Enable(0x0BE2); else F.Disable(0x0BE2); }
		if (CHG(blendSrc) || CHG(blendDst)) F.BlendFunc(s.blendSrc, s.blendDst);
		if (CHG(cull)) { if (s.cull) F.Enable(0x0B44); else F.Disable(0x0B44); }
		if (CHG(cullFace)) F.CullFace(s.cullFace);
		if (CHG(frontFace)) F.FrontFace(s.frontFace);
		if (!Valid || memcmp(Cur.cmask, s.cmask, sizeof(s.cmask))) F.ColorMask(s.cmask[0], s.cmask[1], s.cmask[2], s.cmask[3]);
		if (CHG(stencilTest)) { if (s.stencilTest) F.Enable(0x0B90); else F.Disable(0x0B90); }
		if (CHG(stFunc) || CHG(stRef) || CHG(stMask)) F.StencilFunc(s.stFunc, s.stRef, s.stMask);
		if (CHG(stFail) || CHG(stZFail) || CHG(stZPass)) F.StencilOp(s.stFail, s.stZFail, s.stZPass);
		if (CHG(stWrite)) F.StencilMask(s.stWrite);
		#undef CHG
		Cur = s;
		Valid = true;
	}

	void FxGLES::Clear(unsigned mask, const float* color, float depth, int stencil, const FxState& st)
	{
		if (!Ok) return;
		Apply(st);
		F.ClearColor(color[0], color[1], color[2], color[3]);
		if (F.ClearDepthf) F.ClearDepthf(depth); else F.ClearDepth(depth);
		F.ClearStencil(stencil);
		F.Clear(mask);
	}

	// ---------------------------------------------------------------------------------------------------------------
	// textures

	TexInfo& FxGLES::Tex(unsigned id)
	{
		std::map<unsigned, TexInfo>::iterator it = Texs.find(id);
		if (it != Texs.end()) return it->second;
		TexInfo t;
		F.GenTextures(1, &t.name);
		t.minF = t.magF = t.wrapS = t.wrapT = -1;
		Texs[id] = t;
		return Texs[id];
	}

	static int MapWrap(int w) { return (w == 0x2900) ? GLX_CLAMP_TO_EDGE : w; }		// GL_CLAMP is not in OpenGL ES

	void FxGLES::TexImage(unsigned id, int level, int w, int h, const unsigned char* rgba)
	{
		if (!Ok) return;
		TexInfo& t = Tex(id);
		F.ActiveTexture(GLX_TEXTURE0);
		F.BindTexture(GL_TEXTURE_2D, t.name);
		F.TexImage2D(GL_TEXTURE_2D, level, GLX_RGBA, w, h, 0, GLX_RGBA, GL_UNSIGNED_BYTE, rgba);
	}

	void FxGLES::TexDelete(unsigned id)
	{
		std::map<unsigned, TexInfo>::iterator it = Texs.find(id);
		if (it == Texs.end()) return;
		F.DeleteTextures(1, &it->second.name);
		Texs.erase(it);
	}

	// ---------------------------------------------------------------------------------------------------------------
	// the draw

	void FxGLES::Draw(const FxState& st, int prim, const FxVertex* v, int nv, const unsigned short* idx, int ni)
	{
		if (!Ok) return;
		Prog* p = GetProg(st);
		if (!p) return;
		Apply(st);

		if (p != CurProg) { F.UseProgram(p->id); CurProg = p; }
		SetUniforms(p, st);

		if (st.texture2D)
		{
			TexInfo& t = Tex(st.texture);
			F.ActiveTexture(GLX_TEXTURE0);
			F.BindTexture(GL_TEXTURE_2D, t.name);
			if (t.minF != st.texMin) { F.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, st.texMin); t.minF = st.texMin; }
			if (t.magF != st.texMag) { F.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, st.texMag); t.magF = st.texMag; }
			if (t.wrapS != st.texWrapS) { F.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, MapWrap(st.texWrapS)); t.wrapS = st.texWrapS; }
			if (t.wrapT != st.texWrapT) { F.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, MapWrap(st.texWrapT)); t.wrapT = st.texWrapT; }
		}

		if (Core) F.BindVertexArray(Vao);
		F.BindBuffer(GLX_ARRAY_BUFFER, Vbo);
		F.BufferData(GLX_ARRAY_BUFFER, (GLsizeiptr)nv * sizeof(FxVertex), v, GLX_STREAM_DRAW);
		const int stride = sizeof(FxVertex);
		F.EnableVertexAttribArray(0); F.VertexAttribPointer(0, 3, GL_FLOAT, 0, stride, (const void*)(size_t)0);
		F.EnableVertexAttribArray(1); F.VertexAttribPointer(1, 3, GL_FLOAT, 0, stride, (const void*)(size_t)12);
		F.EnableVertexAttribArray(2); F.VertexAttribPointer(2, 4, GL_FLOAT, 0, stride, (const void*)(size_t)24);
		F.EnableVertexAttribArray(3); F.VertexAttribPointer(3, 2, GL_FLOAT, 0, stride, (const void*)(size_t)40);

		unsigned mode = (prim == GL_LINES) ? GLX_LINES : (prim == GL_POINTS ? GLX_POINTS : GLX_TRIANGLES);
		if (idx)
		{
			F.BindBuffer(GLX_ELEMENT_ARRAY_BUFFER, Ibo);
			F.BufferData(GLX_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)ni * 2, idx, GLX_STREAM_DRAW);
			F.DrawElements(mode, ni, GLX_UNSIGNED_SHORT, (const void*)0);
		}
		else F.DrawArrays(mode, 0, nv);

		if (Debug)
		{
			unsigned e = F.GetError();
			if (e) fprintf(stderr, "fxgl: GL error 0x%x\n", e);
		}
	}
}

FxBackend* FxCreateGLES(bool core)
{
	return new FxGLES(core);
}

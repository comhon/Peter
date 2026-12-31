#include "PetExportC.h"
#include "PetExport.h"
#include <string.h>
#include <stdio.h>

static std::string Native(const char* p)
{
	std::string s = p ? p : "";
#ifndef _WIN32
	for (size_t i = 0; i < s.size(); i++) if (s[i] == '\\') s[i] = '/';
#endif
	return s;
}

int PetExportRun(const PetExportJobC* j, char* err, int errSize)
{
	PetExportJob job;
	job.target = Native(j->target);
	job.program = Native(j->program);
	job.out = Native(j->out);
	job.name = j->name ? j->name : "";
	job.package = j->package ? j->package : "";
	if (j->icon && j->iconW > 0 && j->iconH > 0) { job.icon.assign(j->icon, j->icon + (size_t)j->iconW * j->iconH); job.iconW = j->iconW; job.iconH = j->iconH; }
	job.runtimes = Native(j->runtimes);
	job.keyFile = Native(j->keyFile);
	job.author = j->author ? j->author : "";
	for (const char* p = j->labels; p && *p;)		// lines "language=title"
	{
		const char* e = strchr(p, '\n');
		std::string line(p, e ? (size_t)(e - p) : strlen(p));
		size_t eq = line.find('=');
		if (eq != std::string::npos && eq > 0) job.labels.push_back(std::make_pair(line.substr(0, eq), line.substr(eq + 1)));
		p = e ? e + 1 : p + line.size();
	}
	std::string e;
	bool ok = PetMakeProgram(job, &e);
	if (err && errSize > 0) { strncpy(err, ok ? "" : e.c_str(), errSize - 1); err[errSize - 1] = 0; }
	return ok ? 1 : 0;
}

int PetExportMakeKey(const char* file, const char* author)
{
	PetApkKey k;
	if (!file || !*file || !PetApkKeyMake(author && *author ? author : "Peter author", &k)) return 0;
	Bytes t;
	std::string s = PetApkKeyToText(k);
	t.assign(s.begin(), s.end());
	std::string f = Native(file), tmp = f + ".new";
	if (!PetWriteFile(tmp, t)) return 0;
	return rename(tmp.c_str(), f.c_str()) == 0 ? 1 : 0;
}

const char* PetExportDefaultRuntimes(void) { static std::string s; s = PetDefaultRuntimes(); return s.c_str(); }
const char* PetExportDefaultKeyFile(void) { static std::string s; s = PetDefaultKeyFile(); return s.c_str(); }

int PetExportAvailable(const char* runtimes)
{
	PetRuntimes rt;
	rt.dir = (runtimes && *runtimes) ? Native(runtimes) : PetDefaultRuntimes();
	return (PetFileExists(rt.Linux()) ? 1 : 0) | (PetFileExists(rt.Windows()) ? 2 : 0) | (PetFileExists(rt.AndroidApk()) ? 4 : 0);
}

const char* PetExportPackageName(const char* title) { static std::string s; s = PetPackageName(title ? title : ""); return s.c_str(); }

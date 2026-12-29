#include "Main.h"

/***************************************************************************\
*																			*
*									Soubor									*
*																			*
\***************************************************************************/

#include <stdio.h>

//////////////////////////////////////////////////////////////////////////////
// konstruktor a destruktor

CFile::CFile()
{
	m_File = NULL;
	m_Detached = FALSE;
}

CFile::~CFile()
{
	Close();
}

//////////////////////////////////////////////////////////////////////////////
// otevøení souboru

BOOL CFile::Open()
{
	Close();
	m_File = PlatFOpen(m_Name, "r+b");
	if (m_File == NULL) m_File = PlatFOpen(m_Name, "w+b");
	return m_File != NULL;
}

BOOL CFile::OpenRead()
{
	Close();
	m_File = PlatFOpen(m_Name, "rb");
	return m_File != NULL;
}

BOOL CFile::OpenWrite()
{
	Close();
	m_File = PlatFOpen(m_Name, "r+b");
	if (m_File == NULL) m_File = PlatFOpen(m_Name, "w+b");
	return m_File != NULL;
}

BOOL CFile::OpenNone()
{
	return PlatFileAttr(m_Name) != -1;
}

BOOL CFile::OpenDirectory()
{
	int a = PlatFileAttr(m_Name);
	return (a != -1) && ((a & FILE_ATTRIBUTE_DIRECTORY) != 0);
}

BOOL CFile::Create()
{
	Close();
	m_File = PlatFOpen(m_Name, "w+b");
	return m_File != NULL;
}

BOOL CFile::OpenInput()
{
	Close();
	m_File = stdin;
	m_Detached = TRUE;
	return TRUE;
}

BOOL CFile::OpenOutput()
{
	Close();
	m_File = stdout;
	m_Detached = TRUE;
	return TRUE;
}

BOOL CFile::OpenError()
{
	Close();
	m_File = stderr;
	m_Detached = TRUE;
	return TRUE;
}

//////////////////////////////////////////////////////////////////////////////
// uzavøení souboru

BOOL CFile::Close()
{
	BOOL ok = TRUE;
	if (m_File != NULL)
	{
		if (!m_Detached) ok = (fclose((FILE*)m_File) == 0);
		m_File = NULL;
	}
	m_Detached = FALSE;
	return ok;
}

//////////////////////////////////////////////////////////////////////////////
// ètení a zápis

BOOL CFile::Read(void* buf, int num)
{
	if (m_File == NULL) return FALSE;
	if (num <= 0) return TRUE;
	return fread(buf, 1, (size_t)num, (FILE*)m_File) == (size_t)num;
}

BOOL CFile::Write(const void* buf, int num)
{
	if (m_File == NULL) return FALSE;
	if (num <= 0) return TRUE;
	return fwrite(buf, 1, (size_t)num, (FILE*)m_File) == (size_t)num;
}

BOOL CFile::Delete()
{
	return PlatFileDelete(m_Name);
}

//////////////////////////////////////////////////////////////////////////////
// velikost a typ

int CFile::Size()
{
	if (m_File == NULL) return -1;
	FILE* f = (FILE*)m_File;
	long pos = ftell(f);
	if (fseek(f, 0, SEEK_END) != 0) return -1;
	long size = ftell(f);
	fseek(f, pos < 0 ? 0 : pos, SEEK_SET);
	return (int)size;
}

int CFile::Type()
{
	if (m_File == NULL) return FILE_TYPE_UNKNOWN;
	if (m_Detached) return FILE_TYPE_CHAR;
	return FILE_TYPE_DISK;
}

//////////////////////////////////////////////////////////////////////////////
// èasy souboru (podle jména; vytvoøení = poslední zápis, systém jeho èas nezná)

BOOL CFile::GetCreationTime(FILETIME* time) { return PlatFileTime(m_Name, time, 0); }
BOOL CFile::SetCreationTime(FILETIME* time) { return TRUE; }
BOOL CFile::GetLastRead(FILETIME* time) { return PlatFileTime(m_Name, time, 1); }
BOOL CFile::SetLastRead(FILETIME* time) { return TRUE; }
BOOL CFile::GetLastWrite(FILETIME* time) { return PlatFileTime(m_Name, time, 2); }
BOOL CFile::SetLastWrite(FILETIME* time)
{
	if (m_File != NULL) fflush((FILE*)m_File);
	return PlatFileSetTime(m_Name, time);
}

//////////////////////////////////////////////////////////////////////////////
// atributy

int CFile::Attribute()
{
	return PlatFileAttr(m_Name);
}

BOOL CFile::Attribute(int atr)
{
	return PlatFileSetAttr(m_Name, atr);
}

//////////////////////////////////////////////////////////////////////////////
// ukazatel v souboru

BOOL CFile::Reset()
{
	return Seek(0);
}

int CFile::Seek()
{
	if (m_File == NULL) return -1;
	return (int)ftell((FILE*)m_File);
}

BOOL CFile::Seek(int pos)
{
	if (m_File == NULL) return FALSE;
	return fseek((FILE*)m_File, pos, SEEK_SET) == 0;
}

BOOL CFile::SeekRel(int pos)
{
	if (m_File == NULL) return FALSE;
	return fseek((FILE*)m_File, pos, SEEK_CUR) == 0;
}

BOOL CFile::End()
{
	if (m_File == NULL) return FALSE;
	return fseek((FILE*)m_File, 0, SEEK_END) == 0;
}

//////////////////////////////////////////////////////////////////////////////
// operátor pøiøazení (handle zùstává jen v pùvodním objektu: pøenese se)

const CFile& CFile::operator= (const CFile& file)
{
	if (this == &file) return *this;
	Close();
	m_Name = file.m_Name;
	m_File = file.m_File;
	m_Detached = file.m_Detached;
	((CFile&)file).m_File = NULL;
	((CFile&)file).m_Detached = FALSE;
	return *this;
}


/***************************************************************************\
*																			*
*								Datový buffer								*
*																			*
\***************************************************************************/

CBuf::CBuf()
{
	m_Adr = NULL;
	m_Size = 0;
	m_End = NULL;
}

//////////////////////////////////////////////////////////////////////////////
// kontrola platnosti bloku

BOOL CBuf::IsValid(void* adr, int size)
{
	return ((adr >= m_Adr) && (size >= 0) && ((BYTE*)adr + size <= m_End) && ((BYTE*)adr + size >= (BYTE*)adr));
}

BOOL CBuf::IsNotValid(void* adr, int size)
{
	return !IsValid(adr, size);
}

//////////////////////////////////////////////////////////////////////////////
// adresa NT záhlaví souboru EXE (NULL=není)

IMAGE_NT_HEADERS* CBuf::NTHeader()
{
// kontrola DOS záhlaví
	IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)Adr();
	if (IsNotValid(dos, sizeof(IMAGE_DOS_HEADER)) || (dos->e_magic != IMAGE_DOS_SIGNATURE))
		return NULL;

// adresa NT záhlaví
	int off = dos->e_lfanew;
	if ((off < 0x40) || (off >= 0x1000)) return NULL;
	IMAGE_NT_HEADERS* hdr = (IMAGE_NT_HEADERS*)(Adr() + off);

// kontrola NT záhlaví
	if (IsNotValid(hdr, sizeof(IMAGE_NT_HEADERS)) || (hdr->Signature != IMAGE_NT_SIGNATURE))
		return NULL;

// kontrola velikosti záhlaví vèetnì sekcí
	off = hdr->FileHeader.SizeOfOptionalHeader;
	int sekce = hdr->FileHeader.NumberOfSections;
	if ((sekce < 1) || (sekce > 1000) || (off < 50) || (off > 10000) ||
		IsNotValid(hdr, sizeof(DWORD) + sizeof(IMAGE_FILE_HEADER) + off + sekce * IMAGE_SIZEOF_SECTION_HEADER))
		return NULL;

	return hdr;
}

//////////////////////////////////////////////////////////////////////////////
// nalezení NT sekce souboru EXE (NULL=není)

IMAGE_SECTION_HEADER* CBuf::NTSection(IMAGE_NT_HEADERS* hdr, const char* name)
{
	int num = hdr->FileHeader.NumberOfSections;
	IMAGE_SECTION_HEADER* sec = (IMAGE_SECTION_HEADER*)
		((BYTE*)(&hdr->OptionalHeader) + hdr->FileHeader.SizeOfOptionalHeader);

	for (; num > 0; num--)
	{
		if (strncmp(name, (const char*)sec->Name, 8) == 0) return sec;
		sec++;
	}
	return NULL;
}


/***************************************************************************\
*																			*
*					Soubor naètený do pamìti (jen pro ètení)				*
*																			*
\***************************************************************************/

CFileMap::CFileMap()
{
}

CFileMap::~CFileMap()
{
	Close();
}

BOOL CFileMap::Open(const CString& name)
{
	Close();
	CFile::Name(name);
	if (!OpenRead()) return FALSE;
	int size = CFile::Size();
	if (size < 0) { CFile::Close(); return FALSE; }
	BYTE* buf = (BYTE*)MemGet(size > 0 ? size : 1);
	if (!CFile::Read(buf, size))
	{
		MemFree(buf);
		CFile::Close();
		return FALSE;
	}
	CFile::Close();
	CBuf::AdrSize(buf, size);
	return TRUE;
}

void CFileMap::Close()
{
	if (CBuf::Adr() != NULL)
	{
		MemFree(CBuf::Adr());
		CBuf::AdrSize(NULL, 0);
	}
}


/***************************************************************************\
*																			*
*								Resource data								*
*																			*
\***************************************************************************/

CResource::CResource()
{
}

CResource::~CResource()
{
	Close();
}

BOOL CResource::Open(int id, const char* typ)
{
	const BYTE* data = NULL;
	int size = 0;
	if (!PlatResource(id, typ, &data, &size)) return FALSE;
	CBuf::AdrSize((BYTE*)data, size);
	return TRUE;
}

BOOL CResource::OpenCopy(int id, const char* typ)
{
	if (!Open(id, typ)) return FALSE;
	BYTE* buf = (BYTE*)MemGet(Size());
	MemCopy(buf, Adr(), Size());
	Adr(buf);
	return TRUE;
}

void CResource::CloseCopy()
{
	MemFree(Adr());
	Close();
}

void CResource::Close()
{
	CBuf::AdrSize(NULL, 0);
}

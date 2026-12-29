
/***************************************************************************\
*																			*
*									Soubor									*
*																			*
\***************************************************************************/

// Files of the port: the C library on a UTF-8 name (the original used the Windows API; the platform specific parts are
// in PlatFile.cpp).  The handle is a FILE* (NULL = not open).

class CFile
{
private:
	void*	m_File;				// FILE* (NULL=neotevøen)
	CString	m_Name;				// jméno souboru
	BOOL	m_Detached;			// standardní proud (neuzavírat)

public:
// konstruktor a destruktor
	CFile();
	~CFile();

// odpojení souboru bez uzavøení (napø. konzola)
	inline void Detach() { m_File = NULL; };

// poskytnutí/nastavení jména souboru
	inline void Name(const CString& name) { m_Name = name; };
	inline CString& Name() { return m_Name; };
	inline const CString& Name() const { return m_Name; };

// poskytnutí/nastavení handle souboru (NULL = není otevøen)
	inline void File(void* file) { m_File = file; };
	inline void* File() const { return m_File; };
	inline BOOL IsOpen() const { return m_File != NULL; };

// otevøení souboru pro ètení i zápis
	BOOL Open();

// otevøení souboru pro ètení
	BOOL OpenRead();

// otevøení souboru pro zápis
	BOOL OpenWrite();

// otevøení souboru bez pøístupu (nastavení vlastností) - jen kontrola existence
	BOOL OpenNone();

// otevøení adresáøe (pro nastavení vlastností) - jen kontrola existence
	BOOL OpenDirectory();

// vytvoøení souboru
	BOOL Create();

// uzavøení souboru
	BOOL Close();

// otevøení pro standardní vstup / vıstup / chybovı vıstup (neuzavírat!)
	BOOL OpenInput();
	BOOL OpenOutput();
	BOOL OpenError();

// ètení ze souboru
	BOOL Read(void* buf, int num);

// zápis do souboru
	BOOL Write(const void* buf, int num);

// zrušení souboru (musí bıt uzavøen)
	BOOL Delete();

// poskytnutí velikosti souboru (musí bıt otevøen, -1 = chyba)
	int Size();

// poskytnutí typu souboru (musí bıt otevøen)
	int Type();

// poskytnutí/nastavení èasu vytvoøení, posledního ètení a zápisu (jméno souboru; není-li èas znám, shoduje se)
	BOOL GetCreationTime(FILETIME* time);
	BOOL SetCreationTime(FILETIME* time);
	BOOL GetLastRead(FILETIME* time);
	BOOL SetLastRead(FILETIME* time);
	BOOL GetLastWrite(FILETIME* time);
	BOOL SetLastWrite(FILETIME* time);

// poskytnutí atributù souboru (nemusí bıt otevøen, -1=chyba)
	int Attribute();

// nastavení atributù souboru (nemusí bıt otevøen)
	BOOL Attribute(int atr);

// resetování ukazatele v souboru
	BOOL Reset();

// poskytnutí ukazatele v souboru (-1 = chyba)
	int Seek();

// nastavení ukazatele v souboru
	BOOL Seek(int pos);

// relativní nastavení ukazatele v souboru
	BOOL SeekRel(int pos);

// nastavení ukazatele v souboru na konec
	BOOL End();

// operátor pøiøazení (sdílí handle)
	const CFile& operator= (const CFile& file);
};

#define FILE_TYPE_UNKNOWN	0
#define FILE_TYPE_DISK		1
#define FILE_TYPE_CHAR		2
#define FILE_TYPE_PIPE		3

#define FILE_ATTRIBUTE_READONLY		0x01
#define FILE_ATTRIBUTE_HIDDEN		0x02
#define FILE_ATTRIBUTE_SYSTEM		0x04
#define FILE_ATTRIBUTE_DIRECTORY	0x10
#define FILE_ATTRIBUTE_ARCHIVE		0x20
#define FILE_ATTRIBUTE_TEMPORARY	0x100
#define FILE_ATTRIBUTE_COMPRESSED	0x800
#define FILE_ATTRIBUTE_OFFLINE		0x1000
#define FILE_ATTRIBUTE_NORMAL		0x80


/***************************************************************************\
*																			*
*								Datovı buffer								*
*																			*
\***************************************************************************/

class CBuf
{
private:
	BYTE*	m_Adr;			// adresa bufferu v pamìti
	int		m_Size;			// velikost bufferu
	BYTE*	m_End;			// adresa za koncem bufferu

public:
// konstruktor
	CBuf();

// nastavení adresy a velikosti bufferu
	inline void AdrSize(BYTE* adr, int size)
		{ m_Adr = adr; m_Size = size; m_End = adr + size; };

// poskytnutí/nastavení adresy bufferu
	inline BYTE* Adr() { return m_Adr; };
	inline void Adr(BYTE* adr) { m_Adr = adr; m_End = adr + m_Size; };

// poskytnutí/nastavení velikosti bufferu
	inline int Size() { return m_Size; };
	inline void Size(int size) { m_Size = size; m_End = m_Adr + size; };

// poskytnutí adresy za koncem bufferu
	inline BYTE* End() { return m_End; };

// kontrola platnosti adresy
	inline BOOL IsValid(void* adr) { return ((adr >= m_Adr) && (adr < m_End)); };
	inline BOOL IsNotValid(void* adr) { return ((adr < m_Adr) || (adr >= m_End)); };

// kontrola platnosti bloku
	BOOL IsValid(void* adr, int size);
	BOOL IsNotValid(void* adr, int size);

// adresa NT záhlaví souboru EXE (NULL=není)
	IMAGE_NT_HEADERS* NTHeader();

// nalezení NT sekce souboru EXE (NULL=není)
	IMAGE_SECTION_HEADER* NTSection(IMAGE_NT_HEADERS* hdr, const char* name);
};


/***************************************************************************\
*																			*
*					Soubor naètenı do pamìti (jen pro ètení)				*
*																			*
\***************************************************************************/

// (the original mapped the file into the address space; the port reads it)

class CFileMap : public CBuf, private CFile
{
private:
// nastavení velikosti bufferu
	inline void Size(int size) { CBuf::Size(size); };

// nastavení adresy bufferu
	inline void Adr(BYTE* adr) { CBuf::Adr(adr); };

public:
// konstruktor a destruktor
	CFileMap();
	~CFileMap();

// poskytnutí velikosti souboru
	inline int Size() { return CBuf::Size(); };

// poskytnutí adresy v pamìti (NULL = není otevøeno)
	inline BYTE* Adr() { return CBuf::Adr(); };

// poskytnutí adresy za pamìovım oknem (NULL = není otevøeno)
	inline BYTE* End() { return CBuf::End(); };

// kontrola platnosti adresy
	inline BOOL IsValid(void* adr) { return CBuf::IsValid(adr); };
	inline BOOL IsNotValid(void* adr) { return CBuf::IsNotValid(adr); };

// kontrola platnosti bloku
	inline BOOL IsValid(void* adr, int size) { return CBuf::IsValid(adr, size); };
	inline BOOL IsNotValid(void* adr, int size) { return CBuf::IsNotValid(adr, size); };

// otevøení
	BOOL Open(const CString& name);

// uzavøení (pøi destrukci uzavírá automaticky)
	void Close();
};


/***************************************************************************\
*																			*
*								Resource data								*
*																			*
\***************************************************************************/

// Resources of the runtime (palettes, standard icons, cursors, sounds): data built into the program (PlatRes.cpp).
// The original read them from the program file.

class CResource : public CBuf
{
private:
// nastavení velikosti bufferu
	inline void Size(int size) { CBuf::Size(size); };

// nastavení adresy bufferu
	inline void Adr(BYTE* adr) { CBuf::Adr(adr); };

public:
// konstruktor a destruktor
	CResource();
	~CResource();

// poskytnutí velikosti souboru
	inline int Size() { return CBuf::Size(); };

// poskytnutí adresy v pamìti (NULL = není otevøeno)
	inline BYTE* Adr() { return CBuf::Adr(); };

// poskytnutí adresy za pamìovım oknem (NULL = není otevøeno)
	inline BYTE* End() { return CBuf::End(); };

// kontrola platnosti adresy
	inline BOOL IsValid(void* adr) { return CBuf::IsValid(adr); };
	inline BOOL IsNotValid(void* adr) { return CBuf::IsNotValid(adr); };

// kontrola platnosti bloku
	inline BOOL IsValid(void* adr, int size) { return CBuf::IsValid(adr, size); };
	inline BOOL IsNotValid(void* adr, int size) { return CBuf::IsNotValid(adr, size); };

// otevøení resource (id a typ, napø. "PALIMP")
	BOOL Open(int id, const char* typ);

// otevøení kopie dat (pro monost zápisu, buffer je nutno po pouití zrušit)
	BOOL OpenCopy(int id, const char* typ);

// zrušení bufferu s kopií resource dat
	void CloseCopy();

// uzavøení resource (pøi destrukci uzavírá automaticky)
	void Close();
};

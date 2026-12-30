// Stand-ins of the Windows functions that the shim does not implement yet.  Made by tools/genwinstubs.py.  Do not edit.
#include "WinShim.h"

void PetShimMissing(const char* name);

__attribute__((weak)) UINT SetErrorMode(UINT p0) { PetShimMissing("SetErrorMode"); return UINT(); }
__attribute__((weak)) DWORD GetLastError() { PetShimMissing("GetLastError"); return DWORD(); }
__attribute__((weak)) DWORD SetFilePointer(HANDLE p0, LONG p1, PLONG p2, DWORD p3) { PetShimMissing("SetFilePointer"); return DWORD(); }
__attribute__((weak)) HANDLE CreateFile(LPCSTR p0, DWORD p1, DWORD p2, LPSECURITY_ATTRIBUTES p3, DWORD p4, DWORD p5, HANDLE p6) { PetShimMissing("CreateFile"); return HANDLE(); }
__attribute__((weak)) BOOL FindCloseChangeNotification(HANDLE p0) { PetShimMissing("FindCloseChangeNotification"); return BOOL(); }
__attribute__((weak)) HANDLE FindFirstChangeNotification(LPCSTR p0, BOOL p1, DWORD p2) { PetShimMissing("FindFirstChangeNotification"); return HANDLE(); }
__attribute__((weak)) BOOL FindNextChangeNotification(HANDLE p0) { PetShimMissing("FindNextChangeNotification"); return BOOL(); }
__attribute__((weak)) DWORD GetFileSize(HANDLE p0, LPDWORD p1) { PetShimMissing("GetFileSize"); return DWORD(); }
__attribute__((weak)) BOOL FileTimeToLocalFileTime(const FILETIME *p0, LPFILETIME p1) { PetShimMissing("FileTimeToLocalFileTime"); return BOOL(); }
__attribute__((weak)) HANDLE FindFirstFile(LPCSTR p0, LPWIN32_FIND_DATAA p1) { PetShimMissing("FindFirstFile"); return HANDLE(); }
__attribute__((weak)) BOOL GetDiskFreeSpace(LPCSTR p0, LPDWORD p1, LPDWORD p2, LPDWORD p3, LPDWORD p4) { PetShimMissing("GetDiskFreeSpace"); return BOOL(); }
__attribute__((weak)) UINT GetDriveType(LPCSTR p0) { PetShimMissing("GetDriveType"); return UINT(); }
__attribute__((weak)) DWORD GetFileAttributes(LPCSTR p0) { PetShimMissing("GetFileAttributes"); return DWORD(); }
__attribute__((weak)) BOOL GetFileTime(HANDLE p0, LPFILETIME p1, LPFILETIME p2, LPFILETIME p3) { PetShimMissing("GetFileTime"); return BOOL(); }
__attribute__((weak)) DWORD GetFileType(HANDLE p0) { PetShimMissing("GetFileType"); return DWORD(); }
__attribute__((weak)) UINT GetTempFileName(LPCSTR p0, LPCSTR p1, UINT p2, LPSTR p3) { PetShimMissing("GetTempFileName"); return UINT(); }
__attribute__((weak)) BOOL SetFileTime(HANDLE p0, const FILETIME *p1, const FILETIME *p2, const FILETIME *p3) { PetShimMissing("SetFileTime"); return BOOL(); }
__attribute__((weak)) BOOL CreateDirectory(LPCSTR p0, LPSECURITY_ATTRIBUTES p1) { PetShimMissing("CreateDirectory"); return BOOL(); }
__attribute__((weak)) BOOL DeleteFile(LPCSTR p0) { PetShimMissing("DeleteFile"); return BOOL(); }
__attribute__((weak)) BOOL FindClose(HANDLE p0) { PetShimMissing("FindClose"); return BOOL(); }
__attribute__((weak)) BOOL FindNextFile(HANDLE p0, LPWIN32_FIND_DATAA p1) { PetShimMissing("FindNextFile"); return BOOL(); }
__attribute__((weak)) BOOL GetDiskFreeSpaceExA(LPCSTR p0, PULARGE_INTEGER p1, PULARGE_INTEGER p2, PULARGE_INTEGER p3) { PetShimMissing("GetDiskFreeSpaceExA"); return BOOL(); }
__attribute__((weak)) BOOL GetDiskFreeSpaceExW(LPCWSTR p0, PULARGE_INTEGER p1, PULARGE_INTEGER p2, PULARGE_INTEGER p3) { PetShimMissing("GetDiskFreeSpaceExW"); return BOOL(); }
__attribute__((weak)) BOOL ReadFile(HANDLE p0, LPVOID p1, DWORD p2, LPDWORD p3, LPOVERLAPPED p4) { PetShimMissing("ReadFile"); return BOOL(); }
__attribute__((weak)) BOOL RemoveDirectory(LPCSTR p0) { PetShimMissing("RemoveDirectory"); return BOOL(); }
__attribute__((weak)) BOOL SetFileAttributes(LPCSTR p0, DWORD p1) { PetShimMissing("SetFileAttributes"); return BOOL(); }
__attribute__((weak)) BOOL WriteFile(HANDLE p0, LPCVOID p1, DWORD p2, LPDWORD p3, LPOVERLAPPED p4) { PetShimMissing("WriteFile"); return BOOL(); }
__attribute__((weak)) DWORD GetTempPath(DWORD p0, LPSTR p1) { PetShimMissing("GetTempPath"); return DWORD(); }
__attribute__((weak)) BOOL CloseHandle(HANDLE p0) { PetShimMissing("CloseHandle"); return BOOL(); }
__attribute__((weak)) HANDLE HeapCreate(DWORD p0, SIZE_T p1, SIZE_T p2) { PetShimMissing("HeapCreate"); return HANDLE(); }
__attribute__((weak)) BOOL HeapDestroy(HANDLE p0) { PetShimMissing("HeapDestroy"); return BOOL(); }
__attribute__((weak)) LPVOID HeapAlloc(HANDLE p0, DWORD p1, SIZE_T p2) { PetShimMissing("HeapAlloc"); return LPVOID(); }
__attribute__((weak)) LPVOID HeapReAlloc(HANDLE p0, DWORD p1, LPVOID p2, SIZE_T p3) { PetShimMissing("HeapReAlloc"); return LPVOID(); }
__attribute__((weak)) BOOL HeapFree(HANDLE p0, DWORD p1, LPVOID p2) { PetShimMissing("HeapFree"); return BOOL(); }
__attribute__((weak)) SIZE_T HeapSize(HANDLE p0, DWORD p1, LPCVOID p2) { PetShimMissing("HeapSize"); return SIZE_T(); }
__attribute__((weak)) HGLOBAL LoadResource(HMODULE p0, HRSRC p1) { PetShimMissing("LoadResource"); return HGLOBAL(); }
__attribute__((weak)) int LoadString(HINSTANCE p0, UINT p1, LPSTR p2, int p3) { PetShimMissing("LoadString"); return int(); }
__attribute__((weak)) LPVOID LockResource(HGLOBAL p0) { PetShimMissing("LockResource"); return LPVOID(); }
__attribute__((weak)) DWORD SizeofResource(HMODULE p0, HRSRC p1) { PetShimMissing("SizeofResource"); return DWORD(); }
__attribute__((weak)) HMODULE GetModuleHandle(LPCSTR p0) { PetShimMissing("GetModuleHandle"); return HMODULE(); }
__attribute__((weak)) HMODULE LoadLibrary(LPCSTR p0) { PetShimMissing("LoadLibrary"); return HMODULE(); }
__attribute__((weak)) BOOL FreeLibrary(HMODULE p0) { PetShimMissing("FreeLibrary"); return BOOL(); }
__attribute__((weak)) FARPROC GetProcAddress(HMODULE p0, LPCSTR p1) { PetShimMissing("GetProcAddress"); return FARPROC(); }
__attribute__((weak)) DWORD GetModuleFileName(HMODULE p0, LPSTR p1, DWORD p2) { PetShimMissing("GetModuleFileName"); return DWORD(); }
__attribute__((weak)) BOOL VirtualFree(LPVOID p0, SIZE_T p1, DWORD p2) { PetShimMissing("VirtualFree"); return BOOL(); }
__attribute__((weak)) BOOL UnmapViewOfFile(LPCVOID p0) { PetShimMissing("UnmapViewOfFile"); return BOOL(); }
__attribute__((weak)) LPVOID VirtualAlloc(LPVOID p0, SIZE_T p1, DWORD p2, DWORD p3) { PetShimMissing("VirtualAlloc"); return LPVOID(); }
__attribute__((weak)) LPVOID MapViewOfFile(HANDLE p0, DWORD p1, DWORD p2, DWORD p3, SIZE_T p4) { PetShimMissing("MapViewOfFile"); return LPVOID(); }
__attribute__((weak)) LPSTR GetCommandLine() { PetShimMissing("GetCommandLine"); return LPSTR(); }
__attribute__((weak)) DWORD GetCurrentDirectory(DWORD p0, LPSTR p1) { PetShimMissing("GetCurrentDirectory"); return DWORD(); }
__attribute__((weak)) HANDLE GetStdHandle(DWORD p0) { PetShimMissing("GetStdHandle"); return HANDLE(); }
__attribute__((weak)) void ExitProcess(UINT p0) { PetShimMissing("ExitProcess"); }
__attribute__((weak)) BOOL GetExitCodeProcess(HANDLE p0, LPDWORD p1) { PetShimMissing("GetExitCodeProcess"); return BOOL(); }
__attribute__((weak)) BOOL CreateProcess(LPCSTR p0, LPSTR p1, LPSECURITY_ATTRIBUTES p2, LPSECURITY_ATTRIBUTES p3, BOOL p4, DWORD p5, LPVOID p6, LPCSTR p7, LPSTARTUPINFOA p8, LPPROCESS_INFORMATION p9) { PetShimMissing("CreateProcess"); return BOOL(); }
__attribute__((weak)) void EnterCriticalSection(LPCRITICAL_SECTION p0) { PetShimMissing("EnterCriticalSection"); }
__attribute__((weak)) void LeaveCriticalSection(LPCRITICAL_SECTION p0) { PetShimMissing("LeaveCriticalSection"); }
__attribute__((weak)) void DeleteCriticalSection(LPCRITICAL_SECTION p0) { PetShimMissing("DeleteCriticalSection"); }
__attribute__((weak)) void InitializeCriticalSection(LPCRITICAL_SECTION p0) { PetShimMissing("InitializeCriticalSection"); }
__attribute__((weak)) DWORD WaitForSingleObject(HANDLE p0, DWORD p1) { PetShimMissing("WaitForSingleObject"); return DWORD(); }
__attribute__((weak)) void GetLocalTime(LPSYSTEMTIME p0) { PetShimMissing("GetLocalTime"); }
__attribute__((weak)) BOOL GetVersionEx(LPOSVERSIONINFOA p0) { PetShimMissing("GetVersionEx"); return BOOL(); }
__attribute__((weak)) DWORD GetVersion() { PetShimMissing("GetVersion"); return DWORD(); }
__attribute__((weak)) int WinMain(HINSTANCE p0, HINSTANCE p1, LPSTR p2, int p3) { PetShimMissing("WinMain"); return int(); }
__attribute__((weak)) HGLOBAL GlobalAlloc(UINT p0, SIZE_T p1) { PetShimMissing("GlobalAlloc"); return HGLOBAL(); }
__attribute__((weak)) SIZE_T GlobalSize(HGLOBAL p0) { PetShimMissing("GlobalSize"); return SIZE_T(); }
__attribute__((weak)) LPVOID GlobalLock(HGLOBAL p0) { PetShimMissing("GlobalLock"); return LPVOID(); }
__attribute__((weak)) BOOL GlobalUnlock(HGLOBAL p0) { PetShimMissing("GlobalUnlock"); return BOOL(); }
__attribute__((weak)) HGLOBAL GlobalFree(HGLOBAL p0) { PetShimMissing("GlobalFree"); return HGLOBAL(); }
__attribute__((weak)) int lstrlen(LPCSTR p0) { PetShimMissing("lstrlen"); return int(); }
__attribute__((weak)) HFILE OpenFile(LPCSTR p0, LPOFSTRUCT p1, UINT p2) { PetShimMissing("OpenFile"); return HFILE(); }
__attribute__((weak)) HANDLE CreateFileMapping(HANDLE p0, LPSECURITY_ATTRIBUTES p1, DWORD p2, DWORD p3, DWORD p4, LPCSTR p5) { PetShimMissing("CreateFileMapping"); return HANDLE(); }
__attribute__((weak)) HRSRC FindResource(HMODULE p0, LPCSTR p1, LPCSTR p2) { PetShimMissing("FindResource"); return HRSRC(); }
__attribute__((weak)) UINT GetPrivateProfileInt(LPCSTR p0, LPCSTR p1, INT p2, LPCSTR p3) { PetShimMissing("GetPrivateProfileInt"); return UINT(); }
__attribute__((weak)) DWORD GetPrivateProfileString(LPCSTR p0, LPCSTR p1, LPCSTR p2, LPSTR p3, DWORD p4, LPCSTR p5) { PetShimMissing("GetPrivateProfileString"); return DWORD(); }
__attribute__((weak)) BOOL WritePrivateProfileString(LPCSTR p0, LPCSTR p1, LPCSTR p2, LPCSTR p3) { PetShimMissing("WritePrivateProfileString"); return BOOL(); }
__attribute__((weak)) BOOL CopyFile(LPCSTR p0, LPCSTR p1, BOOL p2) { PetShimMissing("CopyFile"); return BOOL(); }
__attribute__((weak)) BOOL MoveFile(LPCSTR p0, LPCSTR p1) { PetShimMissing("MoveFile"); return BOOL(); }
__attribute__((weak)) BOOL FileTimeToSystemTime(const FILETIME *p0, LPSYSTEMTIME p1) { PetShimMissing("FileTimeToSystemTime"); return BOOL(); }
__attribute__((weak)) BOOL BitBlt(HDC p0, int p1, int p2, int p3, int p4, HDC p5, int p6, int p7, DWORD p8) { PetShimMissing("BitBlt"); return BOOL(); }
__attribute__((weak)) HBITMAP CreateBitmap(int p0, int p1, UINT p2, UINT p3, const void *p4) { PetShimMissing("CreateBitmap"); return HBITMAP(); }
__attribute__((weak)) HDC CreateCompatibleDC(HDC p0) { PetShimMissing("CreateCompatibleDC"); return HDC(); }
__attribute__((weak)) HBITMAP CreateDIBitmap(HDC p0, const BITMAPINFOHEADER *p1, DWORD p2, const void *p3, const BITMAPINFO *p4, UINT p5) { PetShimMissing("CreateDIBitmap"); return HBITMAP(); }
__attribute__((weak)) HFONT CreateFont(int p0, int p1, int p2, int p3, int p4, DWORD p5, DWORD p6, DWORD p7, DWORD p8, DWORD p9, DWORD p10, DWORD p11, DWORD p12, LPCSTR p13) { PetShimMissing("CreateFont"); return HFONT(); }
__attribute__((weak)) HPALETTE CreatePalette(const LOGPALETTE *p0) { PetShimMissing("CreatePalette"); return HPALETTE(); }
__attribute__((weak)) HPEN CreatePen(int p0, int p1, COLORREF p2) { PetShimMissing("CreatePen"); return HPEN(); }
__attribute__((weak)) HBRUSH CreatePatternBrush(HBITMAP p0) { PetShimMissing("CreatePatternBrush"); return HBRUSH(); }
__attribute__((weak)) HBRUSH CreateSolidBrush(COLORREF p0) { PetShimMissing("CreateSolidBrush"); return HBRUSH(); }
__attribute__((weak)) BOOL DeleteDC(HDC p0) { PetShimMissing("DeleteDC"); return BOOL(); }
__attribute__((weak)) BOOL DeleteObject(HGDIOBJ p0) { PetShimMissing("DeleteObject"); return BOOL(); }
__attribute__((weak)) BOOL Ellipse(HDC p0, int p1, int p2, int p3, int p4) { PetShimMissing("Ellipse"); return BOOL(); }
__attribute__((weak)) int EnumFontFamilies(HDC p0, LPCSTR p1, FONTENUMPROCA p2, LPARAM p3) { PetShimMissing("EnumFontFamilies"); return int(); }
__attribute__((weak)) int GetDIBits(HDC p0, HBITMAP p1, UINT p2, UINT p3, LPVOID p4, LPBITMAPINFO p5, UINT p6) { PetShimMissing("GetDIBits"); return int(); }
__attribute__((weak)) COLORREF GetPixel(HDC p0, int p1, int p2) { PetShimMissing("GetPixel"); return COLORREF(); }
__attribute__((weak)) HGDIOBJ GetStockObject(int p0) { PetShimMissing("GetStockObject"); return HGDIOBJ(); }
__attribute__((weak)) BOOL LineTo(HDC p0, int p1, int p2) { PetShimMissing("LineTo"); return BOOL(); }
__attribute__((weak)) BOOL PatBlt(HDC p0, int p1, int p2, int p3, int p4, DWORD p5) { PetShimMissing("PatBlt"); return BOOL(); }
__attribute__((weak)) UINT RealizePalette(HDC p0) { PetShimMissing("RealizePalette"); return UINT(); }
__attribute__((weak)) HGDIOBJ SelectObject(HDC p0, HGDIOBJ p1) { PetShimMissing("SelectObject"); return HGDIOBJ(); }
__attribute__((weak)) HPALETTE SelectPalette(HDC p0, HPALETTE p1, BOOL p2) { PetShimMissing("SelectPalette"); return HPALETTE(); }
__attribute__((weak)) COLORREF SetBkColor(HDC p0, COLORREF p1) { PetShimMissing("SetBkColor"); return COLORREF(); }
__attribute__((weak)) int SetBkMode(HDC p0, int p1) { PetShimMissing("SetBkMode"); return int(); }
__attribute__((weak)) int StretchDIBits(HDC p0, int p1, int p2, int p3, int p4, int p5, int p6, int p7, int p8, const void *p9, const BITMAPINFO *p10, UINT p11, DWORD p12) { PetShimMissing("StretchDIBits"); return int(); }
__attribute__((weak)) COLORREF SetTextColor(HDC p0, COLORREF p1) { PetShimMissing("SetTextColor"); return COLORREF(); }
__attribute__((weak)) UINT SetTextAlign(HDC p0, UINT p1) { PetShimMissing("SetTextAlign"); return UINT(); }
__attribute__((weak)) BOOL GetTextMetrics(HDC p0, LPTEXTMETRICA p1) { PetShimMissing("GetTextMetrics"); return BOOL(); }
__attribute__((weak)) int GetObject(HANDLE p0, int p1, LPVOID p2) { PetShimMissing("GetObject"); return int(); }
__attribute__((weak)) BOOL MoveToEx(HDC p0, int p1, int p2, LPPOINT p3) { PetShimMissing("MoveToEx"); return BOOL(); }
__attribute__((weak)) BOOL TextOut(HDC p0, int p1, int p2, LPCSTR p3, int p4) { PetShimMissing("TextOut"); return BOOL(); }
__attribute__((weak)) BOOL ExtTextOut(HDC p0, int p1, int p2, UINT p3, const RECT *p4, LPCSTR p5, UINT p6, const INT *p7) { PetShimMissing("ExtTextOut"); return BOOL(); }
__attribute__((weak)) BOOL DrawEdge(HDC p0, LPRECT p1, UINT p2, UINT p3) { PetShimMissing("DrawEdge"); return BOOL(); }
__attribute__((weak)) BOOL DrawFrameControl(HDC p0, LPRECT p1, UINT p2, UINT p3) { PetShimMissing("DrawFrameControl"); return BOOL(); }
__attribute__((weak)) BOOL GetMessage(LPMSG p0, HWND p1, UINT p2, UINT p3) { PetShimMissing("GetMessage"); return BOOL(); }
__attribute__((weak)) BOOL TranslateMessage(const MSG *p0) { PetShimMissing("TranslateMessage"); return BOOL(); }
__attribute__((weak)) LRESULT DispatchMessage(const MSG *p0) { PetShimMissing("DispatchMessage"); return LRESULT(); }
__attribute__((weak)) BOOL PeekMessage(LPMSG p0, HWND p1, UINT p2, UINT p3, UINT p4) { PetShimMissing("PeekMessage"); return BOOL(); }
__attribute__((weak)) LRESULT SendMessage(HWND p0, UINT p1, WPARAM p2, LPARAM p3) { PetShimMissing("SendMessage"); return LRESULT(); }
__attribute__((weak)) BOOL PostMessage(HWND p0, UINT p1, WPARAM p2, LPARAM p3) { PetShimMissing("PostMessage"); return BOOL(); }
__attribute__((weak)) LRESULT DefWindowProc(HWND p0, UINT p1, WPARAM p2, LPARAM p3) { PetShimMissing("DefWindowProc"); return LRESULT(); }
__attribute__((weak)) void PostQuitMessage(int p0) { PetShimMissing("PostQuitMessage"); }
__attribute__((weak)) ATOM RegisterClass(const WNDCLASSA *p0) { PetShimMissing("RegisterClass"); return ATOM(); }
__attribute__((weak)) LRESULT CallWindowProc(WNDPROC p0, HWND p1, UINT p2, WPARAM p3, LPARAM p4) { PetShimMissing("CallWindowProc"); return LRESULT(); }
__attribute__((weak)) HWND CreateWindowEx(DWORD p0, LPCSTR p1, LPCSTR p2, DWORD p3, int p4, int p5, int p6, int p7, HWND p8, HMENU p9, HINSTANCE p10, LPVOID p11) { PetShimMissing("CreateWindowEx"); return HWND(); }
__attribute__((weak)) BOOL IsWindow(HWND p0) { PetShimMissing("IsWindow"); return BOOL(); }
__attribute__((weak)) BOOL IsChild(HWND p0, HWND p1) { PetShimMissing("IsChild"); return BOOL(); }
__attribute__((weak)) BOOL DestroyWindow(HWND p0) { PetShimMissing("DestroyWindow"); return BOOL(); }
__attribute__((weak)) BOOL ShowWindow(HWND p0, int p1) { PetShimMissing("ShowWindow"); return BOOL(); }
__attribute__((weak)) BOOL MoveWindow(HWND p0, int p1, int p2, int p3, int p4, BOOL p5) { PetShimMissing("MoveWindow"); return BOOL(); }
__attribute__((weak)) BOOL SetWindowPos(HWND p0, HWND p1, int p2, int p3, int p4, int p5, UINT p6) { PetShimMissing("SetWindowPos"); return BOOL(); }
__attribute__((weak)) BOOL GetWindowPlacement(HWND p0, WINDOWPLACEMENT *p1) { PetShimMissing("GetWindowPlacement"); return BOOL(); }
__attribute__((weak)) HDWP BeginDeferWindowPos(int p0) { PetShimMissing("BeginDeferWindowPos"); return HDWP(); }
__attribute__((weak)) HDWP DeferWindowPos(HDWP p0, HWND p1, HWND p2, int p3, int p4, int p5, int p6, UINT p7) { PetShimMissing("DeferWindowPos"); return HDWP(); }
__attribute__((weak)) BOOL EndDeferWindowPos(HDWP p0) { PetShimMissing("EndDeferWindowPos"); return BOOL(); }
__attribute__((weak)) BOOL IsZoomed(HWND p0) { PetShimMissing("IsZoomed"); return BOOL(); }
__attribute__((weak)) INT_PTR DialogBoxParam(HINSTANCE p0, LPCSTR p1, HWND p2, DLGPROC p3, LPARAM p4) { PetShimMissing("DialogBoxParam"); return INT_PTR(); }
__attribute__((weak)) BOOL EndDialog(HWND p0, INT_PTR p1) { PetShimMissing("EndDialog"); return BOOL(); }
__attribute__((weak)) HWND GetDlgItem(HWND p0, int p1) { PetShimMissing("GetDlgItem"); return HWND(); }
__attribute__((weak)) BOOL OpenClipboard(HWND p0) { PetShimMissing("OpenClipboard"); return BOOL(); }
__attribute__((weak)) BOOL CloseClipboard() { PetShimMissing("CloseClipboard"); return BOOL(); }
__attribute__((weak)) HANDLE SetClipboardData(UINT p0, HANDLE p1) { PetShimMissing("SetClipboardData"); return HANDLE(); }
__attribute__((weak)) HANDLE GetClipboardData(UINT p0) { PetShimMissing("GetClipboardData"); return HANDLE(); }
__attribute__((weak)) UINT RegisterClipboardFormat(LPCSTR p0) { PetShimMissing("RegisterClipboardFormat"); return UINT(); }
__attribute__((weak)) BOOL EmptyClipboard() { PetShimMissing("EmptyClipboard"); return BOOL(); }
__attribute__((weak)) BOOL IsClipboardFormatAvailable(UINT p0) { PetShimMissing("IsClipboardFormatAvailable"); return BOOL(); }
__attribute__((weak)) LPSTR CharUpper(LPSTR p0) { PetShimMissing("CharUpper"); return LPSTR(); }
__attribute__((weak)) LPSTR CharLower(LPSTR p0) { PetShimMissing("CharLower"); return LPSTR(); }
__attribute__((weak)) HWND SetFocus(HWND p0) { PetShimMissing("SetFocus"); return HWND(); }
__attribute__((weak)) HWND GetFocus() { PetShimMissing("GetFocus"); return HWND(); }
__attribute__((weak)) SHORT GetKeyState(int p0) { PetShimMissing("GetKeyState"); return SHORT(); }
__attribute__((weak)) HWND SetCapture(HWND p0) { PetShimMissing("SetCapture"); return HWND(); }
__attribute__((weak)) BOOL ReleaseCapture() { PetShimMissing("ReleaseCapture"); return BOOL(); }
__attribute__((weak)) UINT_PTR SetTimer(HWND p0, UINT_PTR p1, UINT p2, TIMERPROC p3) { PetShimMissing("SetTimer"); return UINT_PTR(); }
__attribute__((weak)) BOOL KillTimer(HWND p0, UINT_PTR p1) { PetShimMissing("KillTimer"); return BOOL(); }
__attribute__((weak)) BOOL EnableWindow(HWND p0, BOOL p1) { PetShimMissing("EnableWindow"); return BOOL(); }
__attribute__((weak)) HACCEL LoadAccelerators(HINSTANCE p0, LPCSTR p1) { PetShimMissing("LoadAccelerators"); return HACCEL(); }
__attribute__((weak)) int TranslateAccelerator(HWND p0, HACCEL p1, LPMSG p2) { PetShimMissing("TranslateAccelerator"); return int(); }
__attribute__((weak)) int GetSystemMetrics(int p0) { PetShimMissing("GetSystemMetrics"); return int(); }
__attribute__((weak)) BOOL SetMenu(HWND p0, HMENU p1) { PetShimMissing("SetMenu"); return BOOL(); }
__attribute__((weak)) HMENU CreateMenu() { PetShimMissing("CreateMenu"); return HMENU(); }
__attribute__((weak)) HMENU CreatePopupMenu() { PetShimMissing("CreatePopupMenu"); return HMENU(); }
__attribute__((weak)) BOOL DestroyMenu(HMENU p0) { PetShimMissing("DestroyMenu"); return BOOL(); }
__attribute__((weak)) DWORD CheckMenuItem(HMENU p0, UINT p1, UINT p2) { PetShimMissing("CheckMenuItem"); return DWORD(); }
__attribute__((weak)) BOOL EnableMenuItem(HMENU p0, UINT p1, UINT p2) { PetShimMissing("EnableMenuItem"); return BOOL(); }
__attribute__((weak)) BOOL TrackPopupMenu(HMENU p0, UINT p1, int p2, int p3, int p4, HWND p5, const RECT *p6) { PetShimMissing("TrackPopupMenu"); return BOOL(); }
__attribute__((weak)) BOOL InsertMenuItem(HMENU p0, UINT p1, BOOL p2, LPCMENUITEMINFOA p3) { PetShimMissing("InsertMenuItem"); return BOOL(); }
__attribute__((weak)) int DrawText(HDC p0, LPCSTR p1, int p2, LPRECT p3, UINT p4) { PetShimMissing("DrawText"); return int(); }
__attribute__((weak)) BOOL UpdateWindow(HWND p0) { PetShimMissing("UpdateWindow"); return BOOL(); }
__attribute__((weak)) HWND GetForegroundWindow() { PetShimMissing("GetForegroundWindow"); return HWND(); }
__attribute__((weak)) BOOL SetForegroundWindow(HWND p0) { PetShimMissing("SetForegroundWindow"); return BOOL(); }
__attribute__((weak)) HDC GetDC(HWND p0) { PetShimMissing("GetDC"); return HDC(); }
__attribute__((weak)) int ReleaseDC(HWND p0, HDC p1) { PetShimMissing("ReleaseDC"); return int(); }
__attribute__((weak)) HDC BeginPaint(HWND p0, LPPAINTSTRUCT p1) { PetShimMissing("BeginPaint"); return HDC(); }
__attribute__((weak)) BOOL EndPaint(HWND p0, const PAINTSTRUCT *p1) { PetShimMissing("EndPaint"); return BOOL(); }
__attribute__((weak)) BOOL InvalidateRect(HWND p0, const RECT *p1, BOOL p2) { PetShimMissing("InvalidateRect"); return BOOL(); }
__attribute__((weak)) int SetScrollPos(HWND p0, int p1, int p2, BOOL p3) { PetShimMissing("SetScrollPos"); return int(); }
__attribute__((weak)) int GetScrollPos(HWND p0, int p1) { PetShimMissing("GetScrollPos"); return int(); }
__attribute__((weak)) BOOL SetScrollRange(HWND p0, int p1, int p2, int p3, BOOL p4) { PetShimMissing("SetScrollRange"); return BOOL(); }
__attribute__((weak)) BOOL GetScrollRange(HWND p0, int p1, LPINT p2, LPINT p3) { PetShimMissing("GetScrollRange"); return BOOL(); }
__attribute__((weak)) BOOL SetWindowText(HWND p0, LPCSTR p1) { PetShimMissing("SetWindowText"); return BOOL(); }
__attribute__((weak)) int GetWindowText(HWND p0, LPSTR p1, int p2) { PetShimMissing("GetWindowText"); return int(); }
__attribute__((weak)) int GetWindowTextLength(HWND p0) { PetShimMissing("GetWindowTextLength"); return int(); }
__attribute__((weak)) BOOL GetClientRect(HWND p0, LPRECT p1) { PetShimMissing("GetClientRect"); return BOOL(); }
__attribute__((weak)) BOOL GetWindowRect(HWND p0, LPRECT p1) { PetShimMissing("GetWindowRect"); return BOOL(); }
__attribute__((weak)) int MessageBox(HWND p0, LPCSTR p1, LPCSTR p2, UINT p3) { PetShimMissing("MessageBox"); return int(); }
__attribute__((weak)) HCURSOR SetCursor(HCURSOR p0) { PetShimMissing("SetCursor"); return HCURSOR(); }
__attribute__((weak)) BOOL GetCursorPos(LPPOINT p0) { PetShimMissing("GetCursorPos"); return BOOL(); }
__attribute__((weak)) HCURSOR GetCursor() { PetShimMissing("GetCursor"); return HCURSOR(); }
__attribute__((weak)) BOOL ClientToScreen(HWND p0, LPPOINT p1) { PetShimMissing("ClientToScreen"); return BOOL(); }
__attribute__((weak)) BOOL ScreenToClient(HWND p0, LPPOINT p1) { PetShimMissing("ScreenToClient"); return BOOL(); }
__attribute__((weak)) HWND ChildWindowFromPointEx(HWND p0, POINT p1, UINT p2) { PetShimMissing("ChildWindowFromPointEx"); return HWND(); }
__attribute__((weak)) DWORD GetSysColor(int p0) { PetShimMissing("GetSysColor"); return DWORD(); }
__attribute__((weak)) BOOL DrawFocusRect(HDC p0, const RECT *p1) { PetShimMissing("DrawFocusRect"); return BOOL(); }
__attribute__((weak)) int FillRect(HDC p0, const RECT *p1, HBRUSH p2) { PetShimMissing("FillRect"); return int(); }
__attribute__((weak)) int FrameRect(HDC p0, const RECT *p1, HBRUSH p2) { PetShimMissing("FrameRect"); return int(); }
__attribute__((weak)) BOOL SetRect(LPRECT p0, int p1, int p2, int p3, int p4) { PetShimMissing("SetRect"); return BOOL(); }
__attribute__((weak)) BOOL OffsetRect(LPRECT p0, int p1, int p2) { PetShimMissing("OffsetRect"); return BOOL(); }
__attribute__((weak)) BOOL PtInRect(const RECT *p0, POINT p1) { PetShimMissing("PtInRect"); return BOOL(); }
__attribute__((weak)) LONG GetWindowLong(HWND p0, int p1) { PetShimMissing("GetWindowLong"); return LONG(); }
__attribute__((weak)) LONG SetWindowLong(HWND p0, int p1, LONG p2) { PetShimMissing("SetWindowLong"); return LONG(); }
__attribute__((weak)) int GetClassName(HWND p0, LPSTR p1, int p2) { PetShimMissing("GetClassName"); return int(); }
__attribute__((weak)) HBITMAP LoadBitmap(HINSTANCE p0, LPCSTR p1) { PetShimMissing("LoadBitmap"); return HBITMAP(); }
__attribute__((weak)) HCURSOR LoadCursor(HINSTANCE p0, LPCSTR p1) { PetShimMissing("LoadCursor"); return HCURSOR(); }
__attribute__((weak)) HICON LoadIcon(HINSTANCE p0, LPCSTR p1) { PetShimMissing("LoadIcon"); return HICON(); }
__attribute__((weak)) int SetScrollInfo(HWND p0, int p1, LPCSCROLLINFO p2, BOOL p3) { PetShimMissing("SetScrollInfo"); return int(); }
__attribute__((weak)) BOOL GetScrollInfo(HWND p0, int p1, LPSCROLLINFO p2) { PetShimMissing("GetScrollInfo"); return BOOL(); }
__attribute__((weak)) BOOL WinHelp(HWND p0, LPCSTR p1, UINT p2, ULONG_PTR p3) { PetShimMissing("WinHelp"); return BOOL(); }
__attribute__((weak)) BOOL SystemParametersInfo(UINT p0, UINT p1, PVOID p2, UINT p3) { PetShimMissing("SystemParametersInfo"); return BOOL(); }
__attribute__((weak)) int MultiByteToWideChar(UINT p0, DWORD p1, LPCCH p2, int p3, LPWSTR p4, int p5) { PetShimMissing("MultiByteToWideChar"); return int(); }
__attribute__((weak)) int WideCharToMultiByte(UINT p0, DWORD p1, LPCWCH p2, int p3, LPSTR p4, int p5, LPCCH p6, LPBOOL p7) { PetShimMissing("WideCharToMultiByte"); return int(); }
__attribute__((weak)) UINT GetACP() { PetShimMissing("GetACP"); return UINT(); }
__attribute__((weak)) int CompareString(LCID p0, DWORD p1, PCNZCH p2, int p3, PCNZCH p4, int p5) { PetShimMissing("CompareString"); return int(); }
__attribute__((weak)) LANGID GetUserDefaultLangID() { PetShimMissing("GetUserDefaultLangID"); return LANGID(); }
__attribute__((weak)) BOOL AllocConsole() { PetShimMissing("AllocConsole"); return BOOL(); }
__attribute__((weak)) BOOL FreeConsole() { PetShimMissing("FreeConsole"); return BOOL(); }
__attribute__((weak)) LONG RegCloseKey(HKEY p0) { PetShimMissing("RegCloseKey"); return LONG(); }
__attribute__((weak)) LONG RegCreateKeyEx(HKEY p0, LPCSTR p1, DWORD p2, LPSTR p3, DWORD p4, REGSAM p5, LPSECURITY_ATTRIBUTES p6, PHKEY p7, LPDWORD p8) { PetShimMissing("RegCreateKeyEx"); return LONG(); }
__attribute__((weak)) LONG RegOpenKeyEx(HKEY p0, LPCSTR p1, DWORD p2, REGSAM p3, PHKEY p4) { PetShimMissing("RegOpenKeyEx"); return LONG(); }
__attribute__((weak)) LONG RegQueryValueEx(HKEY p0, LPCSTR p1, LPDWORD p2, LPDWORD p3, LPBYTE p4, LPDWORD p5) { PetShimMissing("RegQueryValueEx"); return LONG(); }
__attribute__((weak)) LONG RegSetValueEx(HKEY p0, LPCSTR p1, DWORD p2, DWORD p3, const BYTE *p4, DWORD p5) { PetShimMissing("RegSetValueEx"); return LONG(); }
__attribute__((weak)) MCIERROR mciSendCommand(MCIDEVICEID p0, UINT p1, DWORD_PTR p2, DWORD_PTR p3) { PetShimMissing("mciSendCommand"); return MCIERROR(); }
__attribute__((weak)) BOOL PlaySound(LPCSTR p0, HMODULE p1, DWORD p2) { PetShimMissing("PlaySound"); return BOOL(); }
__attribute__((weak)) MMRESULT waveOutOpen(LPHWAVEOUT p0, UINT p1, LPCWAVEFORMATEX p2, DWORD_PTR p3, DWORD_PTR p4, DWORD p5) { PetShimMissing("waveOutOpen"); return MMRESULT(); }
__attribute__((weak)) MMRESULT waveOutClose(HWAVEOUT p0) { PetShimMissing("waveOutClose"); return MMRESULT(); }
__attribute__((weak)) MMRESULT waveOutPrepareHeader(HWAVEOUT p0, LPWAVEHDR p1, UINT p2) { PetShimMissing("waveOutPrepareHeader"); return MMRESULT(); }
__attribute__((weak)) MMRESULT waveOutUnprepareHeader(HWAVEOUT p0, LPWAVEHDR p1, UINT p2) { PetShimMissing("waveOutUnprepareHeader"); return MMRESULT(); }
__attribute__((weak)) MMRESULT waveOutWrite(HWAVEOUT p0, LPWAVEHDR p1, UINT p2) { PetShimMissing("waveOutWrite"); return MMRESULT(); }
__attribute__((weak)) MMRESULT waveOutPause(HWAVEOUT p0) { PetShimMissing("waveOutPause"); return MMRESULT(); }
__attribute__((weak)) MMRESULT waveOutRestart(HWAVEOUT p0) { PetShimMissing("waveOutRestart"); return MMRESULT(); }
__attribute__((weak)) MMRESULT waveOutReset(HWAVEOUT p0) { PetShimMissing("waveOutReset"); return MMRESULT(); }
__attribute__((weak)) MMRESULT waveOutGetPosition(HWAVEOUT p0, LPMMTIME p1, UINT p2) { PetShimMissing("waveOutGetPosition"); return MMRESULT(); }
__attribute__((weak)) MMRESULT waveInOpen(LPHWAVEIN p0, UINT p1, LPCWAVEFORMATEX p2, DWORD_PTR p3, DWORD_PTR p4, DWORD p5) { PetShimMissing("waveInOpen"); return MMRESULT(); }
__attribute__((weak)) MMRESULT waveInClose(HWAVEIN p0) { PetShimMissing("waveInClose"); return MMRESULT(); }
__attribute__((weak)) MMRESULT waveInPrepareHeader(HWAVEIN p0, LPWAVEHDR p1, UINT p2) { PetShimMissing("waveInPrepareHeader"); return MMRESULT(); }
__attribute__((weak)) MMRESULT waveInUnprepareHeader(HWAVEIN p0, LPWAVEHDR p1, UINT p2) { PetShimMissing("waveInUnprepareHeader"); return MMRESULT(); }
__attribute__((weak)) MMRESULT waveInAddBuffer(HWAVEIN p0, LPWAVEHDR p1, UINT p2) { PetShimMissing("waveInAddBuffer"); return MMRESULT(); }
__attribute__((weak)) MMRESULT waveInStart(HWAVEIN p0) { PetShimMissing("waveInStart"); return MMRESULT(); }
__attribute__((weak)) MMRESULT waveInStop(HWAVEIN p0) { PetShimMissing("waveInStop"); return MMRESULT(); }
__attribute__((weak)) MMRESULT waveInReset(HWAVEIN p0) { PetShimMissing("waveInReset"); return MMRESULT(); }
__attribute__((weak)) MMRESULT waveInGetPosition(HWAVEIN p0, LPMMTIME p1, UINT p2) { PetShimMissing("waveInGetPosition"); return MMRESULT(); }
__attribute__((weak)) int send(SOCKET p0, const char *p1, int p2, int p3) { PetShimMissing("send"); return int(); }
__attribute__((weak)) int * _errno() { PetShimMissing("_errno"); return 0; }
__attribute__((weak)) BOOL GetOpenFileName(LPOPENFILENAMEA p0) { PetShimMissing("GetOpenFileName"); return BOOL(); }
__attribute__((weak)) BOOL GetSaveFileName(LPOPENFILENAMEA p0) { PetShimMissing("GetSaveFileName"); return BOOL(); }
__attribute__((weak)) HWND FindText(LPFINDREPLACEA p0) { PetShimMissing("FindText"); return HWND(); }
__attribute__((weak)) BOOL ChooseFont(LPCHOOSEFONTA p0) { PetShimMissing("ChooseFont"); return BOOL(); }
__attribute__((weak)) void InitCommonControls() { PetShimMissing("InitCommonControls"); }
__attribute__((weak)) HIMAGELIST ImageList_Create(int p0, int p1, UINT p2, int p3, int p4) { PetShimMissing("ImageList_Create"); return HIMAGELIST(); }
__attribute__((weak)) BOOL ImageList_Destroy(HIMAGELIST p0) { PetShimMissing("ImageList_Destroy"); return BOOL(); }
__attribute__((weak)) int ImageList_Add(HIMAGELIST p0, HBITMAP p1, HBITMAP p2) { PetShimMissing("ImageList_Add"); return int(); }
__attribute__((weak)) BOOL ImageList_Remove(HIMAGELIST p0, int p1) { PetShimMissing("ImageList_Remove"); return BOOL(); }
__attribute__((weak)) BOOL ImageList_BeginDrag(HIMAGELIST p0, int p1, int p2, int p3) { PetShimMissing("ImageList_BeginDrag"); return BOOL(); }
__attribute__((weak)) void ImageList_EndDrag() { PetShimMissing("ImageList_EndDrag"); }
__attribute__((weak)) BOOL ImageList_DragEnter(HWND p0, int p1, int p2) { PetShimMissing("ImageList_DragEnter"); return BOOL(); }
__attribute__((weak)) BOOL ImageList_DragLeave(HWND p0) { PetShimMissing("ImageList_DragLeave"); return BOOL(); }
__attribute__((weak)) BOOL ImageList_DragMove(int p0, int p1) { PetShimMissing("ImageList_DragMove"); return BOOL(); }
__attribute__((weak)) BOOL ImageList_SetDragCursorImage(HIMAGELIST p0, int p1, int p2, int p3) { PetShimMissing("ImageList_SetDragCursorImage"); return BOOL(); }
__attribute__((weak)) BOOL ImageList_DragShowNolock(BOOL p0) { PetShimMissing("ImageList_DragShowNolock"); return BOOL(); }

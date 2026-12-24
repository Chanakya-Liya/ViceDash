// Only for build.sh (clang on Linux, no Windows SDK): the few Windows declarations Speedometer and the ViceHook
// SDK use. build.bat (Visual Studio) never sees this folder and uses the real <windows.h>.
#pragma once
#include <stddef.h>
#include <stdint.h>

#define WINAPI __stdcall
#define APIENTRY WINAPI
#define DECLSPEC_IMPORT __declspec(dllimport)
#define TRUE 1
#define FALSE 0
#define MAX_PATH 260
#define DLL_PROCESS_ATTACH 1
#define DLL_PROCESS_DETACH 0
#define EXCEPTION_EXECUTE_HANDLER 1
#define MEM_COMMIT 0x1000
#define PAGE_EXECUTE 0x10
#define PAGE_EXECUTE_READ 0x20
#define PAGE_EXECUTE_READWRITE 0x40
#define PAGE_EXECUTE_WRITECOPY 0x80
#define VK_ESCAPE 0x1B

typedef int BOOL;
typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef short SHORT;
typedef unsigned long DWORD;
typedef long LONG;
typedef unsigned long long ULONGLONG;
typedef unsigned long long SIZE_T;
typedef long long LPARAM;
typedef void* LPVOID;
typedef wchar_t WCHAR;
typedef struct HINSTANCE__* HINSTANCE;
typedef HINSTANCE HMODULE;
typedef struct HWND__* HWND;
typedef struct { LONG left, top, right, bottom; } RECT;
typedef struct {
    void* BaseAddress;
    void* AllocationBase;
    DWORD AllocationProtect;
    WORD PartitionId;
    SIZE_T RegionSize;
    DWORD State;
    DWORD Protect;
    DWORD Type;
} MEMORY_BASIC_INFORMATION;
typedef BOOL(WINAPI* WNDENUMPROC)(HWND, LPARAM);

extern "C" {
DECLSPEC_IMPORT DWORD WINAPI GetModuleFileNameW(HMODULE, WCHAR*, DWORD);
DECLSPEC_IMPORT unsigned WINAPI GetPrivateProfileIntW(const WCHAR*, const WCHAR*, int, const WCHAR*);
DECLSPEC_IMPORT DWORD WINAPI GetPrivateProfileStringW(const WCHAR*, const WCHAR*, const WCHAR*, WCHAR*, DWORD, const WCHAR*);
DECLSPEC_IMPORT BOOL WINAPI WritePrivateProfileStringW(const WCHAR*, const WCHAR*, const WCHAR*, const WCHAR*);
DECLSPEC_IMPORT ULONGLONG WINAPI GetTickCount64(void);
DECLSPEC_IMPORT DWORD WINAPI GetCurrentProcessId(void);
DECLSPEC_IMPORT SIZE_T WINAPI VirtualQuery(const void*, MEMORY_BASIC_INFORMATION*, SIZE_T);
DECLSPEC_IMPORT BOOL WINAPI DisableThreadLibraryCalls(HMODULE);
DECLSPEC_IMPORT BOOL WINAPI EnumWindows(WNDENUMPROC, LPARAM);
DECLSPEC_IMPORT DWORD WINAPI GetWindowThreadProcessId(HWND, DWORD*);
DECLSPEC_IMPORT BOOL WINAPI IsWindow(HWND);
DECLSPEC_IMPORT BOOL WINAPI IsWindowVisible(HWND);
DECLSPEC_IMPORT int WINAPI GetClassNameW(HWND, WCHAR*, int);
DECLSPEC_IMPORT BOOL WINAPI GetClientRect(HWND, RECT*);
DECLSPEC_IMPORT SHORT WINAPI GetAsyncKeyState(int);
}

#!/usr/bin/env bash
# Builds bin/Speedometer.asi on Linux (or macOS) with clang and lld, no Windows SDK and no C runtime needed:
# src/compat stands in for <windows.h>, and the import libraries are made from small .def files here.
# Needs clang, lld (lld-link) and llvm-dlltool, LLVM 15 or newer (apt install clang lld llvm).
set -euo pipefail
cd "$(dirname "$0")"
CXX=${CXX:-clang++}
DLLTOOL=${DLLTOOL:-$(command -v llvm-dlltool || ls /usr/bin/llvm-dlltool-* | tail -1)}
LINK=${LINK:-lld-link}
mkdir -p build bin
for lib in kernel32 user32 ntdll; do
  case $lib in
    kernel32) syms="GetModuleFileNameW GetPrivateProfileIntW GetPrivateProfileStringW WritePrivateProfileStringW GetTickCount64 GetCurrentProcessId VirtualQuery DisableThreadLibraryCalls";;
    user32) syms="EnumWindows GetWindowThreadProcessId IsWindow IsWindowVisible GetClassNameW GetClientRect GetAsyncKeyState";;
    ntdll) syms="__C_specific_handler";;
  esac
  { echo "LIBRARY $lib.dll"; echo "EXPORTS"; for s in $syms; do echo "    $s"; done; } > build/$lib.def
  "$DLLTOOL" -m i386:x86-64 -d build/$lib.def -l build/$lib.lib
done
"$DLLTOOL" -m i386:x86-64 -d sdk/vicehook/ViceHook.def -l build/ViceHook.lib
"$CXX" --target=x86_64-pc-windows-msvc -std=c++17 -O2 -ffreestanding -fno-builtin -nostdinc \
  -isystem "$("$CXX" -print-resource-dir)/include" -Isrc/compat -Isdk/vicehook/inc -Isrc \
  -fms-extensions -fms-compatibility -fno-exceptions -fno-rtti -fasynchronous-unwind-tables -fno-stack-protector -mno-stack-arg-probe -fno-threadsafe-statics \
  -DSPEEDO_NOCRT -DWIN32_LEAN_AND_MEAN -Wall -Wno-unused-function -Wno-unknown-pragmas \
  -c src/speedometer.cpp -o build/speedometer.o
"$LINK" /nologo /dll /nodefaultlib /entry:_DllMainCRTStartup /subsystem:windows /opt:ref /Brepro \
  /out:bin/Speedometer.asi build/speedometer.o build/ViceHook.lib build/kernel32.lib build/user32.lib build/ntdll.lib
rm -f bin/Speedometer.lib bin/Speedometer.exp
echo "Built bin/Speedometer.asi"

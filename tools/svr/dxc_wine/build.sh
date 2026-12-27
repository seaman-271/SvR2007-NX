#!/usr/bin/env bash
# Builds out/dxc/dxch.exe with clang + lld (no MinGW, no Windows SDK). out/dxc/dxcompiler.dll: any DXC 1.8 release's.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"; out="$here/../../../out/dxc"; mkdir -p "$out"; cd "$out"
printf 'LIBRARY kernel32.dll\nEXPORTS\n%s\n' "$(printf '%s\n' LoadLibraryW GetProcAddress GetCommandLineW ExitProcess \
  CreateFileW ReadFile WriteFile GetFileSize GetStdHandle VirtualAlloc CloseHandle)" > k32.def
lld-link /lib /def:k32.def /machine:x64 /out:k32.lib 2>/dev/null || llvm-dlltool -m i386:x86-64 -d k32.def -l k32.lib
clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-exceptions -fno-rtti -fno-stack-protector -mno-stack-arg-probe \
  -c "$here/dxch.cpp" -o dxch.obj
lld-link /subsystem:console /entry:Start /nodefaultlib /out:dxch.exe dxch.obj k32.lib

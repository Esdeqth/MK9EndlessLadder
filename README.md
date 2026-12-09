# MK9EndlessLadder
A custom gamemode for Mortal Kombat 9 / Komplete Edition (PC Only)

build from source - 

clang -target i686-pc-windows-msvc -O2 -ffreestanding -fno-stack-protector -fno-builtin -c MenuMemoryTrace.c -o MenuMemoryTrace.obj


lld-link /lib /def:k32.def /machine:x86 /out:k32.lib



lld-link /dll /entry:DllMain@12 /subsystem:windows /machine:x86 /nodefaultlib /out:MK9EndlessSelection.asi MenuMemoryTrace.obj k32.lib

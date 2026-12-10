@echo off
setlocal

nasm -f bin mbr.asm -o mbr.bin
if errorlevel 1 (
	echo [ERROR] NASM build failed. Make sure NASM is installed and in PATH.
	pause
	exit /b 1
)

"C:\Program Files\qemu\qemu-system-i386.exe" -drive format=raw,file=mbr.bin -audiodev sdl,id=snd0 -machine pcspk-audiodev=snd0
if errorlevel 1 (
	echo [ERROR] QEMU failed to launch. Make sure QEMU is installed and in PATH.
	pause
	exit /b 1
)

endlocal


@echo off
chcp 65001 >nul
setlocal

set "VSLANG=1033"

cd /d "%~dp0"

if exist build rmdir /S /Q build

cmake --preset windows ^
    -G "Visual Studio 18 2026" ^
    -A x64 ^
    -T v145 ^
    -DPROJECT_OUTPUT_DIR="%~dp0Output/bin64" ^
    -DTHIRDPARTY_LIB=D:/Backup/ThirdParty_20250624 ^
    -DCMAKE_TOOLCHAIN_FILE=D:/Backup/ThirdParty_20250624/GIT/vcpkg/scripts/buildsystems/vcpkg.cmake ^
    -DVCPKG_TARGET_TRIPLET=x64-windows

pause
endlocal

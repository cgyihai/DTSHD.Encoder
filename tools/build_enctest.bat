@echo off
set VC=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC
"%VC%\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cl /nologo /O1 /MT /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS /Fe:enctest.exe tools\enctest.c src\enc.c src\engine.c src\util.c src\wav.c src\recognizer.c /link ws2_32.lib shlwapi.lib shell32.lib ole32.lib advapi32.lib

@echo off
cl /nologo /O2 /std:c17 /W4 /WX ci_mde_bench.c /Fe:ci_mde_bench.exe
if errorlevel 1 exit /b 1
ci_mde_bench.exe

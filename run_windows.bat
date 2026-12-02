@echo off
cd /d "%~dp0"
cmake -S . -B build
if errorlevel 1 exit /b 1
cmake --build build --config Release
if errorlevel 1 exit /b 1
if exist build\Release\motifs.exe (
  build\Release\motifs.exe --test
  if errorlevel 1 exit /b 1
  build\Release\motifs.exe data results
) else (
  build\motifs.exe --test
  if errorlevel 1 exit /b 1
  build\motifs.exe data results
)
if errorlevel 1 exit /b 1
py -m pip install -r requirements.txt
if errorlevel 1 exit /b 1
py plot_results.py

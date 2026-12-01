@echo off
setlocal

pushd "%~dp0"

cmake -B build -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 exit /b %errorlevel%

cmake --build build --config Release
if errorlevel 1 exit /b %errorlevel%

popd
endlocal

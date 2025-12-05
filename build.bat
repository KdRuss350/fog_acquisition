@echo off
echo 开始构建 Multi_SerialPort_Acquisition...
echo.

qmake -spec win32-g++
mingw32-make

if exist dist rmdir /s /q dist
mkdir dist
copy release\Multi_SerialPort_Acquisition.exe dist\ >nul 2>&1 || copy debug\Multi_SerialPort_Acquisition.exe dist\ >nul 2>&1

cd dist
windeployqt Multi_SerialPort_Acquisition.exe
cd ..

echo.
echo 构建完成！输出目录: dist\
pause
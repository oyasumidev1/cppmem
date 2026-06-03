@echo off
set "CXX=D:\Program Files\msys2\ucrt64\bin\g++.exe"
set "INC=-Iinclude"
set "SRC=src\mem_process.cpp src\mem_rw.cpp src\mem_regions.cpp src\mem_scan.cpp src\mem_ptr.cpp src\mem_patch.cpp"
set "TEST=test\test.cpp"
set "CFLAGS=-std=c++17 -Wall -Wextra -pedantic -O2 -static -finput-charset=utf-8"

"%CXX%" %CFLAGS% %INC% -o cppmem_test.exe %SRC% %TEST%
if errorlevel 1 goto :fail

echo BUILD SUCCESS
exit /b 0
:fail
echo BUILD FAILED
exit /b 1

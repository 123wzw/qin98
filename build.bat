@echo off
REM Build MiniScript with g++ (MinGW) or cl (MSVC)

where g++ >nul 2>nul
if %ERRORLEVEL%==0 (
    echo Building with g++...
    g++ -std=c++17 -O2 -o miniscript.exe ^
        src/main.cpp ^
        src/lexer/lexer.cpp ^
        src/parser/parser.cpp ^
        src/compiler/bytecode.cpp ^
        src/compiler/compiler.cpp ^
        src/vm/vm.cpp ^
        -I src
    if %ERRORLEVEL%==0 echo Build successful: miniscript.exe
    exit /b %ERRORLEVEL%
)

where cl >nul 2>nul
if %ERRORLEVEL%==0 (
    echo Building with MSVC cl...
    cl /EHsc /O2 /std:c++17 /I src ^
        src/main.cpp ^
        src/lexer/lexer.cpp ^
        src/parser/parser.cpp ^
        src/compiler/bytecode.cpp ^
        src/compiler/compiler.cpp ^
        src/vm/vm.cpp ^
        /Fe:miniscript.exe
    if %ERRORLEVEL%==0 echo Build successful: miniscript.exe
    exit /b %ERRORLEVEL%
)

echo Error: No C++ compiler found. Please install g++ (MinGW) or MSVC.
exit /b 1

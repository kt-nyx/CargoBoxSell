@echo off
rem SPDX-License-Identifier: GPL-3.0-or-later
setlocal
cd /d "%~dp0"
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x64" (
    echo Run from an x64 Native Tools Command Prompt for Visual Studio.
    exit /b 1
)
if not exist build mkdir build
pushd build
set "mh=..\third_party\minhook"
set "opts=/nologo /O2 /MT /utf-8 /std:c++20 /EHsc /W4 /I..\src"
cl /nologo /O2 /MT /W3 /c %mh%\src\buffer.c %mh%\src\hook.c %mh%\src\trampoline.c %mh%\src\hde\hde64.c || goto failed
cl %opts% /I%mh%\include /LD ..\src\CargoBoxSell.cpp buffer.obj hook.obj trampoline.obj hde64.obj bcrypt.lib /link /OUT:CargoBoxSell.asi /Brepro || goto failed
cl %opts% /UNDEBUG ..\tests\tests.cpp /Fe:tests.exe || goto failed
tests.exe || goto failed
popd
exit /b 0
:failed
popd
exit /b 1

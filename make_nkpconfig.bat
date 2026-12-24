@echo off
rem ==========================================================================
rem  make_nkpconfig.bat - builds NKPConfig (default.xbe) with the Xbox SDK (XDK)
rem  NKPConfig 2.0 - NKPatcher 1.2 - soilengreen and Claude (Anthropic) 2026
rem
rem  It can be run with a double click: if cl is not in the PATH, the XDK
rem  environment is set from the XDK variable (the XDK installation folder).
rem  (Or open NKPConfig.vcproj with Visual Studio .NET 2003.)
rem ==========================================================================

where cl >nul 2>nul
if not errorlevel 1 goto build
if "%XDK%"=="" (
    echo  cl not found and the XDK variable is not set.
    echo  Run it from the XDK command prompt, or set XDK=folder of the XDK.
    goto error
)
set "PATH=%XDK%\xbox\bin\vc71;%XDK%\xbox\bin;%PATH%"
set "INCLUDE=%XDK%\xbox\include"
set "LIB=%XDK%\xbox\lib"

:build
if not exist obj mkdir obj

cl /nologo /c /O2 /W3 /MT /GF /Gy /DNDEBUG /D_XBOX /Foobj\ nkpconfig.cpp nkpini.cpp ccipatch.cpp
if errorlevel 1 goto error

link /nologo /OUT:obj\NKPConfig.exe /SUBSYSTEM:XBOX /FIXED:NO /INCREMENTAL:NO /OPT:REF /OPT:ICF /MAP:obj\NKPConfig.map ^
     obj\nkpconfig.obj obj\nkpini.obj obj\ccipatch.obj xapilib.lib d3d8.lib xboxkrnl.lib libcmt.lib
if errorlevel 1 goto error

rem  Title ID 4E4B0012 = "NK" + 0012 (NKPatcher 1.2)
rem  title image (icon inside the XBE): titleimage.bmp -> titleimage.xbx
set TITLEIMG=
bundler titleimage.rdf -o obj\titleimage.xbx
if errorlevel 1 (
    echo.
    echo  WARNING: bundler failed, default.xbe is built without the icon.
    echo.
) else (
    set "TITLEIMG=/TITLEIMAGE:obj\titleimage.xbx"
)

imagebld /nologo /STACK:65536 /TESTNAME:"NKPConfig" /TESTID:0x4E4B0012 %TITLEIMG% /OUT:default.xbe obj\NKPConfig.exe
if errorlevel 1 goto error

echo.
echo  default.xbe OK (NKPConfig)
goto end

:error
echo.
echo  *** ERROR ***

:end
pause

@echo off
setlocal

:: XBMC-360 Build Script
:: Usage: Build.bat [Debug|Release]
:: If no argument given, prompts for selection.

set PLATFORM=Xbox 360

:: Handle command-line argument or prompt
if /i "%~1"=="Debug" (
    set CONFIG=Debug
    goto :config_set
)
if /i "%~1"=="Release" (
    set CONFIG=Release
    goto :config_set
)
if not "%~1"=="" (
    echo ERROR: Invalid configuration "%~1". Use Debug or Release.
    exit /b 1
)

echo Select build configuration:
echo   [1] Debug
echo   [2] Release
echo.
set /p CHOICE="Enter choice (1 or 2): "

if "%CHOICE%"=="1" (
    set CONFIG=Debug
) else if "%CHOICE%"=="2" (
    set CONFIG=Release
) else (
    echo ERROR: Invalid choice. Enter 1 or 2.
    exit /b 1
)

:config_set

:: Try to find MSBuild
set MSBUILD=
if exist "%ProgramFiles(x86)%\MSBuild\14.0\Bin\MSBuild.exe" (
    set "MSBUILD=%ProgramFiles(x86)%\MSBuild\14.0\Bin\MSBuild.exe"
) else if exist "%ProgramFiles(x86)%\MSBuild\12.0\Bin\MSBuild.exe" (
    set "MSBUILD=%ProgramFiles(x86)%\MSBuild\12.0\Bin\MSBuild.exe"
) else if exist "%ProgramFiles(x86)%\MSBuild\4.0\Bin\MSBuild.exe" (
    set "MSBUILD=%ProgramFiles(x86)%\MSBuild\4.0\Bin\MSBuild.exe"
) else if exist "%SystemRoot%\Microsoft.NET\Framework\v4.0.30319\MSBuild.exe" (
    set "MSBUILD=%SystemRoot%\Microsoft.NET\Framework\v4.0.30319\MSBuild.exe"
)

if "%MSBUILD%"=="" (
    echo ERROR: MSBuild not found. Ensure Visual Studio or .NET Framework is installed.
    exit /b 1
)

echo ============================================
echo  XBMC-360 %CONFIG% Build
echo  MSBuild: %MSBUILD%
echo  Config:  %CONFIG%^|%PLATFORM%
echo ============================================
echo.

:: Track errors
set FAILED=0

:: --- Libraries ---

echo [1/13] Building ffmpeg...
"%MSBUILD%" "lib\ffmpeg\vcproj\ffmpeg_msvc.sln" /p:Configuration=%CONFIG% /p:Platform="%PLATFORM%" /m /nologo /v:minimal
if errorlevel 1 (
    echo FAILED: ffmpeg
    set FAILED=1
)

echo.
echo [2/13] Building freetype...
"%MSBUILD%" "lib\freetype\freetype.sln" /p:Configuration=%CONFIG% /p:Platform="%PLATFORM%" /m /nologo /v:minimal
if errorlevel 1 (
    echo FAILED: freetype
    set FAILED=1
)

echo.
echo [3/13] Building libcurl...
"%MSBUILD%" "lib\libcurl\libcurl.sln" /p:Configuration=%CONFIG% /p:Platform="%PLATFORM%" /m /nologo /v:minimal
if errorlevel 1 (
    echo FAILED: libcurl
    set FAILED=1
)

echo.
echo [4/13] Building libsmb2...
"%MSBUILD%" "lib\libsmb2\libsmb2.sln" /p:Configuration=%CONFIG% /p:Platform="%PLATFORM%" /m /nologo /v:minimal
if errorlevel 1 (
    echo FAILED: libsmb2
    set FAILED=1
)

echo.
echo [5/13] Building libPlatinum (UPnP)...
"%MSBUILD%" "lib\libUPnP\libPlatinum.sln" /p:Configuration=%CONFIG% /p:Platform="%PLATFORM%" /m /nologo /v:minimal
if errorlevel 1 (
    echo FAILED: libPlatinum
    set FAILED=1
)

echo.
echo [6/13] Building sqlite3...
"%MSBUILD%" "lib\sqlite3\sqlite3.sln" /p:Configuration=%CONFIG% /p:Platform="%PLATFORM%" /m /nologo /v:minimal
if errorlevel 1 (
    echo FAILED: sqlite3
    set FAILED=1
)

echo.
echo [7/13] Building libiconv...
"%MSBUILD%" "lib\libiconv\libiconv.sln" /p:Configuration=%CONFIG% /p:Platform="%PLATFORM%" /m /nologo /v:minimal
if errorlevel 1 (
    echo FAILED: libiconv
    set FAILED=1
)

echo.
echo [8/13] Building libid3tag...
"%MSBUILD%" "lib\libid3tag\libid3tag.sln" /p:Configuration=%CONFIG% /p:Platform="%PLATFORM%" /m /nologo /v:minimal
if errorlevel 1 (
    echo FAILED: libid3tag
    set FAILED=1
)

echo.
echo [9/15] Building libmicrohttpd...
"%MSBUILD%" "lib\libmicrohttpd\libmicrohttpd.vcxproj" /p:Configuration=%CONFIG% /p:Platform="%PLATFORM%" /m /nologo /v:minimal
if errorlevel 1 (
    echo FAILED: libmicrohttpd
    set FAILED=1
)

echo.
echo [10/15] Building libPython...
"%MSBUILD%" "lib\libPython\libPython.vcxproj" /p:Configuration=%CONFIG% /p:Platform="%PLATFORM%" /m /nologo /v:minimal
if errorlevel 1 (
    echo FAILED: libPython
    set FAILED=1
)

:: --- Sources ---

echo.
echo [11/17] Building libdvdread...
"%MSBUILD%" "lib\libdvdread\libdvdread.sln" /p:Configuration=%CONFIG% /p:Platform="%PLATFORM%" /m /nologo /v:minimal
if errorlevel 1 (
    echo FAILED: libdvdread
    set FAILED=1
)

echo.
echo [12/17] Building libdvdnav...
"%MSBUILD%" "lib\libdvdnav\libdvdnav.sln" /p:Configuration=%CONFIG% /p:Platform="%PLATFORM%" /m /nologo /v:minimal
if errorlevel 1 (
    echo FAILED: libdvdnav
    set FAILED=1
)

echo.
echo [13/17] Building libjpeg...
"%MSBUILD%" "lib\libjpeg\libjpeg.sln" /p:Configuration=%CONFIG% /p:Platform="%PLATFORM%" /m /nologo /v:minimal
if errorlevel 1 (
    echo FAILED: libjpeg
    set FAILED=1
)

echo.
echo [14/17] Building libmad...
"%MSBUILD%" "sources\PAPlayer\libmad\libmad.sln" /p:Configuration=%CONFIG% /p:Platform="%PLATFORM%" /m /nologo /v:minimal
if errorlevel 1 (
    echo FAILED: libmad
    set FAILED=1
)

echo.
echo [15/17] Building libFlac...
"%MSBUILD%" "sources\PAPlayer\libFlac\libFlac.sln" /p:Configuration=%CONFIG% /p:Platform="%PLATFORM%" /m /nologo /v:minimal
if errorlevel 1 (
    echo FAILED: libFlac
    set FAILED=1
)

echo.
echo [16/17] Building 360MilkDrop2...
echo [16/17] Building skipped!
@REM "%MSBUILD%" "sources\360MilkDrop2\360MilkDrop2.sln" /p:Configuration=%CONFIG% /p:Platform="%PLATFORM%" /m /nologo /v:minimal
@REM if errorlevel 1 (
@REM     echo FAILED: 360MilkDrop2
@REM     set FAILED=1
@REM )

:: --- Main Project ---

echo.
echo [17/17] Building xbmc360...
"%MSBUILD%" "xbmc360.sln" /p:Configuration=%CONFIG% /p:Platform="%PLATFORM%" /m /nologo /v:minimal
if errorlevel 1 (
    echo FAILED: xbmc360
    set FAILED=1
)

SET DEST=BUILD
SET COMPRESS=C:\Program Files\7-zip\7z.exe

if %FAILED%==0 CALL :MAKE_BUILD %DEST% || set FAILED=1
if %FAILED%==0 CALL :COMPRESS %DEST% || set FAILED=1

:: --- Summary ---

echo.
echo ============================================
if %FAILED%==1 (
    echo  BUILD COMPLETED WITH ERRORS
    echo ============================================
    exit /b 1
) else (
    echo  BUILD SUCCESSFUL
    echo ============================================
    exit /b 0
)

:MAKE_BUILD

  IF EXIST %~1 RMDIR %~1 /S /Q
  MKDIR %~1 || EXIT /B 1

  ECHO Copying files to %~1 ...

  COPY /Y %CONFIG%\xbmc360.xex %~1\default.xex || EXIT /B 1

  ECHO .svn>exclude.txt
  ECHO Thumbs.db>>exclude.txt
  ECHO Desktop.ini>>exclude.txt
  ECHO dsstdfx.bin>>exclude.txt
  ECHO Splash_2007.png>>exclude.txt
  ECHO Splash_2008.png>>exclude.txt
  ECHO Splash_2014.png>>exclude.txt
  ECHO exclude.txt>>exclude.txt
  ECHO version.txt>>exclude.txt
  ECHO addons\script.python.tools>>exclude.txt

  mkdir %~1\home
  xcopy userdata %~1\home\userdata /E /Q /I /Y /EXCLUDE:exclude.txt || EXIT /B 1
  xcopy *.txt %~1 /EXCLUDE:exclude.txt

  cd "addons/skin.estuary" || EXIT /B 1
  CALL build.bat --target x360 || EXIT /B 1
  cd ..\..
  xcopy "addons/skin.estuary\BUILD\skin.estuary" "%~1\addons\skin.estuary" /E /Q /I /Y /EXCLUDE:exclude.txt || EXIT /B 1

  ECHO addons\skin>>exclude.txt
  xcopy addons %~1\addons /E /Q /I /Y /EXCLUDE:exclude.txt || EXIT /B 1
  xcopy system %~1\system /E /Q /I /Y /EXCLUDE:exclude.txt || EXIT /B 1
  xcopy media   %~1\media   /E /Q /I /Y /EXCLUDE:exclude.txt || EXIT /B 1
  IF EXIST updater.xex (
    xcopy updater.xex %~1 /Y /Q
  )

  del exclude.txt
  GOTO:EOF


:COMPRESS
  ECHO ------------------------------------------------------------
  ECHO Compressing build to Xodi.zip file...
  ECHO ------------------------------------------------------------
  IF EXIST "%COMPRESS%" (
    DEL Xodi.zip
    DEL Xodi.tar
    "%COMPRESS%" a Xodi.zip "%~1" || EXIT /B 1
    "%COMPRESS%" a Xodi.tar "%~1" || EXIT /B 1
  ) ELSE (
    ECHO 7-Zip not installed!  Skipping compression...
  )
  ECHO ------------------------------------------------------------
  GOTO:EOF

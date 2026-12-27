@echo off
setlocal
set "TARGET=ogxbox"
if not "%~1"=="" (
    if /i not "%~1"=="--target" goto :usage
    if /i not "%~2"=="ogxbox" if /i not "%~2"=="x360" goto :usage
    if not "%~3"=="" goto :usage
    set "TARGET=%~2"
)

cd /d "%~dp0" || exit /b 1
ECHO ----------------------------------------
echo Creating Estuary Build Folder
IF EXIST BUILD rmdir BUILD /S /Q
md BUILD

Echo .svn>exclude.txt
Echo .git>exclude.txt
Echo Thumbs.db>>exclude.txt
Echo Desktop.ini>>exclude.txt
Echo dsstdfx.bin>>exclude.txt
Echo exclude.txt>>exclude.txt

ECHO ----------------------------------------
ECHO Creating XPR File...
if /i "%TARGET%"=="x360" (
    START /B /WAIT ..\..\tools\XBMC360Tex\Release\XBMC360Tex -input media -output media\Textures.xpr
) else (
    START /B /WAIT ..\..\tools\XBMCTex\dist\XBMCTex -input media -output media -noprotect
)
if errorlevel 1 exit /b 1

ECHO ----------------------------------------
ECHO Copying XPR File...
xcopy "media\Textures.xpr" "BUILD\skin.estuary\media\" /Q /I /Y

ECHO ----------------------------------------
ECHO Cleaning Up...
del "media\Textures.xpr"

ECHO ----------------------------------------
ECHO XPR Texture Files Created...
ECHO Building Skin Directory...
xcopy "extras" "BUILD\skin.estuary\extras" /E /Q /I /Y /EXCLUDE:exclude.txt
xcopy "fonts" "BUILD\skin.estuary\fonts" /E /Q /I /Y /EXCLUDE:exclude.txt
xcopy "playlists" "BUILD\skin.estuary\playlists" /E /Q /I /Y /EXCLUDE:exclude.txt
xcopy "resources" "BUILD\skin.estuary\resources" /E /Q /I /Y /EXCLUDE:exclude.txt
xcopy "xml\*.*" "BUILD\skin.estuary\xml\" /Q /I /Y /EXCLUDE:exclude.txt
xcopy "colors\*.*" "BUILD\skin.estuary\colors\" /Q /I /Y /EXCLUDE:exclude.txt
xcopy "language" "BUILD\skin.estuary\language" /E /Q /I /Y /EXCLUDE:exclude.txt

del exclude.txt

copy *.xml "BUILD\skin.estuary\"
copy *.txt "BUILD\skin.estuary\"
exit /b %ERRORLEVEL%

:usage
echo Usage: build.bat [--target ogxbox^|x360]
exit /b 1

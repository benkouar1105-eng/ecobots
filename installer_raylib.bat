@echo off
REM ---------------------------------------------------------------
REM  Installe raylib 5.5 dans le dossier raylib\ du projet EcoBots.
REM  raylib est telecharge puis compile avec VOTRE gcc (MinGW), pour
REM  etre sur qu'il est compatible. A lancer une seule fois :
REM  double-clic sur ce fichier, ou "installer_raylib.bat" dans un
REM  terminal ouvert dans le dossier du projet.
REM  Il faut git, gcc et mingw32-make dans le PATH.
REM ---------------------------------------------------------------
setlocal
cd /d "%~dp0"

if exist raylib\lib\libraylib.a (
    echo raylib est deja installe dans raylib\
    goto fin
)

where gcc >nul 2>nul || (echo ERREUR : gcc introuvable dans le PATH. & goto erreur)
where git >nul 2>nul || (echo ERREUR : git introuvable dans le PATH. & goto erreur)
where mingw32-make >nul 2>nul || (echo ERREUR : mingw32-make introuvable dans le PATH. & goto erreur)

set SOURCES=%TEMP%\raylib-5.5-src
if not exist "%SOURCES%\src\raylib.h" (
    echo Telechargement de raylib 5.5...
    git clone --depth 1 --branch 5.5 https://github.com/raysan5/raylib.git "%SOURCES%" || goto erreur
)

echo Compilation de raylib (une minute environ)...
mingw32-make -C "%SOURCES%\src" PLATFORM=PLATFORM_DESKTOP || goto erreur

mkdir raylib\include 2>nul
mkdir raylib\lib 2>nul
copy /y "%SOURCES%\src\raylib.h"  raylib\include\ >nul
copy /y "%SOURCES%\src\raymath.h" raylib\include\ >nul
copy /y "%SOURCES%\src\rlgl.h"    raylib\include\ >nul
copy /y "%SOURCES%\src\libraylib.a" raylib\lib\ >nul
echo raylib est installe dans raylib\ : vous pouvez compiler EcoBots.
goto fin

:erreur
echo L'installation de raylib a echoue.
exit /b 1

:fin
endlocal

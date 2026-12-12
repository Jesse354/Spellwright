@echo off
rem Turns this folder into a git repository with CommonLibSSE-NG pinned as a submodule.
rem Run it once, from inside this folder, in a normal Command Prompt (git must be installed).

where git >nul 2>nul
if errorlevel 1 (
	echo Git was not found. Install Git for Windows first: https://git-scm.com/download/win
	exit /b 1
)

if exist .git (
	echo This folder is already a git repository. Nothing to do.
	exit /b 0
)

git init -b main || exit /b 1

git submodule add -b ng https://github.com/alandtse/CommonLibSSE-NG.git lib/commonlibsse-ng || exit /b 1

pushd lib\commonlibsse-ng
git checkout v16.13.0 || (popd & exit /b 1)
popd

git add -A || exit /b 1
git commit -m "Stage 1: bare plugin, CommonLibSSE-NG v16.13.0" || exit /b 1

echo.
echo Done. Next: create an empty repository on GitHub, then run:
echo   git remote add origin https://github.com/YOUR-NAME/YOUR-REPO.git
echo   git push -u origin main

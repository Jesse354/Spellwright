@echo off
rem Rebuilds the git repository for this folder and replaces what is on GitHub.
rem Run once, from inside this folder, in a normal Command Prompt.

where git >nul 2>nul
if errorlevel 1 (
	echo Git was not found.
	exit /b 1
)
if exist .git (
	echo This folder already has a .git folder. Delete or rename it first.
	exit /b 1
)

git init -b main || exit /b 1
git submodule add -b ng https://github.com/alandtse/CommonLibSSE-NG.git lib/commonlibsse-ng || exit /b 1
pushd lib\commonlibsse-ng
git checkout v16.13.0 || (popd & exit /b 1)
popd

git add -A || exit /b 1
git commit -m "Spellwright: restored project, stage 3a" || exit /b 1

git remote add origin https://github.com/Jesse354/Spellwright.git || exit /b 1
git fetch origin
git push --set-upstream --force-with-lease origin main || exit /b 1

echo.
echo Done. Open the Actions tab on GitHub: a "Build plugin" run should start.

@echo off
chcp 65001 >nul
cd /d "%~dp0"
echo === GROP (public) ===
git add -A
git commit -m "vault backup: %date% %time%"
echo -- fetch phone sync commits and merge (local wins on conflicts) --
git fetch origin
git merge origin/main -X ours --no-edit -m "merge mobile sync into PC vault"
git push origin HEAD
echo.
echo === GROP_private ===
cd /d "%~dp0private"
git add -A
git commit -m "vault backup: %date% %time%"
git fetch origin
git merge origin/main -X ours --no-edit -m "merge remote into PC vault"
git push origin HEAD
echo.
cd /d "%~dp0"
echo === status (no "ahead"/"behind" = OK) ===
git status -sb | findstr /b "##"
git -C private status -sb | findstr /b "##"
echo.
echo === orphan check (warning only) ===
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0vault-orphans.ps1"
echo.
echo If you see "rejected", "error" or "CONFLICT" above, send a screenshot.
pause

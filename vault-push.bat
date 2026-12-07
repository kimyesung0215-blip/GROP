@echo off
chcp 65001 >nul
cd /d "%~dp0"
echo === GROP (public) ===
git add -A
git commit -m "vault backup: 2026-12-07 34th main measurement records (STATE, decisions, raw)"
git push origin HEAD
echo.
echo === GROP_private ===
cd /d "%~dp0private"
git add -A
git commit -m "vault backup: 2026-12-07 raw records (11/09-13 session, 12/05 shared chat)"
git push origin HEAD
echo.
cd /d "%~dp0"
echo === status ===
git status -sb | findstr /b "##"
git -C private status -sb | findstr /b "##"
echo.
echo Done. If you see "rejected" or "error" above, send a screenshot.
pause

@echo off
echo Closing overlay...
taskkill /f /im DivResOverlay.exe >nul 2>nul
taskkill /f /im DivisionResurgence-Win64-Shipping.exe >nul 2>nul
timeout /t 2 /nobreak >nul

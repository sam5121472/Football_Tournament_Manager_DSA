@echo off
gcc -std=c99 -Wall -o football.exe football.c
if errorlevel 1 (pause & exit /b 1)
football.exe

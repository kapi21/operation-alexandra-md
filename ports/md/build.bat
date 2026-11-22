@echo off
set GDK=C:\SGDK
set GDK_WIN=C:\SGDK
cd /d "%~dp0"
C:\SGDK\bin\make.exe -f C:\SGDK\makefile.gen %*

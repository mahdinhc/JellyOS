@echo off
setlocal

set CFLAGS=-O2 -std=gnu11 -Wall -Wno-misleading-indentation -Wno-unused-function
set CORE=src\gfx.c src\num.c src\expr.c src\tables.c src\mathx.c src\mem.c src\layout.c src\editor.c src\calc.c src\ui.c src\qr.c src\font_data.c src\app_calc.c src\grid.c src\app_stat.c src\widgets.c src\app_dist.c src\app_table.c src\app_eq.c src\app_sheet.c src\app_mat.c src\app_misc.c src\xapp.c src\app_graph.c src\app_lin.c src\scenes.c src\app_patterns.c src\browse.c src\app_astro.c src\astro_art.c src\ephem.c src\app_theories.c src\th_text.c src\th_string.c src\th_time.c src\th_travel.c src\th_einstein.c src\th_euclid.c src\th_dims.c src\th_quantum.c src\th_cosmo.c src\th_physics.c src\th_life.c src\th_chaos.c src\app_sys.c src\app_prog.c src\app_logic.c src\app_mol.c src\app_prot.c src\face.c src\avatar.c src\mscenes.c

echo Compiling resources...
windres emu\emu_win32.rc -O coff -o emu\emu_win32.res
if errorlevel 1 exit /b 1

echo Building jelly-emu.exe...
gcc %CFLAGS% -mwindows -o jelly-emu.exe emu\emu_win32.c emu\emu_ui.c emu\emu_win32.res %CORE% -lgdi32 -luser32 -lcomctl32 -lm
if errorlevel 1 exit /b 1

echo Build succeeded: jelly-emu.exe

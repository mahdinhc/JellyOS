ifeq ($(OS),Windows_NT)
CC := gcc
endif
CC ?= gcc
CFLAGS ?= -O2 -std=gnu11 -Wall -Wno-misleading-indentation -Wno-unused-function
CORE = src/gfx.c src/num.c src/expr.c src/tables.c src/mathx.c src/mem.c src/layout.c src/editor.c src/calc.c src/ui.c src/qr.c src/font_data.c src/app_calc.c src/grid.c src/app_stat.c src/widgets.c src/app_dist.c src/app_table.c src/app_eq.c src/app_sheet.c src/app_mat.c src/app_misc.c src/xapp.c src/app_graph.c src/app_lin.c src/scenes.c src/app_patterns.c src/browse.c src/app_astro.c src/astro_art.c src/ephem.c src/app_theories.c src/th_text.c src/th_string.c src/th_time.c src/th_travel.c src/th_einstein.c src/th_euclid.c src/th_dims.c src/th_quantum.c src/th_cosmo.c src/th_physics.c src/th_life.c src/th_chaos.c src/app_sys.c src/app_prog.c src/app_logic.c src/app_mol.c src/app_prot.c src/face.c src/avatar.c src/mscenes.c
ifeq ($(OS),Windows_NT)
all: jelly-emu.exe
else
all: jelly-shot jelly-emu
endif
libjelly.a: $(CORE:.c=.o)
	$(AR) rcs $@ $^
%.o: %.c src/core.h include/jelly.h
	$(CC) $(CFLAGS) -c $< -o $@
jelly-shot: libjelly.a emu/emu_headless.c emu/emu_ui.c emu/emu_png.c
	$(CC) $(CFLAGS) -o $@ emu/emu_headless.c emu/emu_ui.c emu/emu_png.c libjelly.a -lz -lm
jelly-emu: libjelly.a emu/emu_x11.c emu/emu_ui.c emu/emu_png.c
	$(CC) $(CFLAGS) -o $@ emu/emu_x11.c emu/emu_ui.c emu/emu_png.c libjelly.a -lX11 -lz -lm
emu/emu_win32.res: emu/emu_win32.rc emu/emu_win32.manifest
	windres emu/emu_win32.rc -O coff -o $@
jelly-emu.exe: libjelly.a emu/emu_win32.c emu/emu_ui.c emu/emu_win32.res
	$(CC) $(CFLAGS) -mwindows -o $@ emu/emu_win32.c emu/emu_ui.c emu/emu_win32.res libjelly.a -lgdi32 -luser32 -lcomctl32 -lm
test: tests/test_core.c $(CORE)
	$(CC) -O1 -g $(CFLAGS) -o test_core tests/test_core.c src/num.c src/expr.c src/tables.c src/mathx.c src/mem.c -lm && ./test_core
	$(CC) -O1 -g $(CFLAGS) -o test_browse tests/test_browse.c $(CORE) -lm && ./test_browse
	$(CC) -O1 -g $(CFLAGS) -o test_astro tests/test_astro.c $(CORE) -lm && ./test_astro
	$(CC) -O1 -g $(CFLAGS) -o test_theories tests/test_theories.c $(CORE) -lm && ./test_theories
	$(CC) -O1 -g $(CFLAGS) -o test_logic tests/test_logic.c $(filter-out src/app_logic.c,$(CORE)) -lm && ./test_logic
	$(CC) -O1 -g $(CFLAGS) -o test_mol tests/test_mol.c $(filter-out src/app_mol.c,$(CORE)) -lm && ./test_mol
clean:
	rm -f bench fuzz
	rm -f src/*.o emu/*.res libjelly.a jelly-shot jelly-emu jelly-emu.exe test_core test_browse test_astro test_theories test_logic test_mol bench fuzz

# ---- extra targets ----
gallery: jelly-shot
	mkdir -p gallery
	rm -f gallery/*.png && ./jelly-shot tests/scripts/gallery.txt
bench: tests/bench.c $(CORE)
	$(CC) -O2 -std=gnu11 -o bench tests/bench.c src/num.c src/expr.c src/tables.c src/mathx.c src/mem.c -lm && ./bench
fuzz: tests/fuzz.c $(CORE)
	$(CC) -g -O1 -fsanitize=address,undefined -std=gnu11 -o fuzz tests/fuzz.c $(CORE) -lm && ./fuzz 200000 1
golden: gallery
	cd gallery && sha256sum *.png > ../tests/golden.sha256
# build.bat (Windows, no make) must list the same source files as CORE above
bat-check:
	@a=$$(echo "$(CORE)" | tr ' ' '\n' | sort | tr '\n' ' '); b=$$(grep '^set CORE=' build.bat | sed 's/^set CORE=//; s/\\/\//g' | tr -d '\r' | tr ' ' '\n' | sort | tr '\n' ' '); \
	if [ "$$a" = "$$b" ]; then echo "build.bat source list matches the Makefile"; else echo "build.bat CORE differs from the Makefile CORE"; exit 1; fi

check: test gallery bat-check
	cd gallery && sha256sum -c ../tests/golden.sha256 --quiet && echo "gallery matches golden hashes"

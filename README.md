# JellyOS 1.0

A small, open-source (MIT) **calculator operating system in C11** for scientific calculators, featuring a
HOME app grid (23 apps in 4 labelled groups), natural textbook display, menus (SETTINGS / CATALOG / TOOLS / FORMAT), exact arithmetic. Includes an **emulator** (X11 + Win32 + headless).

* Core: plain C11, **no heap, no libc I/O**, libm only. A host needs 3 calls: `jy_key()`, `jy_tick()`, `jy_framebuffer()`.
* LCD model: 192x64, 3 pixel levels (off / dim / on). 4 text lines at 14 px, 5 px "S" font status bar.
* Not affiliated with any calculator manufacturer. Fonts are generated at build time by `tools/genfont.py`: the large font from Liberation Mono 12 px, the two small fonts from the hand-drawn 5x7 set in `tools/font5x7.txt`. HOME icons and status indicators are original artwork drawn in `src/ui.c`.

## Build / run
    make                 # jelly-shot (headless) + jelly-emu (X11; needs libx11-dev, zlib)
    ./jelly-emu          # interactive window; mouse on the keys, or keyboard (see below)
    ./jelly-shot tests/scripts/gallery.txt     # regenerate gallery/*.png from a key script
    make test | make fuzz | make bench | make check

Keyboard: digits `+ - * / ( ) .` as is; Enter=EXE, Space=OK, Backspace=DEL, Esc=AC, arrows, F1=SHIFT, F2/Tab=ALPHA, F3/h=HOME,
F4=CATALOG, F5=TOOLS, F6=SETTINGS, b=BACK, s/c/t=sin/cos/tan, r=sqrt, f=fraction, q=x^2, p=power, l=log, n=ln, i=x^-1,
e=x10^x, a=Ans, v=STO(variables), m=FORMAT, x=x, `~`=(-), d=deg-min-sec. `jelly-emu --keys "ok sqrt 8 right exe"` injects named keys.
`=` (key FORMAT) types "=" in Spreadsheet / Solver input.

## Apps and features (what is implemented)
| App | Implemented |
|---|---|
| Calculate | Math/Line I/O (4 modes), natural display: fractions, mixed fractions, sqrt, nth root, powers, abs, log_a b, d/dx, integral (adaptive Gauss-Kronrod), summation; **multiline/Line-mode functions `∫(f,a,b,tol)`, `d/dx(f,a,tol)`, `Σ(f,a,b)`, `x√(n,y)` entered as comma-separated arguments**; exact results (fractions, surds, pi multiples); exact special-angle trig and inverse trig; all 4 operator-priority levels incl. implicit multiplication; Ans, variables A-F x y z, STO/RCL/Edit variable list, f(x)/g(x) definitions, Undo, history (up/down), replay editing, insert/overwrite, auto-closed parentheses, nPr/nCr/!/%, deg-min-sec, Pol/Rec, Ran#/RanInt#, Rnd, hyperbolics, engineering symbols (m u n p f k M G T P E), 47 scientific constants, 40 unit conversions (9 categories), error screen with Goto/Cancel |
| Display Mode | SETTINGS > Calc Settings > Display Mode. **Full** (default, MathI): textbook layout with full-size fractions and stretchy integral, sigma, brackets and roots; shrinks only when needed to fit the 64 px screen. **Compact**: the previous smaller layout |
| FORMAT menu | Standard, Decimal, Prime factor (with the 1,018,081 rule), Improper/Mixed fraction, ENG notation (with ◀▶ shifting), Sexagesimal, Rect/Polar for complex |
| SETTINGS | Input/Output, Angle unit, Number format (Fix 0-9, Sci 1-10, Norm 1/2), Engineer symbol, Fraction result, Complex result, Decimal mark, Digit separator, Contrast, Auto power off, MultiLine font, QR version, Reset (settings / variables / all), Get Started (real QR code) |
| Statistics | 1-var and 2-var editor (+Freq, sort x asc/desc), all sums/means/SD/quartiles, 7 regressions (linear, quad, log, e^, ab^, power, inverse), estimates x^ y^ x^1 x^2, P(/Q(/R(/->t, stat calc screen |
| Distribution | Normal PD/CD, Inverse normal, Binomial PD/CD, Poisson PD/CD (variable and list input) |
| Spreadsheet | 5x45 cells, formulas, relative/absolute refs ($), Sum/Min/Max/Mean(range), copy/cut & paste with reference shifting, fill formula / fill value, auto-calc on/off, circular-reference detection, **Grab** (pick a cell to insert its reference) |
| Table | f(x), g(x), f(x)&g(x), start/end/step, range checks |
| Equation | simultaneous (2-4 unknowns), polynomial deg 2-4 (exact surd roots for quadratics, complex roots), Solver (numeric, any variable) |
| Inequality | degree 2-4, four relations, interval output |
| Complex | a+bi arithmetic, polar form, Arg/Conjg/ReP/ImP, complex sqrt/power/exp/ln |
| Base-N | Dec/Hex/Bin/Oct, 32-bit two's complement, and/or/xor/xnor/Not/Neg |
| Matrix / Vector | MatA-D (up to 4x4), VctA-D (2-3 dims), +,-,x, scalar ops, Det, Trn, Ident, inverse, powers, Dot/Angle/UnitV/Abs, cross product, Ans memories |
| Ratio | a:b=X:d and a:b=c:X |
| Math Box | Dice Roll / Coin Toss (1-3 dice or coins), Attempts 1-250, Same Result Off/#1-#3 (repeatable), result as List or Relative Freq (Sum/Difference for 2 dice) |

## HOME layout
The status bar on HOME names the group of the selected app.

| Group | Apps |
|---|---|
| Core maths | Calculate, Statistics, Distribution, Spreadsheet, Table, Equation, Inequality, Complex, Base-N, Matrix, Vector, Ratio, Math Box |
| Advanced maths | Graph, Graph 3D, Calculus, Number, Hyp. Test, Logic |
| Science & art | Molecules, Astronomy, Patterns, Theories |
| Tools | Program, System |

One tool, one place: Linear Algebra (RREF, eigen, LU, QR, tensor) opens from Matrix > TOOLS and works on the same MatA-D; FFT and Spline are in Calculus; Cosmos, Astro and Sky Map are all inside Astronomy; Fractals and Wonders are both in Patterns; string theory, time, Einstein, Euclid and dimensions are all in Theories.

## Extra apps (from the ideas archive)
Games and biology ideas were left out on purpose. Everything below is a working feature, not a picture. Exam mode locks every app from Graph onward (System stays open).

| App | What it does |
|---|---|
| Graph | four functions Y1-Y4 (each can be hidden), function, parametric x(t),y(t) and polar r(θ) modes; trace across curves, pan, zoom in/out, standard / trig / square / fit-height views, window editor, go-to x; analysis: root, y-intercept, min, max, intersect, dy/dx, d²y/dx², integral (shaded), tangent line with equation, table of values; f' curve overlay, grid, axis labels |
| Graph 3D | z=f(x,y) with hidden lines, trace and go-to (x,y), tangent plane, contour, slice (y or x const), max, min, critical point (min / max / saddle), partials, gradient, volume; parametric curve and surface with editable parameter ranges, spherical r(u,v), vector field, implicit surface; axis labels, view presets, mesh quality, auto-spin (EXE) |
| Calculus | limit, derivative, integral, Taylor series, ODE y'=f(x,y) (RK4), gradient, div/curl, polynomial multiply and factor, 8-sample FFT, cubic spline; uses f(x)/g(x) |
| Number | GCD/LCM, primality + factorisation + next/previous prime, power mod, modular inverse, Euler phi, divisor count/sum |
| Hyp. Test | t-test (1 and 2 sample), chi-square fit, confidence interval, t and chi-square distributions, inverse t |
| Logic | Boolean expression in A-D (! ' & * | + ^ and brackets) entered from a symbol strip: truth table, minimal SOP and POS, K-map with the groups outlined, minterms / maxterms, all seven gates with live inputs, 4-bit adder with carry chain, D / T / JK / SR flip-flop timing with editable inputs, equivalence check of two expressions, presets |
| Molecules | 47 molecules (water to caffeine, aspirin, glucose, ibuprofen) plus SMILES entry and 6 saved slots: rotating 3D ball-and-stick model (depth-shaded, auto-spin, zoom), textbook skeletal structure with optional hydrogens, info page (formula, molar mass, atoms, bonds, rings, unsaturation, mass % per element) |
| Astronomy | 8 categories, pictures and tools (below). New: the Sky Map now draws the Sun, Moon and Mercury to Saturn (about half a degree, checked against JPL-based positions) and UP/DOWN steps the time by hours; Planets Tonight lists altitude, azimuth and rise / set times for the Sun, Moon (with % lit) and planets for any place and date; 9 new calculators: Sunrise & Sunset, Magnitude & Distance, Parallax, Angular Size, Telescope (magnification, exit pupil, limiting magnitude, resolution), Redshift, Star Power (luminosity, Wien peak, class), Black Hole (radius, Hawking temperature, lifetime), Julian Date |
| Patterns | 31 full-screen pictures: 14 fractals (Life, Mandelbrot, Lorenz ...) and 17 maths wonders (Pascal, golden spiral, tesseract, 3D tree ...) |
| Theories | 11 sets, 150 pictures with three fact lines each: string theory, time, time travel, Einstein, Euclid, dimensions, plus new Quantum (double slit, uncertainty, tunnelling, Bohr, spin, Pauli, blackbody, qubit, orbitals), Cosmology (Big Bang, inflation, CMB, Hubble, dark matter and energy, fate), Physics Laws (Newton, gravitation, Kepler, thermodynamics, Maxwell, induction, refraction), Life & Earth (selection, DNA, cell and germ theory, plate tectonics, Mendel) and Chaos & Chance (Lorenz, logistic map, game theory, Bayes, central limit, Monty Hall) |
| Program | 6 programs of up to 60 statements, saved with the memory image. A=expr, A=Int(expr), INPUT, PRINT, TEXT, CLS, PAUSE, PLOT x,y, ClrG, FOR/NEXT with STEP, WHILE/WEND, IF/ELSE/END IF (conditions use = ≠ < > ≤ ≥), Lbl/Goto/Gosub/Return, END. Expressions are drawn in natural maths form; blocks are indented. Run, step through, check syntax (reports the line), variable watch, edit any line, copy / paste / move / delete, rename, 7 example programs |
| System | stopwatch with laps, battery, power, save, USB, exam mode (code 1234 unlocks), memory info, credits |

### Astronomy
Controls are the same everywhere: UP/DOWN move or browse, number keys 1-9 jump, OK opens (on a picture: facts), LEFT/RIGHT turn a spacecraft, step the Moon one day or change the mass, BACK goes up one level, TOOLS jumps to a category.

| Category | Contents |
|---|---|
| Sky & Moon | Sky Map (bright stars and 12 constellations above the horizon for a place, date and UT hour), Moon Phase for any date (picture, name, lit %, age), Find Polaris, Find Andromeda, Solar Eclipse |
| Solar System | Overview Map, Planet Sizes, Sun, the 8 planets, Pluto, Earth & Moon, Asteroid Belt, Io, Europa, Ganymede, Titan, Comet (picture + facts) |
| Constellations | Orion, Ursa Major, Ursa Minor, Cassiopeia, Cygnus, Lyra, Leo, Gemini, Taurus, Canis Major, Scorpius, Southern Cross, drawn from catalogue positions |
| Stars & Nebulae | Star Diagram, Pleiades, Globular Cluster, Orion Nebula, Horsehead, Pillars, Ring, Crab, Supernova, Pulsar, Black Hole |
| Galaxies | Milky Way, Milky Way Side, Andromeda, Future Collision, Whirlpool, Sombrero, Quasar |
| Spaceflight | Rocket, Moon Lander, Space Station, Hubble, James Webb, Voyager 1 as rotating shaded 3D models |
| Calculators | Your Weight (weight in newtons on 8 worlds), Light Travel (km), Light Years, Kepler Orbit, Escape Speed |

Pictures are drawn when opened (no cache). Star positions and facts are from general knowledge; the Moon phase uses the mean cycle and can be about a day off.

The scenes in `src/scenes.c` come from the ideas archive via `tools/genscenes.py` (space scenes are not generated any more; Astronomy draws them). Calculator-style apps share one form+results engine in `src/xapp.c`.
Easter eggs: 0.7734, 6x7 and ten Math ERRORs in a row each show a small message under the result.

## Known gaps / honest caveats
* Not implemented: low-battery screen and solar indicator (no hardware to read), QR codes split over several symbols (n/m), the manual's 23-digit internal
  precision (values are doubles, about 15-16 digits), Distribution "Time Out" (its loops always terminate here). "Time Out" is raised by
  integration that fails to converge; "Not Defined" by undefined f(x)/g(x) and undimensioned matrices/vectors.
* From the ideas archive, not done: symbolic derivative (only the numeric one), "lower memory use", the "unlock" egg (it belongs to the skipped games).
* Programs and the saved molecules are part of the persistent memory image; exam mode, Graph Y3/Y4 and the other extra apps (except MatA-D) keep their data in RAM only.
* Avatar: off by default; turn it on in SETTINGS > System Settings > Avatar. The Science app was removed.
* Graph and Graph 3D evaluate in radians; Calculus follows the calculator's angle unit.
* Hardware hooks (`jy_host_battery`, `jy_host_flush`, `jy_host_usb`, `jy_host_backlight` in `include/jelly.h`) may be left NULL; the System app then reports "unknown" / "not connected".
* Equation: Complex Roots On/Off (TOOLS), quadratic Min/Max coordinates and cubic local extrema are implemented from the manual text.
* Spreadsheet follows the manual's 1,700-byte memory model (constants 14 bytes, formulas length+15) and has Available Memory.
* I implemented from my reading of the manual, not from a physical device or the official firmware; I skimmed some chapters
  (Spreadsheet, Distribution, Equation details), so edge-case behaviour (menu wording, exact key sequences, limits) will differ in places.
* Complex, matrix and vector results are doubles (fractions are recognised only for display). The Solver returns the root nearest the
  initial value. In Line mode the d/dx tolerance argument is accepted but ignored (a fixed 5-point stencil is used).
* QR payload is plain text (`JellyOS <ver>|<result>`), not the manufacturer's web-service format. QR encoder verified with OpenCV for v1/3/7/11.
* Footprint (x86-64 `-Os`, core only): ~137 KB code+rodata, ~12 KB data, ~240 KB bss. RAM is dominated by ~12 `calcscr` instances and
  per-app static buffers; sharing one instance and trimming history would cut it substantially (not done yet).
* Speed (this sandbox, -O2): 0.3-1 us per typical expression, 2.3 us for an adaptive integral, `make bench` to reproduce.

## Layout
    include/jelly.h   host API            src/expr.c     compiler+evaluator   src/num.c      exact math + formatting
    src/layout.c      natural display     src/editor.c   token editor         src/ui.c       shell, menus, settings
    src/app_*.c       the apps          src/astro_art.c Astronomy pictures   src/th_*.c Theories pictures         src/qr.c       QR encoder           emu/           X11 + headless emulator
    tests/            unit tests, fuzzer, bench, key-script gallery (golden hashes)

## Theories
Sets -> theories -> picture, drawn the same way as Astronomy and Patterns. UP/DOWN move, a number key jumps (OK opens), BACK goes up one level.
On a picture: UP/LEFT and DOWN/RIGHT step through the set, OK shows the three fact lines (OK again returns), BACK goes to the list.

| Set | Pictures |
|---|---|
| String Theory (18) | point vs string, zoom in, open and closed string modes, worldsheet, splitting, hidden dimensions, Calabi-Yau, T-duality, M-theory, D-branes, brane world, scale ladder, black hole entropy, holography, dimensions, Planck units, energy gap |
| Time (18) | time dilation, light clock, light cone, twin paradox, GPS clocks, gravity clock, time loop, wormhole clocks, block universe, arrow of time, time crystal, delayed choice, universe timeline, expansion, gamma curve, looking back, branching, simultaneity |
| Time Travel (16) | two directions, fast ship, Krikalev, Godel, Tipler cylinder, cosmic strings, wormhole loop, warp bubble, Kerr, negative energy, chronology, grandfather, self-consistency, bootstrap loop, parallel timelines, verdict |
| Einstein (17) | E = mc2, postulates, length contraction, speed limit, equivalence principle, curved spacetime, light bending, Mercury orbit, gravitational waves, Schwarzschild radius, field equation, photoelectric effect, Brownian motion, Bose-Einstein, entanglement, 1905 papers, timeline |
| Euclid (16) | about Euclid, the Elements, postulates, equilateral triangle, bisector, Pythagoras, angle sum, inscribed angle, Euclid's algorithm, infinite primes, perfect numbers, root 2, pentagon and phi, circles and spheres, five solids, other geometries |
| Dimensions (11) | building dimensions, Flatland, tesseract, spacetime, hypercube counts, fractal dimension, Kaluza-Klein, why 3 dimensions, shadows, unfolded 4-cube, dimension list |

The pictures are mockups drawn from code and the physics is summarised from general knowledge, so verify details before relying on them.
Code: `src/app_theories.c` holds the sets, names and fact lines and the browsing screens; each set's pictures are in `src/th_<set>.c` (one `pNN()` function per picture, in list order);
`src/th_lib.h` has the shared drawing helpers and `src/th_text.c` draws fact lines (Greek letters and arrows the font lacks are drawn from small bitmaps).
Pictures are drawn on demand and only the one on screen is kept in memory. `make test` runs `tests/test_theories.c`: every picture draws, none is blank, no text runs off the screen, every fact line fits.
To add a theory: append its name and three lines to the set in `app_theories.c` and a `pNN()` picture at the matching place in that set's `th_*.c` file (and in its `PIC[]` list).

## Calculator face

Calculate and Complex show a live anime face: large on an empty screen, small beside your work, moved or hidden if text needs the space.
Exam mode turns it off.

- 48 moods. The reaction depends on what you calculated (integral, derivative, sum, trig, log, root, factorial, nPr/nCr, fraction, power, complex)
  and on the result (zero, negative, huge, tiny, famous numbers, errors). The original 24 moods are the everyday ones; the newer 24 are rare
  (about 1 in 10, `NEW_ONE_IN` in `src/avatar.c`).
- 25 math animations (`src/mscenes.c`), including 5 for pi, 3 for e, 3 for the golden ratio, 3 for surds and one for Euler's identity.
  Repeating a result steps to the next variant; an unchanged screen also advances every 7 s.
- Sleeps after 20 s. Off by default; SETTINGS > System Settings > Avatar turns it on or off (saved with the settings).
- While visible it redraws about 20 times a second (about 6 asleep), which costs battery on real hardware.
- `src/face.c` is standalone (needs only `gfx_px` and libm): `face_init`, `face_set`, `face_tick`, `face_draw`.

## What is in Astronomy

- **Constellations (20):** the 12 originals plus Bootes, Virgo, Sagittarius, Aquila, Pegasus, Auriga, Canis Minor and Centaurus. Every notable star is named
  where it fits (Scorpius shows Antares, Shaula, Sargas, Lesath and Graffias), and the Sky Map draws and names more stars.
- **Solar System (24):** now with the Moon, Ceres, Callisto, Enceladus, Triton and Charon as turning 3D globes.
- **Stars and Nebulae (15):** Star Sizes, Binary Star, Exoplanet Transit and Helix Nebula added.
- **Shaula (6):** a dedicated segment for the Scorpion's stinger star (Lambda Scorpii): the star (it swells and shrinks, being a Beta Cephei variable), the Cat's Eyes pair with Lesath, and its triple-star system with the 5.95 day inner orbit. Three of them are **3D**: a turning, shaded Shaula star, a tilted-orbit view of the triple system (schematic) and a Shaula + Lesath depth view (turn it to see they only look close from Earth). Arrows turn, + and - zoom, DEL resets.
- **Galaxies (11):** the classic two-armed spirals (Milky Way, Andromeda, Whirlpool, the collision); Triangulum, the Large Magellanic Cloud,
  Centaurus A and M87 with its jet were added.
- **Spaceflight (10):** Sputnik 1, Apollo Module, Mars Rover and Parker Probe added.

`make test` includes 600+ checks on the constellation data (`tests/test_astro.c`).

## Astronomy controls

- **Lists:** UP/DOWN move, OK or EXE opens, a number jumps to that row (rows 1-9 with one digit; with more rows, two digits such as `1` then `3`;
  a lone `1` in a list of 10 or more opens row 1 after a short pause).
  Every row now shows its number. Example: Astronomy > Galaxies > Andromeda.
- **3D objects (planets, moons, the Sun, spacecraft):** arrow keys turn and tip them like a 3D graph (Saturn's rings follow), `+` / `-` zoom
  from 0.4x to 2.5x, and `DEL` returns to the starting view. Zoom redraws the object, so detail stays sharp, and zooming out shows a fuller
  sky of stars. The zoom level shows in the title bar.
- **Flat scenes (galaxies, nebulae, orbit maps, comet, diagrams, constellations, planet sizes):** these stay as drawn; arrows and zoom do nothing.
- **Everywhere:** EXE shows the details, `0` pauses the animation, and BACK steps details > picture > list > categories.
  The arrows never jump to another object: press BACK, pick another, and open it.
- Moon phase: LEFT/RIGHT change the day, UP/DOWN the week, EXE the date. Your weight: LEFT/RIGHT change the mass by 5 kg, UP/DOWN by 25 kg.

## Animated astronomy

Astronomy pictures now move. Press `0` to pause or play.

- **Planets and moons:** Sun, Mercury, Venus, Earth, Mars, Jupiter, Io, Europa, Ganymede, Saturn, Titan, Uranus, Neptune and Pluto are 3D globes that
  spin on a tilted axis, lit from one side, with procedural surfaces (continents and clouds, craters, bands, the Great Red Spot, Pluto's heart,
  boiling Sun granulation and sunspots). Saturn's rings open and close; Jupiter's four moons circle it; Pluto has Charon.
- **Motion:** the Moon orbits the Earth, the Overview Map and Asteroid Belt orbit at relative speeds, and the Comet follows a Kepler orbit
  (fast near the Sun, tail always pointing away). The eclipse slides the Moon across the Sun, and the sky turns about Polaris.
- **Deep sky:** galaxies and the Milky Way rotate, the Collision merges and separates, the pulsar's beams sweep, the black hole's disk spins,
  the supernova shell expands, the Ring and Crab Nebulae pulse, the quasar jets stream, and the star diagram follows the Sun's life.
- **Spacecraft:** all six models turn on their own and nod gently. LEFT/RIGHT still turns them by hand.
- Code: `art_time()` in `src/astro_art.c` sets the animation clock; `globe()` draws the spinning planets.

## Windows emulator

Build with `build.bat` (needs MinGW `gcc` and `windres` on the PATH) or `make` under MinGW. `build.bat` lists the same source files as the Makefile;
`make check` fails if the two ever differ (`make bat-check`).

- **Screen:** in calculator mode the LCD is drawn at its real size and enlarged with nearest-neighbour, so single-pixel detail (stars, dots) stays sharp.
- **View menu (or right-click):** Calculator (full), Screen only 2x, Screen only 3x, Cycle mode, Center window. The window resizes around its centre and stays on screen.
- **Shortcuts:** Ctrl+1 / Ctrl+2 / Ctrl+3 switch mode, F9 cycles, Ctrl+L centres, F12 or Ctrl+H shows the shortcut list (Help menu too).
- **Keyboard:** Home = HOME, `S` / `A` = SHIFT / ALPHA, and shifted functions have letters: `R` cbrt, `Q` x cubed, `!` factorial, `P` pi, `E` e,
  `,` comma, `|` abs, `y` / `z` ALPHA y and z. Button tooltips show them.

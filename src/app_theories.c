/* Theories: string theory, time, time travel, Einstein, Euclid, dimensions, quantum, cosmology, physics laws, life and earth, chaos and chance as pictures.
   Sets -> theories -> picture. In a list: UP/DOWN move, OK or a number opens, BACK goes up.
   In a picture: UP/LEFT and DOWN/RIGHT step through the set, OK shows the three fact lines, BACK steps back.
   Pictures are mockups drawn from code (th_*.c); the physics is summarised from general knowledge, so verify details. */
#include "theories.h"
#include "browse.h"
#include <stdio.h>
#include <string.h>

/* Theories data: sets and theories with their three fact lines. Pictures live in th_*.c, in the same order. */
static const theory STRING[] = {
 {"Point vs string","particles as tiny loops","about 1e-35 m across","not yet tested"},
 {"Zoom in","apple, atom, nucleus, quark","string: near the Planck size","if the theory is right"},
 {"Open string modes","fixed ends, standing waves","each mode: a different","particle"},
 {"Closed string modes","loops wiggle in n lobes","one mode looks like","a graviton"},
 {"Worldsheet","a point sweeps out a line","a string sweeps out a sheet","through spacetime"},
 {"String splitting","string pants: smooth join","no single sharp point","helps avoid infinities"},
 {"Hidden dimensions","superstrings need 10","6 would be curled up","too small to see"},
 {"Calabi-Yau","a shape for the 6 dimensions","its holes shape the particles","a 5-fold slice is drawn"},
 {"T-duality","radius R acts like 1/R","small circle = big circle","same physics"},
 {"M-theory","5 string theories","+ 11-D supergravity","are limits of M-theory"},
 {"D-branes","open strings end on","branes (Polchinski, 1995)","closed strings roam free"},
 {"Brane world","we may live on a brane","gravity could leak","into the bulk (hypothesis)"},
 {"Scale ladder","1 m down to 1e-35 m","the LHC probes ~1e-19 m","16 decades untested"},
 {"Black hole entropy","S = A / 4 (Planck units)","Strominger-Vafa, 1996","strings counted the states"},
 {"Holography","AdS/CFT (Maldacena, 1997)","edge theory = bulk gravity","in a toy universe"},
 {"Dimensions","bosonic string: 26","superstring: 10","M-theory: 11"},
 {"Planck units","built from G, c, hbar","where gravity is quantum","about 1e19 GeV"},
 {"Energy gap","LHC: 1.4e4 GeV","Planck: 1.2e19 GeV","about 1e15 times higher"},
};
static const theory TIME[] = {
 {"Time dilation","moving clocks tick slower","gamma = 1/sqrt(1-v²/c²)","seen with fast clocks"},
 {"Light clock","light bounces between mirrors","a moving clock: longer path","so it ticks slower"},
 {"Light cone","events inside can be linked","outside: faster than light","worldline stays inside"},
 {"Twin paradox","v = 0.8c: traveler ages 6 y","Earth twin ages 10 y","the traveler turns around"},
 {"GPS clocks","gravity: +45 us/day","speed: -7 us/day","net +38 us/day, corrected"},
 {"Clock rate","slower near a black hole","stops at the horizon","as seen from far away"},
 {"Time loop","Godel-type: cones tip over","a circle in space","becomes a loop in time"},
 {"Wormhole clocks","move one mouth fast","the clocks fall out of step","speculative, exotic matter"},
 {"Block universe","one view (eternalism)","past, now, future all exist","still debated"},
 {"Arrow of time","entropy rises","low early, high later","explains the one-way flow"},
 {"Time crystal","response period 2T","to a drive of period T","made in labs since 2017"},
 {"Delayed choice","Wheeler's thought experiment","done in the lab","no signal to the past"},
 {"Universe timeline","Planck time 5e-44 s","nuclei at about 3 minutes","now: 13.8 billion years"},
 {"Expansion","slowed, then sped up","dark energy takes over","flat model, Om 0.31"},
 {"Gamma curve","gamma = 2 at 0.87c","gamma = 7 at 0.99c","grows without limit at c"},
 {"Looking back","far light is old light","Sun 8 min, Sirius 8.6 y","Andromeda 2.5 million y"},
 {"Branching","the many-worlds idea","outcomes split histories","an interpretation"},
 {"Simultaneity","depends on motion","platform: flashes together","train: front flash first"},
};
static const theory TRAVEL[] = {
 {"Two directions","forward: allowed","backward: no evidence","paradoxes if possible"},
 {"Fast ship","0.99c: 1 y = 7.1 y outside","0.9999c: 1 y = 71 y","a one-way trip to the future"},
 {"Space record","Sergei Krikalev: 803 days","in orbit: about 0.02 s","into the future"},
 {"Godel universe","a rotating universe, 1949","closed timelike curves","not our universe"},
 {"Tipler cylinder","an infinite spinning cylinder","a 1974 solution","needs infinite length"},
 {"Cosmic strings","Gott 1991: two strings","passing at near light speed","a loop in time (hypothetical)"},
 {"Wormhole loop","Morris-Thorne-Yurtsever 1988","one mouth goes out and back","needs exotic matter"},
 {"Warp bubble","Alcubierre, 1994","space shrinks ahead,","grows behind: negative energy"},
 {"Spinning hole","Kerr: a ring singularity","loops inside inner horizon","probably unstable"},
 {"Negative energy","Casimir plates: tiny negative","energy, measured","far too small to help"},
 {"Chronology","Hawking 1992 conjecture","feedback may destroy loops","not proven"},
 {"Grandfather","go back, stop your birth","then you never go back","a contradiction"},
 {"Self-consistency","Novikov principle","only consistent histories","billiard ball loop"},
 {"Bootstrap loop","an object with no origin","passes round a time loop","who made it?"},
 {"Parallel timelines","Deutsch, 1991 model","a trip creates a new branch","your own past stays safe"},
 {"Verdict","forward: real, tiny","backward: never seen","needs exotic matter"},
};
static const theory EINSTEIN[] = {
 {"E = mc²","1 g of mass = 9e13 J","about 21 kt of TNT","mass is stored energy"},
 {"Two postulates","same laws in all inertial","frames; light speed c is","the same for everyone"},
 {"Length contraction","moving rods get shorter","v = 0.8c: 0.6 of the length","along the motion only"},
 {"Speed limit","KE = (γ-1)mc²","grows without limit at c","so mass stays below c"},
 {"Equivalence principle","gravity feels like acceleration","a closed box cannot tell","them apart (locally)"},
 {"Curved spacetime","mass bends spacetime","free fall follows the curves","Wheeler's summary"},
 {"Light bending","1919 eclipse: 1.75 arcsec","lenses make Einstein rings","used to weigh galaxies"},
 {"Mercury orbit","the orbit turns 43 arcsec","per century more than","Newton predicts; GR fits"},
 {"Gravitational waves","LIGO heard two black holes","merge: 14 Sept 2015","about 1.3 billion ly away"},
 {"Schwarzschild radius","rs = 2GM / c²","Sun: 2.95 km","Earth: 8.9 mm"},
 {"Field equation","matter tells space to curve","space tells matter to move","Einstein, 1915"},
 {"Photoelectric effect","light comes in quanta, E = hf","Nobel Prize 1921","helped start quantum theory"},
 {"Brownian motion","pollen jiggles: molecules","Einstein 1905, Perrin 1908","evidence atoms are real"},
 {"Bose-Einstein","predicted 1924-25","made in a lab in 1995","atoms act as one wave"},
 {"Entanglement","EPR paper, 1935","linked results at a distance","Bell tests favor quantum"},
 {"1905 papers","four papers in one year","quanta, atoms, SR, E = mc²","the miracle year"},
 {"Relativity timeline","1905 special, 1915 general","1919 light bending seen","2015 waves detected"},
};
static const theory EUCLID[] = {
 {"About Euclid","worked around 300 BC","in Alexandria","wrote the Elements"},
 {"The Elements","13 books","plane, numbers, solids","used for 2000+ years"},
 {"Five postulates","a line through two points","extend lines, draw circles","the 5th is about parallels"},
 {"Equilateral triangle","Book I, proposition 1","two circles of one radius","no ruler marks needed"},
 {"Perpendicular bisector","I.10: halve a segment","two arcs meet at 2 points","the line through them"},
 {"Pythagoras","I.47: a² + b² = c²","3² + 4² = 5²","squares on the sides"},
 {"Angle sum","I.32: angles total 180°","a parallel through the apex","uses the 5th postulate"},
 {"Inscribed angle","III.31: the angle in a","semicircle is a right angle","centre angle = twice"},
 {"Euclid's algorithm","VII.2: greatest common divisor","gcd(252,105) = 21","still used today"},
 {"Infinite primes","IX.20: no largest prime","multiply them, add 1","a new prime factor appears"},
 {"Perfect numbers","6 = 1+2+3, 28 = 1+2+4+7+14","2^(p-1)(2^p-1)","when 2^p-1 is prime"},
 {"Root 2","the diagonal of a unit square","is not a fraction a/b","it is irrational"},
 {"Pentagon and phi","diagonal / side = 1.618","the golden ratio","IV.11 builds the pentagon"},
 {"Circles and spheres","XII: circle area ~ d²","sphere volume ~ d³","double d: 4x area, 8x volume"},
 {"Five solids","XIII: only five regular solids","4, 6, 8, 12, 20 faces","tetra cube octa dodeca icosa"},
 {"Other geometries","drop the 5th postulate","sphere: angles sum > 180°","hyperbolic: sum < 180°"},
};
static const theory DIMS[] = {
 {"Building dimensions","point, line, square, cube","then the 4-cube (tesseract)","each step adds a direction"},
 {"Flatland","a lower world sees only slices","a circle grows, then shrinks","Abbott's Flatland, 1884"},
 {"Tesseract","a cube in 4 space dimensions","16 corners, 32 edges","drawn as a 3D shadow"},
 {"Spacetime","3 space + 1 time","an event has 4 numbers","Minkowski, 1908"},
 {"Hypercube counts","corners 8 to 16","edges 12 to 32","faces 6 to 24, cells 1 to 8"},
 {"Fractal dimension","Sierpinski triangle: 1.585","= log 3 / log 2","dimension need not be whole"},
 {"Kaluza-Klein","Kaluza 1921, Klein 1926","a curled 5th dimension","unites gravity and light"},
 {"Why 3 dimensions?","Ehrenfest 1917: orbits stable","in 3 space dimensions","in 4+ they spiral in or out"},
 {"Shadows","a cube casts a 2D shadow","a tesseract casts a 3D one","a hint of the higher shape"},
 {"Unfolded 4-cube","8 cubes form a cross","folding through 4D","closes it into a tesseract"},
 {"Dimension list","space 3, spacetime 4","Kaluza-Klein 5","strings 10, M-theory 11"},
};

static const theory QUANTUM[] = {
 {"Double slit","one particle at a time","still builds up fringes","it acts like a wave"},
 {"Uncertainty","can't know position and","momentum both exactly","Heisenberg, 1927"},
 {"Superposition","a system can be in several","states until measured","Schrodinger's cat, 1935"},
 {"Tunnelling","a particle can cross a","barrier it can't climb","powers the Sun, flash drives"},
 {"Bohr atom","electron levels: -13.6/n² eV","jumps emit one photon","Bohr, 1913"},
 {"Particle in a box","only whole waves fit","energy grows as n²","levels, not a smooth scale"},
 {"Spin","Stern-Gerlach, 1922","a beam splits in just two","spin up or spin down"},
 {"Pauli exclusion","no two electrons share","the same four numbers","shells fill; matter holds up"},
 {"Blackbody","hot things glow by colour","Planck: energy in quanta","fixed the classical failure"},
 {"Qubit","0, 1, or any mix of both","a point on the Bloch sphere","basis of quantum computing"},
 {"Orbitals","not orbits: probability","clouds of the electron","1s round, 2p lobes, 3d clover"},
};
static const theory COSMO[] = {
 {"Big Bang","hot, dense start","13.8 billion years ago","space itself expands"},
 {"Inflation","a burst of growth, 1e-32 s","size up by 1e26 or more","explains the smooth sky"},
 {"Microwave background","the afterglow, 2.725 K","found 1965 (Penzias, Wilson)","ripples seed the galaxies"},
 {"Hubble's law","farther galaxies recede","faster: v = H0 d","H0 about 70 km/s/Mpc"},
 {"Redshift","space stretches the light","longer waves look redder","measures how far, how old"},
 {"Dark matter","galaxies spin too fast","for the matter we see","extra unseen mass (Rubin)"},
 {"Dark energy","expansion speeds up","found in 1998, supernovae","about 68% of the total"},
 {"Cosmic recipe","5% atoms, 27% dark matter","68% dark energy","Planck satellite, 2018"},
 {"First elements","3 minutes after the bang","75% hydrogen, 25% helium","matches what we observe"},
 {"Fate","Big Freeze: expands forever","Big Crunch or Big Rip","data favour the freeze"},
};
static const theory PHYSICS[] = {
 {"Newton's 1st law","no net force: no change","in speed or direction","also called inertia"},
 {"Newton's 2nd law","F = m a","push twice as hard,","get twice the acceleration"},
 {"Newton's 3rd law","every force has a partner","equal and opposite","on the other body"},
 {"Gravitation","F = G m1 m2 / r²","inverse square law","Newton, 1687"},
 {"Kepler's laws","orbits are ellipses","equal areas in equal times","T² is proportional to a³"},
 {"Projectile","sideways speed constant","falls with g = 9.8 m/s²","path is a parabola"},
 {"Energy","never made or destroyed","pendulum: PE swaps with KE","total stays the same"},
 {"Thermodynamics","1 energy is conserved","2 entropy never falls","3 absolute zero unreachable"},
 {"Ideal gas","P V = n R T","push in: pressure goes up","Boyle, Charles, Avogadro"},
 {"Light as a wave","E and B waves at 90°","c = 1/sqrt(mu0 eps0)","Maxwell, 1865"},
 {"Induction","a changing field","drives a current","Faraday, 1831; EMF = -dΦ/dt"},
 {"Refraction","light bends at a boundary","n1 sin a = n2 sin b","slower medium: bends in"},
};
static const theory LIFE[] = {
 {"Natural selection","traits that help survival","get passed on more often","Darwin, 1859"},
 {"Common ancestry","all life shares one root","branching over time","the tree of life"},
 {"DNA","a double helix","A-T and G-C pairs","Watson and Crick, 1953"},
 {"Central dogma","DNA copies to RNA","RNA builds protein","Crick, 1958"},
 {"Cell theory","all life is made of cells","cells come from cells","Schleiden, Schwann, 1839"},
 {"Germ theory","germs cause many diseases","Pasteur and Koch","led to hygiene, vaccines"},
 {"Plate tectonics","crust in moving plates","quakes, volcanoes, mountains","accepted in the 1960s"},
 {"Continental drift","Wegener, 1912","continents once joined","Pangaea, 250 million y ago"},
 {"Atomic theory","Dalton 1803 to quantum","each model fixed a gap","atoms: nucleus + electrons"},
 {"Inheritance","Mendel, 1866 (peas)","Aa x Aa gives 3:1","traits come as units: genes"},
};
static const theory CHAOS[] = {
 {"Butterfly effect","tiny start gap grows fast","Lorenz, 1963","long forecasts fail"},
 {"Lorenz attractor","chaos with a shape","never repeats, never leaves","a butterfly outline"},
 {"Logistic map","x -> r x (1-x)","r grows: 1, 2, 4, chaos","period doubling"},
 {"Prisoner's dilemma","betraying is best alone","both staying silent is better","Nash equilibrium: both betray"},
 {"Bayes' theorem","update odds with evidence","rare disease, positive test:","often still unlikely"},
 {"Central limit","sums of many small parts","look like a bell curve","even from dice"},
 {"Large numbers","more flips: share of heads","settles near 1/2","the average stabilises"},
 {"Normal curve","68% within 1 sigma","95% within 2 sigma","99.7% within 3 sigma"},
 {"Information","Shannon, 1948","a fair coin: 1 bit","less surprise: fewer bits"},
 {"Birthday paradox","23 people: over 50%","60 people: 99%","a shared birthday"},
 {"Monty Hall","pick a door, one is opened","switching wins 2 in 3","staying wins 1 in 3"},
};

static const struct { const char *name; const theory *t; int n; } SET[TH_SETS] = {
  { "String Theory", STRING, (int)(sizeof STRING / sizeof *STRING) }, { "Time", TIME, (int)(sizeof TIME / sizeof *TIME) },
  { "Time Travel", TRAVEL, (int)(sizeof TRAVEL / sizeof *TRAVEL) }, { "Einstein", EINSTEIN, (int)(sizeof EINSTEIN / sizeof *EINSTEIN) },
  { "Euclid", EUCLID, (int)(sizeof EUCLID / sizeof *EUCLID) }, { "Dimensions", DIMS, (int)(sizeof DIMS / sizeof *DIMS) },
  { "Quantum", QUANTUM, (int)(sizeof QUANTUM / sizeof *QUANTUM) }, { "Cosmology", COSMO, (int)(sizeof COSMO / sizeof *COSMO) },
  { "Physics Laws", PHYSICS, (int)(sizeof PHYSICS / sizeof *PHYSICS) }, { "Life & Earth", LIFE, (int)(sizeof LIFE / sizeof *LIFE) },
  { "Chaos & Chance", CHAOS, (int)(sizeof CHAOS / sizeof *CHAOS) } };

int th_sets(void) { return TH_SETS; }
const char *th_set_name(int s) { return SET[s].name; }
int th_count(int s) { return SET[s].n; }
const theory *th_get(int s, int i) { return &SET[s].t[i]; }
void th_art(int s, int i) {
  switch (s) {
    case 0: th_art_string(i); break;   case 1: th_art_time(i); break;      case 2: th_art_travel(i); break;
    case 3: th_art_einstein(i); break; case 4: th_art_euclid(i); break;    case 5: th_art_dims(i); break;
    case 6: th_art_quantum(i); break;  case 7: th_art_cosmo(i); break;       case 8: th_art_physics(i); break;
    case 9: th_art_life(i); break;     default: th_art_chaos(i); break;
  }
}

/* ------------------------------------------------ the app */
enum { T_SETS, T_LIST, T_VIEW, T_INFO };
static int st, set, item[TH_SETS], stop, itop, label_ms, cached = -1;
static uint8_t SB[JY_LCD_W * JY_LCD_H];                 /* the picture on screen, so a redraw does not draw it again */

static const char *set_name(int i) { return SET[i].name; }
static const char *item_name(int i) { return SET[set].t[i].name; }
static void show(void) { st = T_VIEW; label_ms = 1500; cached = -1; }
static void step(int d) { int n = SET[set].n; item[set] = (item[set] + n + d) % n; if (st == T_VIEW) show(); }

static void tick(uint32_t ms) {
  if (label_ms > 0) label_ms -= (int)ms;
  if (br_tick(ms)) { if (st == T_SETS) { st = T_LIST; itop = 0; } else if (st == T_LIST) show(); }
}
static void enter(void) { g_xtick = tick; st = T_SETS; set = 0; }
static void key(int k) {
  int up = k == JK_BACK || k == JK_AC;
  if (st == T_SETS) { if (br_key(k, TH_SETS, &set)) { st = T_LIST; itop = 0; } }
  else if (st == T_LIST) { if (up) st = T_SETS; else if (br_key(k, SET[set].n, &item[set])) show(); }
  else if (up) st = st == T_INFO ? T_VIEW : T_LIST;
  else if (k == JK_UP || k == JK_LEFT) step(-1);
  else if (k == JK_DOWN || k == JK_RIGHT) step(1);
  else if (k == JK_OK || k == JK_EXE) { if (st == T_VIEW) st = T_INFO; else show(); }
}

static void bar(const char *l, const char *r) {         /* inverted title bar, rows 0..8 */
  gfx_text(&jy_fontS, 2, 1, l, 2); gfx_text(&jy_fontS, 190 - gfx_text_w(&jy_fontS, r), 1, r, 2); gfx_invert(0, 0, 192, 9);
}
static void draw(void) {
  if (st == T_SETS) { g_xtitle = "Theories"; br_draw(set_name, TH_SETS, set, &stop); return; }
  if (st == T_LIST) { g_xtitle = SET[set].name; br_draw(item_name, SET[set].n, item[set], &itop); return; }
  const theory *t = &SET[set].t[item[set]]; char r[16]; snprintf(r, sizeof r, "%d/%d", item[set] + 1, SET[set].n);
  g_fullscreen = 1;
  if (st == T_INFO) {
    gfx_clear(); gfx_noclip(); bar(t->name, r);
    th_text(4, 14, t->l1); th_text(4, 27, t->l2); th_text(4, 40, t->l3);
    gfx_text(&jy_fontS, 4, 55, SET[set].name, 2); return;
  }
  int id = set * 100 + item[set];
  if (cached != id) { th_art(set, item[set]); memcpy(SB, FB, sizeof SB); cached = id; }
  memcpy(FB, SB, sizeof SB);
  if (label_ms > 0) { char b[64]; snprintf(b, sizeof b, " %s %s ", r, t->name); int w = gfx_text_w(&jy_fontS, b); gfx_fill(0, 57, w + 1, 7, 2); gfx_text(&jy_fontS, 1, 56, b, 0); }
}
const appvt app_theo = { enter, key, draw, NULL, NULL, NULL };

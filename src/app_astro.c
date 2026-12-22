/* Astronomy: the one place for sky, space and astronomy tools.
   Categories -> objects -> picture. In a list: UP/DOWN move, OK or a number opens, BACK goes up.
   In a planet or spacecraft: arrows turn it, + - zoom, DEL resets the view. Flat scenes stay as drawn. EXE shows the details, 0 pauses, BACK steps back. */
#include "astro.h"
#include "browse.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { K_PIC, K_CRAFT, K_SIZES, K_MOON, K_SKY, K_WEIGHT, K_CALC, K_PLAN };
typedef void (*artfn)(int);
typedef struct { const char *name; uint8_t kind, arg; artfn art; const char *fact[5]; int calc; } obj;
typedef struct { const char *name; const obj *o; int n; } cat;

#define PL(n, a, ...) { n, K_PIC, a, art_planet, { __VA_ARGS__ }, 0 }
#define DP(n, a, ...) { n, K_PIC, a, art_deep, { __VA_ARGS__ }, 0 }
#define CN(n, a, ...) { n, K_PIC, a, art_constellation, { __VA_ARGS__ }, 0 }
#define SD(n, a, ...) { n, K_PIC, a, art_shaula3d, { __VA_ARGS__ }, 0 }
#define CR(n, a, ...) { n, K_CRAFT, a, NULL, { __VA_ARGS__ }, 0 }
#define TOOL(n, k, c) { n, k, 0, NULL, { NULL }, c }
enum { C_KEPLER, C_ESCAPE, C_LIGHT_KM, C_LIGHT_LY, C_SUN, C_MAG, C_PARX, C_ANG, C_SCOPE, C_Z, C_STAR, C_BH, C_JD };

/* facts are "label|value"; at most 30 characters together */
static const obj SKY[] = {
  TOOL("Sky Map", K_SKY, 0), TOOL("Planets Tonight", K_PLAN, 0), TOOL("Moon Phase", K_MOON, 0),
  PL("Find Polaris", AP_FIND_POLARIS, "Start|Big Dipper", "Use|two end stars", "Follow|5 times the gap", "Polaris|marks north"),
  PL("Find Andromeda", AP_FIND_M31, "Start|Cassiopeia", "Target|M31 galaxy", "Needs|a dark sky", "Looks like|a faint smudge"),
  PL("Solar Eclipse", AP_ECLIPSE, "What|Moon covers Sun", "When|at new moon", "Seen|corona", "Safety|use eclipse filter"),
};
static const obj SOL[] = {
  PL("Overview Map", AP_MAP, "Planets|8", "Rocky|Me, V, E, Mars", "Giants|J, S, U, N", "Map|not to scale"),
  TOOL("Planet Sizes", K_SIZES, 0),
  PL("Sun", AP_SUN, "Type|G2V star", "Radius|696,000 km", "Surface|about 5,800 K", "Core|15 million K", "Light to us|8 min 19 s"),
  PL("Mercury", AP_MERCURY, "Radius|2,440 km", "From Sun|57.9 M km", "Year|88 days", "Spin|59 days", "Gravity|3.7 m/s\xc2\xb2"),
  PL("Venus", AP_VENUS, "Radius|6,052 km", "From Sun|108 M km", "Year|225 days", "Spin|243 d backwards", "Surface|about 465 \xc2\xb0""C"),
  PL("Earth & Moon", AP_EARTH, "Radius|6,371 km", "From Sun|150 M km", "Year|365.25 days", "Moon radius|1,737 km", "Moon dist.|384,400 km"),
  PL("Moon", AP_MOON, "Radius|1,737 km", "From Earth|384,400 km", "Orbit|27.3 days", "Spin|locked to Earth", "Gravity|1.62 m/s\xc2\xb2"),
  PL("Mars", AP_MARS, "Radius|3,390 km", "From Sun|228 M km", "Year|687 days", "Spin|24 h 37 min", "Gravity|3.72 m/s\xc2\xb2"),
  PL("Asteroid Belt", AP_BELT, "Between|Mars, Jupiter", "Made of|rock and metal", "Largest|Ceres", "Ceres width|about 940 km"),
  PL("Ceres", AP_CERES, "Type|dwarf planet", "Radius|473 km", "From Sun|414 M km", "Year|4.6 years", "Spin|9 h 4 min"),
  PL("Jupiter", AP_JUPITER, "Radius|69,911 km", "From Sun|779 M km", "Year|11.9 years", "Spin|9 h 56 min", "Gravity|24.8 m/s\xc2\xb2"),
  PL("Io", AP_IO, "Moon of|Jupiter", "Radius|1,822 km", "Orbit|1.77 days", "Known for|volcanoes"),
  PL("Europa", AP_EUROPA, "Moon of|Jupiter", "Radius|1,561 km", "Orbit|3.55 days", "Known for|ocean under ice"),
  PL("Ganymede", AP_GANYMEDE, "Moon of|Jupiter", "Radius|2,634 km", "Orbit|7.15 days", "Known for|largest moon"),
  PL("Callisto", AP_CALLISTO, "Moon of|Jupiter", "Radius|2,410 km", "Orbit|16.7 days", "Known for|oldest surface"),
  PL("Saturn", AP_SATURN, "Radius|58,232 km", "From Sun|1,434 M km", "Year|29.5 years", "Spin|about 10.7 h", "Rings|ice and rock"),
  PL("Titan", AP_TITAN, "Moon of|Saturn", "Radius|2,575 km", "Orbit|15.9 days", "Known for|thick air"),
  PL("Enceladus", AP_ENCELADUS, "Moon of|Saturn", "Radius|252 km", "Orbit|1.37 days", "Known for|ice geysers"),
  PL("Uranus", AP_URANUS, "Radius|25,362 km", "From Sun|2,871 M km", "Year|84 years", "Spin|17 h 14 min", "Tilt|98\xc2\xb0"),
  PL("Neptune", AP_NEPTUNE, "Radius|24,622 km", "From Sun|4,495 M km", "Year|165 years", "Spin|16 h 6 min", "Known for|fast winds"),
  PL("Triton", AP_TRITON, "Moon of|Neptune", "Radius|1,353 km", "Orbit|5.9 d backwards", "Known for|nitrogen geysers"),
  PL("Pluto", AP_PLUTO, "Type|dwarf planet", "Radius|1,188 km", "From Sun|5,906 M km", "Year|248 years"),
  PL("Charon", AP_CHARON, "Moon of|Pluto", "Radius|606 km", "Orbit|6.39 days", "Locked|always faces Pluto"),
  PL("Comet", AP_COMET, "Made of|ice and dust", "Tails|gas and dust", "Point|away from Sun", "Halley|every 76 years"),
};
static const obj CONSTEL[NCON] = {
  CN("Orion", 0, "Means|the Hunter", "Bright star|Rigel", "Also|Betelgeuse", "Season|winter (north)"),
  CN("Ursa Major", 1, "Means|the Great Bear", "Part|Big Dipper", "Bright star|Alioth", "Use|points to Polaris"),
  CN("Ursa Minor", 2, "Means|the Little Bear", "Part|Little Dipper", "Bright star|Polaris", "Use|marks north"),
  CN("Cassiopeia", 3, "Means|a queen", "Shape|letter W", "Bright star|Schedar", "Sky|northern"),
  CN("Cygnus", 4, "Means|the Swan", "Shape|Northern Cross", "Bright star|Deneb", "Season|summer (north)"),
  CN("Lyra", 5, "Means|the Lyre", "Bright star|Vega", "Part of|Summer Triangle", "Season|summer (north)"),
  CN("Leo", 6, "Means|the Lion", "Bright star|Regulus", "Season|spring (north)"),
  CN("Gemini", 7, "Means|the Twins", "Bright star|Pollux", "Also|Castor", "Season|winter (north)"),
  CN("Taurus", 8, "Means|the Bull", "Bright star|Aldebaran", "Season|winter (north)"),
  CN("Canis Major", 9, "Means|the Great Dog", "Bright star|Sirius", "Sirius|brightest at night", "Season|winter (north)"),
  CN("Scorpius", 10, "Means|the Scorpion", "Bright star|Antares", "Antares|red supergiant", "Season|summer (north)"),
  CN("Southern Cross", 11, "Latin name|Crux", "Bright star|Acrux", "Sky|southern", "Use|points south"),
  CN("Bootes", 12, "Means|the Herdsman", "Bright star|Arcturus", "Shape|a kite", "Season|spring (north)"),
  CN("Virgo", 13, "Means|the Maiden", "Bright star|Spica", "Season|spring (north)"),
  CN("Sagittarius", 14, "Means|the Archer", "Shape|a teapot", "Points to|the galaxy centre", "Season|summer (north)"),
  CN("Aquila", 15, "Means|the Eagle", "Bright star|Altair", "Part of|Summer Triangle", "Season|summer (north)"),
  CN("Pegasus", 16, "Means|the winged horse", "Shape|Great Square", "Stars|Markab, Scheat", "Season|autumn (north)"),
  CN("Auriga", 17, "Means|the Charioteer", "Bright star|Capella", "Shape|a pentagon", "Season|winter (north)"),
  CN("Canis Minor", 18, "Means|the Little Dog", "Bright star|Procyon", "Season|winter (north)"),
  CN("Centaurus", 19, "Means|the Centaur", "Has|Alpha Centauri", "Nearest|star system to Sun", "Sky|southern"),
};
static const obj STARS[] = {
  DP("Star Diagram", AD_HR, "Name|H-R diagram", "Across|temperature", "Up|brightness", "Sun|main sequence"),
  DP("Star Sizes", AD_STARSIZES, "Compares|Sun to giants", "Largest here|Betelgeuse", "Width|about 760x the Sun", "Scale|logarithmic"),
  DP("Binary Star", AD_BINARY, "What|two stars, one orbit", "They circle|a shared centre", "Common|many stars pair up", "Nearest|Alpha Centauri"),
  DP("Exoplanet Transit", AD_TRANSIT, "Method|a dip in starlight", "Missions|Kepler, TESS", "Found|over 5,000 planets"),
  DP("Pleiades", AD_PLEIADES, "Catalogue|M45", "Type|open cluster", "Distance|about 440 ly"),
  DP("Globular Cluster", AD_GLOBULAR, "Catalogue|M13", "In|Hercules", "Stars|very old", "Distance|about 22,000 ly"),
  DP("Orion Nebula", AD_ORION_NEB, "Catalogue|M42", "Type|star nursery", "Distance|about 1,340 ly"),
  DP("Horsehead", AD_HORSEHEAD, "Type|dark nebula", "In|Orion", "Distance|about 1,300 ly"),
  DP("Pillars", AD_PILLARS, "In|Eagle Nebula", "Known for|star birth", "Distance|about 6,500 ly"),
  DP("Ring Nebula", AD_RING, "Catalogue|M57", "In|Lyra", "Type|dying star's gas", "Distance|about 2,300 ly"),
  DP("Helix Nebula", AD_HELIX, "Catalogue|NGC 7293", "In|Aquarius", "Type|dying star's gas", "Distance|about 650 ly"),
  DP("Crab Nebula", AD_CRAB, "Catalogue|M1", "Type|supernova remains", "Seen|in the year 1054", "Distance|about 6,500 ly"),
  DP("Supernova", AD_SUPERNOVA, "What|exploding star", "Brightness|like a galaxy", "Leaves|neutron star or", "|black hole"),
  DP("Pulsar", AD_PULSAR, "What|neutron star", "Width|about 20 km", "Spin|very fast", "Beams|sweep like a lamp"),
  DP("Black Hole", AD_BLACKHOLE, "Gravity|traps light", "Edge|event horizon", "Our galaxy's|Sagittarius A*", "Its mass|4 million Suns"),
};
static const obj SHAULA[] = {
  DP("Shaula", AD_SHAULA, "Also|Lambda Scorpii", "Name means|the raised tail", "Rank|2nd in Scorpius", "Distance|about 570 ly", "Type|blue subgiant star"),
  SD("Shaula 3D", AS_STAR, "Spin|about 3.4 days", "Speed|150+ km/s", "Radius|about 6 to 9 Suns", "Heat|about 25,000 K", "Pulses|a Beta Cephei star"),
  DP("Cat's Eyes", AD_CATSEYES, "Stars|Shaula and Lesath", "Seen as|a cat's eyes pair", "Apart|about half a degree", "Truth|only a line-of-sight pair"),
  SD("Cat's Eyes 3D", AS_EYES, "Shaula|about 570 ly", "Lesath|about 580 ly", "Gap|roughly 5 to 8 ly", "From Earth|they look close", "Turn it|to see the depth"),
  DP("Shaula Triple", AD_SHAULA3, "What|a triple star system", "Inner pair|orbits in 5.95 days", "Main star|10 to 15 Suns", "Age|10 to 13 million years", "Future|may go supernova"),
  SD("Shaula Orbits 3D", AS_ORBITS, "Inner pair|orbits in 5.95 days", "Orbit|slightly oval", "Companion|farther out", "Picture|schematic, tilts made up"),
};
static const obj GAL[] = {
  DP("Milky Way", AD_MILKYWAY, "What|our galaxy", "Type|barred spiral", "Stars|100-400 billion", "Width|about 100,000 ly"),
  DP("Milky Way Side", AD_MW_SIDE, "Shape|thin disc", "Middle|central bulge", "Sun from core|26,000 ly"),
  DP("Andromeda", AD_ANDROMEDA, "Catalogue|M31", "Type|spiral galaxy", "Distance|2.5 million ly"),
  DP("Triangulum", AD_TRIANGULUM, "Catalogue|M33", "Type|spiral galaxy", "Distance|2.7 million ly", "Group|Local Group"),
  DP("Large Magellanic Cloud", AD_LMC, "Type|satellite galaxy", "Distance|160,000 ly", "Sky|southern", "Holds|Tarantula Nebula"),
  DP("Future Collision", AD_COLLISION, "Who|Milky Way & M31", "When|billions of years", "Certain?|no"),
  DP("Whirlpool", AD_WHIRLPOOL, "Catalogue|M51", "Has|a companion", "Distance|about 30 M ly"),
  DP("Sombrero", AD_SOMBRERO, "Catalogue|M104", "Has|a dust lane", "Distance|about 30 M ly"),
  DP("Centaurus A", AD_CENA, "Catalogue|NGC 5128", "Type|radio galaxy", "Distance|about 12 M ly", "Has|a dust lane"),
  DP("M87 and Jet", AD_M87, "Catalogue|M87", "Type|giant elliptical", "Distance|about 53 M ly", "Black hole|imaged in 2019"),
  DP("Quasar", AD_QUASAR, "What|galaxy core", "Brightness|extreme", "Powered by|a black hole"),
};
static const obj CRAFT[] = {
  CR("Rocket", AC_ROCKET, "Pushes|gas downward", "Moves|upward", "Law|Newton's third"),
  CR("Moon Lander", AC_LANDER, "Mission|Apollo 11", "Landed|20 July 1969", "Was|first crewed landing"),
  CR("Space Station", AC_ISS, "Height|about 400 km", "One orbit|about 93 min", "Speed|7.7 km/s", "Crewed since|2000"),
  CR("Hubble", AC_HUBBLE, "Launched|1990", "Mirror|2.4 m", "Orbit|low Earth"),
  CR("James Webb", AC_JWST, "Launched|2021", "Mirror|6.5 m", "Sees|infrared", "Orbits near|Sun-Earth L2"),
  CR("Voyager 1", AC_VOYAGER, "Launched|1977", "Now in|interstellar space", "Since|2012"),
  CR("Sputnik 1", AC_SPUTNIK, "Launched|4 October 1957", "First|artificial satellite", "Mass|83.6 kg", "Signal|beeped for 3 weeks"),
  CR("Apollo Module", AC_APOLLO, "Mission|Apollo 11", "Parts|command + service", "Crew|3 astronauts", "Returned|24 July 1969"),
  CR("Mars Rover", AC_ROVER, "Name|Curiosity", "Landed|August 2012", "Place|Gale crater", "Wheels|6"),
  CR("Parker Probe", AC_PARKER, "Launched|2018", "Goal|fly through the corona", "Shield|carbon, about 2.3 m", "Speed|about 190 km/s"),
};
static const obj CALC[] = {
  TOOL("Your Weight", K_WEIGHT, 0), TOOL("Light Travel (km)", K_CALC, C_LIGHT_KM), TOOL("Light Years", K_CALC, C_LIGHT_LY),
  TOOL("Kepler Orbit", K_CALC, C_KEPLER), TOOL("Escape Speed", K_CALC, C_ESCAPE),
  TOOL("Sunrise & Sunset", K_CALC, C_SUN), TOOL("Magnitude & Distance", K_CALC, C_MAG), TOOL("Parallax", K_CALC, C_PARX), TOOL("Angular Size", K_CALC, C_ANG),
  TOOL("Telescope", K_CALC, C_SCOPE), TOOL("Redshift", K_CALC, C_Z), TOOL("Star Power", K_CALC, C_STAR), TOOL("Black Hole", K_CALC, C_BH), TOOL("Julian Date", K_CALC, C_JD),
};
#define LEN(a) (int)(sizeof a / sizeof *a)
#define CAT(n, a) { n, a, LEN(a) }
static const cat CATS[] = { CAT("Sky & Moon", SKY), CAT("Solar System", SOL), CAT("Constellations", CONSTEL), CAT("Stars & Nebulae", STARS), CAT("Shaula", SHAULA),
  CAT("Galaxies", GAL), CAT("Spaceflight", CRAFT), CAT("Calculators", CALC) };
#define NCAT LEN(CATS)

/* ---- state ---- */
enum { S_CATS, S_ITEMS, S_VIEW, S_FACTS, S_FORM, S_RESULT };
static int st, ci, oi, ctop, otop, mass = 60, facing = 180, hint_ms;
static double spin = .6, anim, moon_jd = 2461390.0, cyaw, cpitch, czoom = 1; static int paused;   /* camera: turn and zoom */   /* 2026-12-15 12:00 UT */
static form F; static resview RV;
static const obj *cur(void) { return &CATS[ci].o[oi]; }

/* ---- dates ---- */
static double julian(double y, double m, double d) {
  if (m <= 2) { y--; m += 12; }
  double A = floor(y / 100), B = 2 - A + floor(A / 4);
  return floor(365.25 * (y + 4716)) + floor(30.6001 * (m + 1)) + d + B - 1524.5;
}
static void jd_date(double jd, int *y, int *m, int *d) {
  double Z = floor(jd + .5), al = floor((Z - 1867216.25) / 36524.25), A = Z < 2299161 ? Z : Z + 1 + al - floor(al / 4);
  double B = A + 1524, C = floor((B - 122.1) / 365.25), D = floor(365.25 * C), E = floor((B - D) / 30.6001);
  *d = (int)(B - D - floor(30.6001 * E)); *m = (int)(E < 14 ? E - 1 : E - 13); *y = (int)(*m > 2 ? C - 4716 : C - 4715);
}

/* ---- inputs ---- */
static void set_form(int n, const char *const *lab, const double *def) {
  form_init(&F, n, lab);
  for (int i = 0; i < n; i++) { F.val[i] = def[i]; F.has[i] = 1; }
  st = S_FORM;
}
static void open_form(void) {
  static const char *const DATE[] = { "Year", "Month", "Day" }, *const PLACE[] = { "Lat", "Lon", "Year", "Month", "Day", "Hour UT" };
  static const char *const KEP[] = { "a (AU)", "e", "t (yr)" }, *const ESC[] = { "M (kg)", "R (m)" }, *const KM[] = { "km" }, *const LY[] = { "ly" };
  static double place[6] = { 40, -74, 2026, 12, 15, 3 };
  const obj *o = cur();
  if (o->kind == K_MOON) { int y, m, d; jd_date(moon_jd, &y, &m, &d); double v[3] = { y, m, d }; set_form(3, DATE, v); }
  else if (o->kind == K_SKY || o->kind == K_PLAN) set_form(6, PLACE, place);
  else if (o->calc == C_KEPLER) { static const double v[] = { 1, 0.0167, 0.25 }; set_form(3, KEP, v); }
  else if (o->calc == C_ESCAPE) { static const double v[] = { 5.972e24, 6.371e6 }; set_form(2, ESC, v); }
  else if (o->calc == C_LIGHT_KM) { static const double v[] = { 149597870.7 }; set_form(1, KM, v); }
  else if (o->calc == C_SUN) { static const char *const L[] = { "Lat", "Lon", "Year", "Month", "Day" }; static const double v[] = { 40, -74, 2026, 12, 22 }; set_form(5, L, v); }
  else if (o->calc == C_MAG) { static const char *const L[] = { "m apparent", "M absolute", "m other star" }; static const double v[] = { -1.46, 1.42, 0 }; set_form(3, L, v); }
  else if (o->calc == C_PARX) { static const char *const L[] = { "Parallax (mas)" }; static const double v[] = { 768.5 }; set_form(1, L, v); }
  else if (o->calc == C_ANG) { static const char *const L[] = { "Size (km)", "Distance (km)" }; static const double v[] = { 3474.8, 384400 }; set_form(2, L, v); }
  else if (o->calc == C_SCOPE) { static const char *const L[] = { "Aperture mm", "Focal len mm", "Eyepiece mm", "Eyepiece FOV deg" }; static const double v[] = { 200, 1200, 25, 52 }; set_form(4, L, v); }
  else if (o->calc == C_Z) { static const char *const L[] = { "z", "H0 km/s/Mpc" }; static const double v[] = { 0.1, 70 }; set_form(2, L, v); }
  else if (o->calc == C_STAR) { static const char *const L[] = { "R (Sun = 1)", "T (K)" }; static const double v[] = { 1, 5772 }; set_form(2, L, v); }
  else if (o->calc == C_BH) { static const char *const L[] = { "M (Sun = 1)" }; static const double v[] = { 10 }; set_form(1, L, v); }
  else if (o->calc == C_JD) { static const char *const L[] = { "Year", "Month", "Day", "Hour UT" }; static const double v[] = { 2026, 12, 22, 12 }; set_form(4, L, v); }
  else { static const double v[] = { 2500000 }; set_form(1, LY, v); }
}

/* ---- calculators ---- */
static void out(const char *label, double x) { jv v; memset(&v, 0, sizeof v); v.t = V_REAL; v.ex = EX_NONE; v.x = x; rv_add_value(&RV, label, &v); }
static int calculate(int which, const double *in) {
  rv_clear(&RV);
  if (which == C_LIGHT_KM) {
    if (in[0] < 0) return E_ARG;
    double s = in[0] / 299792.458; out("Seconds =", s);
    if (s >= 60 && s < 1e9) { char b[40]; snprintf(b, sizeof b, "%d min %.0f s", (int)(s / 60), fmod(s, 60)); rv_add_text(&RV, "Time =", b); }
    out("Light-years =", in[0] / 9.4607304725808e12);
  } else if (which == C_LIGHT_LY) {
    if (in[0] < 0) return E_ARG;
    out("Years =", in[0]); out("Distance (km) =", in[0] * 9.4607304725808e12); out("Distance (AU) =", in[0] * 63241.077);
  } else if (which == C_KEPLER) {
    double a = in[0], e = in[1], t = in[2]; if (a <= 0 || e < 0 || e >= 1) return E_ARG;
    double T = pow(a, 1.5), Mm = fmod(2 * M_PI * t / T, 2 * M_PI), E = Mm;
    for (int i = 0; i < 60; i++) E -= (E - e * sin(E) - Mm) / (1 - e * cos(E));
    double r = a * (1 - e * cos(E)), nu = 2 * atan2(sqrt(1 + e) * sin(E / 2), sqrt(1 - e) * cos(E / 2)); if (nu < 0) nu += 2 * M_PI;
    out("Period (yr) =", T); out("Perihelion (AU)=", a * (1 - e)); out("Aphelion (AU) =", a * (1 + e)); out("r now (AU) =", r);
    out("True anomaly =", nu * 180 / M_PI); out("Speed (km/s) =", 29.78 * sqrt(2 / r - 1 / a));
  } else if (which == C_SUN) {
    double lat = in[0] * M_PI / 180, y = floor(in[2]), mo = floor(in[3]), dd = floor(in[4]); if (fabs(in[0]) > 90 || mo < 1 || mo > 12 || dd < 1 || dd > 31) return E_RANGE;
    double n = julian(y, mo, dd) - julian(y, 1, 1) + 1, B = 2 * M_PI * (n - 81) / 364, eot = 9.87 * sin(2 * B) - 7.53 * cos(B) - 1.5 * sin(B);
    double dec = -asin(0.39779 * cos((0.98565 * (n + 10) + 1.914 * sin(0.98565 * (n - 2) * M_PI / 180)) * M_PI / 180));
    double ch = (sin(-0.833 * M_PI / 180) - sin(lat) * sin(dec)) / (cos(lat) * cos(dec)), noon = 12 - in[1] / 15 - eot / 60; char b[24];
    out("Sun decl (deg)=", dec * 180 / M_PI);
    if (ch > 1) rv_add_text(&RV, "Result =", "polar night"); else if (ch < -1) rv_add_text(&RV, "Result =", "midnight sun");
    else { double h = acos(ch) * 12 / M_PI; double r = fmod(noon - h + 48, 24), t = fmod(noon + h + 48, 24);
      snprintf(b, sizeof b, "%02d:%02d", (int)(r * 60 + .5) / 60 % 24, (int)(r * 60 + .5) % 60); rv_add_text(&RV, "Sunrise UT =", b);
      snprintf(b, sizeof b, "%02d:%02d", (int)(t * 60 + .5) / 60 % 24, (int)(t * 60 + .5) % 60); rv_add_text(&RV, "Sunset UT =", b);
      double nn = fmod(noon + 48, 24); snprintf(b, sizeof b, "%02d:%02d", (int)(nn * 60 + .5) / 60 % 24, (int)(nn * 60 + .5) % 60); rv_add_text(&RV, "Solar noon UT=", b);
      snprintf(b, sizeof b, "%d h %02d min", (int)(2 * h), (int)(2 * h * 60 + .5) % 60); rv_add_text(&RV, "Day length =", b); }
  } else if (which == C_MAG) {
    double pc = pow(10, (in[0] - in[1] + 5) / 5); out("Distance (pc)=", pc); out("Distance (ly)=", pc * 3.26156); out("Brighter x =", pow(10, 0.4 * (in[2] - in[0])));
    out("Luminosity xSun=", pow(10, 0.4 * (4.83 - in[1])));
  } else if (which == C_PARX) {
    if (in[0] <= 0) return E_ARG; double pc = 1000 / in[0]; out("Distance (pc)=", pc); out("Distance (ly)=", pc * 3.26156); out("Distance (AU)=", pc * 206264.806);
  } else if (which == C_ANG) {
    if (in[0] <= 0 || in[1] <= 0) return E_ARG; double a = 2 * atan(in[0] / (2 * in[1])) * 180 / M_PI; out("Degrees =", a); out("Arcminutes =", a * 60); out("Arcseconds =", a * 3600); out("Moon widths =", a * 60 / 31.08);
  } else if (which == C_SCOPE) {
    if (in[0] <= 0 || in[1] <= 0 || in[2] <= 0) return E_ARG; double mg = in[1] / in[2];
    out("Magnification=", mg); out("Focal ratio f/ =", in[1] / in[0]); out("Exit pupil mm =", in[0] / mg); out("Limit mag =", 7.7 + 5 * log10(in[0] / 10)); out("Resolution \" =", 116 / in[0]);
    out("Light vs eye x=", pow(in[0] / 7, 2)); out("True field deg=", in[3] / mg);
  } else if (which == C_Z) {
    if (in[0] <= -0.99 || in[1] <= 0) return E_ARG; double q = (1 + in[0]) * (1 + in[0]), b = (q - 1) / (q + 1), c = 299792.458;
    out("Speed / c =", b); out("Speed (km/s)=", b * c); out("Distance (Mpc)=", c * in[0] / in[1]); out("Distance (Gly)=", c * in[0] / in[1] * 3.26156e-3);
    rv_add_text(&RV, "Note =", "Hubble law, z<0.1");
  } else if (which == C_STAR) {
    if (in[0] <= 0 || in[1] <= 0) return E_ARG; double L = in[0] * in[0] * pow(in[1] / 5772, 4), T = in[1];
    out("Luminosity xSun=", L); out("Peak (nm) =", 2.8978e6 / T); out("Abs bol mag =", 4.74 - 2.5 * log10(L));
    rv_add_text(&RV, "Class =", T >= 30000 ? "O" : T >= 10000 ? "B" : T >= 7500 ? "A" : T >= 6000 ? "F" : T >= 5200 ? "G" : T >= 3700 ? "K" : "M");
  } else if (which == C_BH) {
    if (in[0] <= 0) return E_ARG; double Mk = in[0] * 1.98847e30, G = 6.6743e-11, c = 299792458, rs = 2 * G * Mk / c / c;
    out("Radius (km) =", rs / 1000); out("Hawking T (K) =", 6.17e-8 / in[0]); out("Lifetime (yr) =", 2.1e67 * pow(in[0], 3)); out("Density kg/m3 =", Mk / (4.0 / 3 * M_PI * rs * rs * rs));
  } else if (which == C_JD) {
    double y = floor(in[0]), m = floor(in[1]), d = floor(in[2]); if (m < 1 || m > 12 || d < 1 || d > 31 || in[3] < 0 || in[3] >= 24) return E_RANGE;
    double jd = julian(y, m, d + in[3] / 24); static const char *const W[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
    out("Julian date =", jd); out("MJD =", jd - 2400000.5); rv_add_text(&RV, "Weekday =", W[(int)fmod(floor(julian(y, m, d) + 1.5), 7)]); out("Day of year =", julian(y, m, d) - julian(y, 1, 1) + 1);
  } else {
    if (in[0] <= 0 || in[1] <= 0) return E_ARG;
    double G = 6.6743e-11; out("v escape (m/s) =", sqrt(2 * G * in[0] / in[1])); out("g (m/s2) =", G * in[0] / (in[1] * in[1])); out("v orbit (m/s) =", sqrt(G * in[0] / in[1]));
  }
  return 0;
}

/* ---- sky map: which bright stars are above the horizon (alt-az panorama) ---- */
static const struct { const char *n; double ra, dec; float mag; } BRIGHT[] = {     /* brightest first */
  {"Sirius",6.752,-16.72,-1.46},{"Canopus",6.399,-52.70,-0.74},{"Arcturus",14.261,19.18,-0.05},{"Rigil Kent.",14.660,-60.83,-0.01},{"Vega",18.616,38.78,0.03},
  {"Capella",5.278,46.00,0.08},{"Rigel",5.242,-8.20,0.13},{"Procyon",7.655,5.22,0.34},{"Betelgeuse",5.919,7.41,0.42},{"Achernar",1.628,-57.24,0.46},
  {"Hadar",14.064,-60.37,0.61},{"Altair",19.846,8.87,0.76},{"Acrux",12.443,-63.10,0.76},{"Aldebaran",4.599,16.51,0.85},{"Spica",13.420,-11.16,0.97},
  {"Antares",16.490,-26.43,1.09},{"Pollux",7.755,28.03,1.14},{"Fomalhaut",22.961,-29.62,1.16},{"Deneb",20.690,45.28,1.25},{"Mimosa",12.795,-59.69,1.25},
  {"Regulus",10.140,11.97,1.35},{"Adhara",6.977,-28.97,1.50},{"Castor",7.577,31.89,1.58},{"Shaula",17.560,-37.10,1.63},{"Gacrux",12.519,-57.11,1.64},
  {"Bellatrix",5.419,6.35,1.64},{"Elnath",5.438,28.61,1.65},{"Alnilam",5.604,-1.20,1.69},{"Alnair",22.137,-46.96,1.74},{"Alioth",12.900,55.96,1.76},
  {"Dubhe",11.062,61.75,1.79},{"Mirfak",3.405,49.86,1.79},{"Kaus Aust.",18.403,-34.38,1.85},{"Sargas",17.622,-43.00,1.86},{"Polaris",2.530,89.26,1.98} };
static double lst, latr, sky_jd; static int sky_dh;
static void altaz(double ra, double dec, double *alt, double *az) {
  double H = (lst - ra) * 15 * M_PI / 180, d = dec * M_PI / 180;
  *alt = asin(sin(latr) * sin(d) + cos(latr) * cos(d) * cos(H)) * 180 / M_PI;
  *az = fmod(atan2(-cos(d) * sin(H), sin(d) * cos(latr) - cos(d) * cos(H) * sin(latr)) * 180 / M_PI + 360, 360);
}
static void sky_setup(void) {
  latr = F.val[0] * M_PI / 180;
  double jd = julian(F.val[2], F.val[3], F.val[4] + (F.val[5] + sky_dh) / 24); sky_jd = jd;
  double g = fmod(18.697374558 + 24.06570982441908 * (jd - 2451545.0), 24);
  lst = fmod(g + F.val[1] / 15, 24); if (lst < 0) lst += 24;
}
static int sx(double az) { return 96 + (int)lround((fmod(az - facing + 540, 360) - 180) * 192.0 / 200.0); }
static int sy(double alt) { return 56 - (int)lround(alt * 0.52); }
static void sky_draw(void) {
  static const char *const C[8] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" };
  double ra, dec, mag, a, z, a2, z2;
  gfx_clip(0, 9, 192, 64); gfx_hline(0, 191, 56, 2);
  for (int d = 0; d < 360; d += 45) { int x = sx(d); if (x > 3 && x < 188) { gfx_vline(x, 54, 56, 2); gfx_text(&jy_fontS, x - (d % 90 ? 5 : 2), 57, C[d / 45], 2); } }
  for (int c = 0; c < NCON; c++) {
    for (const char *l = con_lines(c); l[0] && l[1]; l += 2) {
      con_star(c, l[0] - 'a', &ra, &dec, &mag); altaz(ra, dec, &a, &z);
      con_star(c, l[1] - 'a', &ra, &dec, &mag); altaz(ra, dec, &a2, &z2);
      if (a > 0 && a2 > 0 && abs(sx(z) - sx(z2)) <= 90) gfx_line(sx(z), sy(a), sx(z2), sy(a2), 1);
    }
    for (int i = 0; i < con_count(c); i++) { con_star(c, i, &ra, &dec, &mag); altaz(ra, dec, &a, &z); if (a > 0) gfx_px(sx(z), sy(a), 2); }
  }
  /* brightest first (table order); a name is drawn only where it fits without covering another */
  int lx[16], ly[16], lw[16], nl = 0;
  for (int i = 0; i < LEN(BRIGHT); i++) {
    altaz(BRIGHT[i].ra, BRIGHT[i].dec, &a, &z); if (a <= 0) continue;
    int x = sx(z), y = sy(a), r = BRIGHT[i].mag < 0.5 ? 2 : BRIGHT[i].mag < 1.8 ? 1 : 0;
    if (x < 0 || x > 191) continue;
    gfx_fill(x - r, y - r, 2 * r + 1, 2 * r + 1, 2);
    if (BRIGHT[i].mag >= 1.7 || nl >= 14) continue;
    int w = gfx_text_w(&jy_fontS, BRIGHT[i].n), tx = x + r + 2, ty = y - 8, clash = 0;
    if (tx + w > 191) tx = x - r - 2 - w;
    if (ty < 10) ty = y + 2;
    for (int k = 0; k < nl; k++) if (tx < lx[k] + lw[k] && lx[k] < tx + w && abs(ty - ly[k]) < 8) clash = 1;
    if (tx < 0 || clash) continue;
    gfx_text(&jy_fontS, tx, ty, BRIGHT[i].n, 2); lx[nl] = tx; ly[nl] = ty; lw[nl] = w; nl++;
  }
  { static const char *const AB[EB_COUNT] = { "Su", "Mo", "Me", "Ve", "Ma", "Ju", "Sa" };           /* Sun, Moon and planets */
    for (int b = 0; b < EB_COUNT; b++) {
      double rah, decd, dist, alt, az; ephem_body(b, sky_jd, &rah, &decd, &dist); altaz(rah, decd, &alt, &az);
      if (b == EB_MOON) alt -= asin(1 / dist) * 180 / M_PI * cos(alt * M_PI / 180);
      if (alt <= 0) continue; int x = sx(az), y = sy(alt), r = b <= EB_MOON ? 3 : 2; if (x < 3 || x > 188) continue;
      for (int a = -r; a <= r; a++) for (int c = -r; c <= r; c++) { int d2 = a * a + c * c; if (d2 <= r * r + 1) gfx_px(x + a, y + c, b == EB_MOON ? (d2 >= (r - 1) * (r - 1) ? 2 : 0) : 2); }
      if (b == EB_SUN) for (int k = 0; k < 8; k++) { double t = k * M_PI / 4; gfx_px(x + (int)lround(5 * cos(t)), y + (int)lround(5 * sin(t)), 2); }
      int w = gfx_text_w(&jy_fontS, AB[b]); gfx_fill(x + r + 1, y - 9, w + 1, 8, 0); gfx_text(&jy_fontS, x + r + 2, y - 9, AB[b], 2); } }
  { char t[24]; double h = fmod(F.val[5] + sky_dh + 240, 24); snprintf(t, sizeof t, "%02d:%02d UT", (int)h, (int)((h - (int)h) * 60 + .5) % 60);
    int w = gfx_text_w(&jy_fontS, t); gfx_fill(191 - w - 2, 9, w + 3, 9, 0); gfx_text(&jy_fontS, 191 - w, 10, t, 2); }
  gfx_noclip();
}

/* ---- planets tonight: where the Sun, Moon and planets are for the place and time in the form ---- */
static void hm(double h, char *b, size_t n) { h = fmod(h + 48, 24); int m = (int)(h * 60 + .5); snprintf(b, n, "%02d:%02d", m / 60 % 24, m % 60); }
static void planets_result(void) {
  sky_dh = 0; sky_setup(); rv_clear(&RV); double sra, sdec, sd; ephem_body(EB_SUN, sky_jd, &sra, &sdec, &sd);
  for (int b = 0; b < EB_COUNT; b++) {
    double ra, dec, dist, alt, az; ephem_body(b, sky_jd, &ra, &dec, &dist); altaz(ra, dec, &alt, &az);
    if (b == EB_MOON) alt -= asin(1 / dist) * 180 / M_PI * cos(alt * M_PI / 180);
    char v[48], r1[12] = "--", r2[12] = "--", nm[24]; double ch = (sin((b == EB_SUN ? -0.833 : b == EB_MOON ? 0.125 : -0.57) * M_PI / 180) - sin(latr) * sin(dec * M_PI / 180)) / (cos(latr) * cos(dec * M_PI / 180));
    if (ch <= 1 && ch >= -1) { double H = acos(ch) * 12 / M_PI, tr = F.val[5] + (ra - lst) / 1.0027379; hm(tr - H / 1.0027379, r1, sizeof r1); hm(tr + H / 1.0027379, r2, sizeof r2); }
    else if (ch < -1) { snprintf(r1, sizeof r1, "up"); snprintf(r2, sizeof r2, "always"); }
    if (b == EB_MOON) { double c = sin(dec * M_PI / 180) * sin(sdec * M_PI / 180) + cos(dec * M_PI / 180) * cos(sdec * M_PI / 180) * cos((ra - sra) * M_PI / 12); snprintf(nm, sizeof nm, "Moon %.0f%% lit", 50 * (1 - c)); }
    else snprintf(nm, sizeof nm, "%s", ephem_name(b));
    snprintf(v, sizeof v, "%+.0f az%.0f %s-%s", alt, az, r1, r2); rv_add_text(&RV, nm, v);
  }
}

/* ---- drawing ---- */
static void titlebar(const char *name) {
  char r[24]; if (fabs(czoom - 1) > .01) snprintf(r, sizeof r, "x%.1f  %d/%d", czoom, oi + 1, CATS[ci].n); else snprintf(r, sizeof r, "%d/%d", oi + 1, CATS[ci].n);
  gfx_fill(0, 0, 192, 9, 0); gfx_text(&jy_fontS, 2, 1, name, 2); gfx_text_r(&jy_fontS, 190, 1, r, 2); gfx_invert(0, 0, 192, 9);
}
static void chip(const char *s) {
  if (hint_ms <= 0) return;
  int w = gfx_text_w(&jy_fontS, s) + 3;
  gfx_fill(192 - w, 56, w, 8, 0); gfx_rect(192 - w, 55, w, 9, 2); gfx_text(&jy_fontS, 194 - w, 56, s, 2);
}
static void facts(const obj *o) {
  for (int i = 0; i < 5 && o->fact[i]; i++) {
    const char *bar = strchr(o->fact[i], '|'); char l[24]; int n = (int)(bar - o->fact[i]), y = 11 + i * 10;
    if (n > 23) n = 23;
    memcpy(l, o->fact[i], n); l[n] = 0;
    gfx_text(&jy_fontS, 3, y, l, 2); gfx_text_r(&jy_fontS, 189, y, bar + 1, 2);
  }
}
static void moon_view(void) {
  static const char *const N[8] = { "New Moon", "Waxing Crescent", "First Quarter", "Waxing Gibbous", "Full Moon", "Waning Gibbous", "Last Quarter", "Waning Crescent" };
  double P = 29.530588853, age = fmod(moon_jd - 2451550.26, P); if (age < 0) age += P;   /* mean cycle: within about a day */
  int y, m, d; jd_date(moon_jd, &y, &m, &d); char b[32];
  art_moon(age);
  /* the four named moments get about a day each; the rest of the cycle is crescent or gibbous */
  double q = age / (P / 4); int near = (int)floor(q + .5);
  int phase = fabs(q - near) * (P / 4) <= 1.0 ? (near % 4) * 2 : (int)floor(q) * 2 + 1;
  snprintf(b, sizeof b, "%d-%02d-%02d", y, m, d); gfx_text(&jy_fontS, 68, 13, b, 0);
  gfx_text(&jy_fontS, 68, 25, N[phase], 0);
  snprintf(b, sizeof b, "Lit %.0f%%  Age %.1f d", (1 - cos(2 * M_PI * age / P)) * 50, age); gfx_text(&jy_fontS, 68, 37, b, 0);
  gfx_text(&jy_fontS, 68, 49, "\xe2\x97\x80\xe2\x96\xb6 day \xe2\x96\xb2\xe2\x96\xbc week EXE date", 0);
}
static void weight_view(void) {
  static const struct { const char *n; double g; } W[] = { {"Earth",9.81},{"Moon",1.62},{"Mercury",3.70},{"Venus",8.87},{"Mars",3.72},{"Jupiter",24.79},{"Saturn",10.44},{"Pluto",0.62} };
  char b[32]; snprintf(b, sizeof b, "Mass %d kg  (\xe2\x97\x80\xe2\x96\xb6 \xe2\x96\xb2\xe2\x96\xbc)", mass); gfx_text(&jy_fontS, 3, 11, b, 2);
  for (int i = 0; i < LEN(W); i++) {
    int x = i < 4 ? 3 : 99, y = 23 + (i % 4) * 10;
    gfx_text(&jy_fontS, x, y, W[i].n, 2); snprintf(b, sizeof b, "%.0f N", mass * W[i].g); gfx_text_r(&jy_fontS, x + 88, y, b, 2);
  }
}
/* 3D objects (planets, spacecraft) can be turned and zoomed; flat scenes (nebulae, galaxies, orbit maps, diagrams, charts) stay as drawn */
static int is3d(const obj *o) { return o->kind == K_CRAFT || (o->kind == K_PIC && o->art == art_planet && art_is_globe(o->arg)) || (o->kind == K_PIC && o->art == art_shaula3d); }
static void view(void) {
  const obj *o = cur();
  g_fullscreen = 1; gfx_clear(); art_time(anim);
  if (st == S_FACTS) facts(o);
  else if (o->kind == K_PIC) { if (is3d(o)) art_view(cyaw, cpitch, czoom); else art_view(0, 0, 1); o->art(o->arg); art_view(0, 0, 1); }
  else if (o->kind == K_CRAFT) { art_view(0, cpitch, czoom); art_craft(o->arg, spin); art_view(0, 0, 1); }
  else if (o->kind == K_SIZES) art_sizes();
  else if (o->kind == K_MOON) moon_view();
  else if (o->kind == K_WEIGHT) weight_view();
  else if (o->kind == K_SKY) { sky_setup(); sky_draw(); }
  titlebar(o->name);
  if (st == S_VIEW && o->kind == K_SKY && hint_ms > 0) chip("\xe2\x97\x80\xe2\x96\xb6 turn  \xe2\x96\xb2\xe2\x96\xbc time  EXE: place");
  if (st == S_VIEW && (o->kind == K_PIC || o->kind == K_CRAFT)) {
    if (is3d(o)) chip(hint_ms > 2200 ? "\xe2\x97\x80\xe2\x96\xb6\xe2\x96\xb2\xe2\x96\xbc turn   +/- zoom" : paused ? "EXE: details  DEL: reset  0: play" : "EXE: details  DEL: reset  0: pause");
    else chip(paused ? "EXE: details   0: play" : "EXE: details   0: pause");
  }
}
static const char *cat_name(int i) { return CATS[i].name; }
static const char *obj_name(int i) { return CATS[ci].o[i].name; }
static void draw(void) {
  switch (st) {
    case S_CATS: g_xtitle = "Astronomy"; br_draw(cat_name, NCAT, ci, &ctop); break;
    case S_ITEMS: g_xtitle = CATS[ci].name; br_draw(obj_name, CATS[ci].n, oi, &otop); break;
    case S_FORM: g_xtitle = cur()->name; form_draw_dec(&F); break;
    case S_RESULT: g_xtitle = cur()->name; rv_draw(&RV); break;
    default: view();
  }
}

/* ---- keys ---- */
static void open_obj(void) {
  const obj *o = cur();
  hint_ms = 4200; cyaw = cpitch = 0; czoom = 1;
  if (o->kind == K_CALC || o->kind == K_SKY || o->kind == K_PLAN) open_form(); else st = S_VIEW;
}
static void form_done(void) {
  const obj *o = cur();
  if (o->kind == K_MOON) {
    if (F.val[0] < 1 || F.val[0] > 9999 || F.val[1] < 1 || F.val[1] > 12 || F.val[2] < 1 || F.val[2] > 31) { ui_error(E_RANGE, 0); return; }
    moon_jd = julian(floor(F.val[0]), floor(F.val[1]), floor(F.val[2])) + .5; st = S_VIEW;
  } else if (o->kind == K_SKY || o->kind == K_PLAN) {
    if (F.val[0] < -90 || F.val[0] > 90 || F.val[3] < 1 || F.val[3] > 12) { ui_error(E_RANGE, 0); return; }
    if (o->kind == K_PLAN) { planets_result(); st = S_RESULT; } else { sky_dh = 0; st = S_VIEW; }
  } else {
    int e = calculate(o->calc, F.val); if (e) { ui_error(e, 0); return; }
    st = S_RESULT;
  }
  F.sel = 0;
}
static void key(int k) {
  int up = k == JK_BACK || k == JK_AC;
  switch (st) {
    case S_CATS: if (br_key(k, NCAT, &ci)) { st = S_ITEMS; oi = otop = 0; } break;
    case S_ITEMS: if (up) st = S_CATS; else if (br_key(k, CATS[ci].n, &oi)) open_obj(); break;
    case S_FORM:
      if (k == JK_BACK || (k == JK_AC && !F.in.ed.n)) { st = cur()->kind == K_MOON ? S_VIEW : S_ITEMS; break; }
      if (form_key(&F, k) == 1) form_done();
      break;
    case S_RESULT: if (!rv_key(&RV, k) && (up || k == JK_OK || k == JK_EXE)) st = S_FORM; break;
    default: {                                    /* S_VIEW and S_FACTS */
      const obj *o = cur();
      if (up) { st = st == S_FACTS ? S_VIEW : o->kind == K_SKY ? S_FORM : S_ITEMS; break; }
      if (st == S_FACTS) { if (k == JK_OK || k == JK_EXE) st = S_VIEW; break; }
      int d3 = is3d(o), dx = (k == JK_RIGHT) - (k == JK_LEFT), dy = (k == JK_DOWN) - (k == JK_UP);
      if (k == JK_DEL && o->kind == K_SKY) { sky_dh = 0; facing = 180; break; }
      if (k == JK_0 && (o->kind == K_PIC || o->kind == K_CRAFT)) { paused = !paused; break; }
      if (k == JK_DEL && d3) { cyaw = cpitch = 0; czoom = 1; if (o->kind == K_CRAFT) spin = .6; break; }          /* back to the starting view */
      if ((k == JK_ADD || k == JK_SUB) && d3) {
        double lo = o->kind == K_CRAFT ? .5 : .4, hi = 2.5;
        czoom *= k == JK_ADD ? 1.25 : .8; if (czoom > hi) czoom = hi; if (czoom < lo) czoom = lo; if (fabs(czoom - 1) < .03) czoom = 1; break; }
      if (dx || dy) {
        if (o->kind == K_CRAFT) { spin += .3 * dx; cpitch += .12 * dy; if (cpitch > .7) cpitch = .7; if (cpitch < -.7) cpitch = -.7; }
        else if (d3) { cyaw += .25 * dx; cpitch += .2 * dy; if (cpitch > 1.3) cpitch = 1.3; if (cpitch < -1.3) cpitch = -1.3; }
        else if (o->kind == K_SKY) { facing = (facing + 360 + 15 * dx) % 360; sky_dh -= dy; }
        else if (o->kind == K_MOON) moon_jd += dx - 7 * dy;                              /* right: next day, up: next week */
        else if (o->kind == K_WEIGHT) { mass += 5 * dx - 25 * dy; if (mass < 5) mass = 5; if (mass > 300) mass = 300; }
        break;
      }
      if (k == JK_OK || k == JK_EXE) {
        if (o->kind == K_MOON) open_form();
        else if (o->kind == K_SKY) st = S_FORM;
        else if (o->kind == K_PIC || o->kind == K_CRAFT) st = S_FACTS;
      }
    }
  }
}
static void tick(uint32_t ms) {
  if (br_tick(ms)) { if (st == S_CATS) { st = S_ITEMS; oi = otop = 0; } else if (st == S_ITEMS) open_obj(); }
  if (hint_ms > 0) hint_ms -= (int)ms;
  if (st == S_VIEW && !paused) { anim += ms / 1000.0; if (cur()->kind == K_CRAFT) spin += ms * .0007; }       /* everything keeps moving */
}
static void enter(void) { g_xtick = tick; st = S_CATS; }
/* TOOLS jumps straight to a category from anywhere in the app */
static menuitem MI[NCAT];
static int menu(int id) {
  if (id < 0x5b000 || id >= 0x5b000 + NCAT) return 0;
  ui_menu_close(); ci = id - 0x5b000; st = S_ITEMS; oi = otop = 0; return 1;
}
static void tools(void) { for (int i = 0; i < NCAT; i++) MI[i] = (menuitem){ CATS[i].name, 0x5b000 + i, 0, 0 }; ui_open_tools(MI, NCAT); }
const appvt app_ast = { enter, key, draw, menu, tools, NULL };

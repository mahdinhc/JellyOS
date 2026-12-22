/* Astronomy pictures (astro_art.c), drawn on demand: no picture cache. Title bar covers rows 0..8. */
#ifndef ASTRO_H
#define ASTRO_H
#include "core.h"
#define NCON 20
void art_planet(int which);      /* AP_* */
void art_time(double seconds);
void art_view(double yaw, double pitch, double zoom);   /* camera for 3D objects: globes and craft */
int art_is_globe(int which);               /* AP_*: a single 3D ball that turns natively */
void art_deep(int which);        /* AD_* */
void art_shaula3d(int which);    /* AS_*: Shaula in 3D, turns with the arrows and zooms with + and - */
void art_constellation(int i);   /* 0..NCON-1 */
void art_craft(int which, double spin);  /* AC_* */
void art_moon(double age_days);
void art_sizes(void);
/* Sun, Moon and planets (ephem.c) */
enum { EB_SUN, EB_MOON, EB_MERCURY, EB_VENUS, EB_MARS, EB_JUPITER, EB_SATURN, EB_COUNT };
void ephem_body(int b, double jd, double *ra_h, double *dec_deg, double *dist);   /* RA hours, Dec degrees, distance AU (Moon: Earth radii) */
const char *ephem_name(int b);
/* Sky map: constellation catalogue positions */
int  con_count(int c);
void con_star(int c, int i, double *ra_h, double *dec_deg, double *mag);
const char *con_lines(int c);    /* pairs of letters, 'a' = star 0 */
int  con_names(int c, int i, int *star, const char **name);   /* i-th named star of constellation c; 0 when none left */
enum { AP_SUN, AP_MERCURY, AP_VENUS, AP_EARTH, AP_MARS, AP_BELT, AP_JUPITER, AP_IO, AP_EUROPA, AP_GANYMEDE,
       AP_SATURN, AP_TITAN, AP_URANUS, AP_NEPTUNE, AP_PLUTO, AP_COMET, AP_MAP, AP_ECLIPSE, AP_FIND_POLARIS, AP_FIND_M31,
       AP_MOON, AP_CALLISTO, AP_ENCELADUS, AP_TRITON, AP_CHARON, AP_CERES };
enum { AD_HR, AD_PLEIADES, AD_GLOBULAR, AD_ORION_NEB, AD_HORSEHEAD, AD_PILLARS, AD_RING, AD_CRAB, AD_SUPERNOVA, AD_PULSAR, AD_BLACKHOLE,
       AD_MILKYWAY, AD_MW_SIDE, AD_ANDROMEDA, AD_COLLISION, AD_WHIRLPOOL, AD_SOMBRERO, AD_QUASAR,
       AD_STARSIZES, AD_BINARY, AD_TRANSIT, AD_HELIX, AD_TRIANGULUM, AD_LMC, AD_CENA, AD_M87,
       AD_SHAULA, AD_CATSEYES, AD_SHAULA3 };
enum { AS_STAR, AS_ORBITS, AS_EYES };
enum { AC_ROCKET, AC_LANDER, AC_ISS, AC_HUBBLE, AC_JWST, AC_VOYAGER, AC_SPUTNIK, AC_APOLLO, AC_ROVER, AC_PARKER };
#endif

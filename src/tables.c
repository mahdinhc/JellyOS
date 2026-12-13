/* Scientific constants (CODATA 2018) and unit-conversion tables. */
#include "core.h"

const sconst SCONST[47] = {
  /* Universal */
  { "h", 6.62607015e-34, "Planck constant" }, { "\xc4\xa7", 1.054571817e-34, "Dirac constant" }, { "c", 299792458.0, "Speed of light in vacuum" },
  { "\xce\xb5" "0", 8.8541878128e-12, "Electric constant" }, { "\xce\xbc" "0", 1.25663706212e-6, "Magnetic constant" },
  { "Z0", 376.730313668, "Characteristic impedance of vacuum" }, { "G", 6.6743e-11, "Newtonian constant of gravitation" },
  { "lP", 1.616255e-35, "Planck length" }, { "tP", 5.391247e-44, "Planck time" },
  /* Electromagnetic */
  { "\xce\xbcN", 5.0507837461e-27, "Nuclear magneton" }, { "\xce\xbcB", 9.2740100783e-24, "Bohr magneton" }, { "e", 1.602176634e-19, "Elementary charge" },
  { "\xce\xa6" "0", 2.067833848e-15, "Magnetic flux quantum" }, { "G0", 7.748091729e-5, "Conductance quantum" },
  { "KJ", 4.835978484e14, "Josephson constant" }, { "RK", 25812.80745, "Von Klitzing constant" },
  /* Atomic & Nuclear */
  { "mp", 1.67262192369e-27, "Proton mass" }, { "mn", 1.67492749804e-27, "Neutron mass" }, { "me", 9.1093837015e-31, "Electron mass" },
  { "m\xce\xbc", 1.883531627e-28, "Muon mass" }, { "a0", 5.29177210903e-11, "Bohr radius" }, { "\xce\xb1", 7.2973525693e-3, "Fine-structure constant" },
  { "re", 2.8179403262e-15, "Classical electron radius" }, { "\xce\xbb" "C", 2.42631023867e-12, "Compton wavelength" },
  { "\xce\xb3p", 2.6752218744e8, "Proton gyromagnetic ratio" }, { "\xce\xbb" "Cp", 1.32140985539e-15, "Proton Compton wavelength" },
  { "\xce\xbb" "Cn", 1.31959090581e-15, "Neutron Compton wavelength" }, { "R\xe2\x88\x9e", 10973731.56816, "Rydberg constant" },
  { "\xce\xbcp", 1.41060679736e-26, "Proton magnetic moment" }, { "\xce\xbce", -9.2847647043e-24, "Electron magnetic moment" },
  { "\xce\xbcn", -9.6623651e-27, "Neutron magnetic moment" }, { "\xce\xbc\xce\xbc", -4.4904483e-26, "Muon magnetic moment" },
  { "m\xcf\x84", 3.16754e-27, "Tau mass" },
  /* Physico-chemical */
  { "mu", 1.6605390666e-27, "Atomic mass unit" }, { "F", 96485.33212, "Faraday constant" }, { "NA", 6.02214076e23, "Avogadro constant" },
  { "k", 1.380649e-23, "Boltzmann constant" }, { "Vm", 0.022413969545, "Molar volume of ideal gas" }, { "R", 8.314462618, "Molar gas constant" },
  { "c1", 3.741771852e-16, "First radiation constant" }, { "c2", 0.01438776877, "Second radiation constant" },
  { "\xcf\x83", 5.670374419e-8, "Stefan-Boltzmann constant" },
  /* Adopted values */
  { "gn", 9.80665, "Standard gravity" }, { "atm", 101325.0, "Standard atmosphere" }, { "RK-90", 25812.807, "Von Klitzing (1990)" },
  { "KJ-90", 4.835979e14, "Josephson (1990)" },
  /* Other */
  { "t", 273.15, "Celsius temperature" },
};

const unitconv UNITS[] = {
  { "in\xe2\x96\xb6" "cm", 2.54, 0, 0, 0 }, { "cm\xe2\x96\xb6" "in", 1 / 2.54, 0, 0, 1 }, { "ft\xe2\x96\xb6m", 0.3048, 0, 0, 0 }, { "m\xe2\x96\xb6" "ft", 1 / 0.3048, 0, 0, 1 },
  { "yd\xe2\x96\xb6m", 0.9144, 0, 0, 0 }, { "m\xe2\x96\xb6yd", 1 / 0.9144, 0, 0, 1 }, { "mile\xe2\x96\xb6km", 1.609344, 0, 0, 0 }, { "km\xe2\x96\xb6mile", 1 / 1.609344, 0, 0, 1 },
  { "n mile\xe2\x96\xb6m", 1852, 0, 0, 0 }, { "m\xe2\x96\xb6n mile", 1 / 1852.0, 0, 0, 1 }, { "pc\xe2\x96\xb6km", 3.0856775814913673e13, 0, 0, 0 }, { "km\xe2\x96\xb6pc", 1 / 3.0856775814913673e13, 0, 0, 1 },
  { "acre\xe2\x96\xb6m\xc2\xb2", 4046.8564224, 0, 1, 0 }, { "m\xc2\xb2\xe2\x96\xb6" "acre", 1 / 4046.8564224, 0, 1, 1 },
  { "gal(US)\xe2\x96\xb6L", 3.785411784, 0, 2, 0 }, { "L\xe2\x96\xb6gal(US)", 1 / 3.785411784, 0, 2, 1 }, { "gal(UK)\xe2\x96\xb6L", 4.54609, 0, 2, 0 }, { "L\xe2\x96\xb6gal(UK)", 1 / 4.54609, 0, 2, 1 },
  { "oz\xe2\x96\xb6g", 28.349523125, 0, 3, 0 }, { "g\xe2\x96\xb6oz", 1 / 28.349523125, 0, 3, 1 }, { "lb\xe2\x96\xb6kg", 0.45359237, 0, 3, 0 }, { "kg\xe2\x96\xb6lb", 1 / 0.45359237, 0, 3, 1 },
  { "km/h\xe2\x96\xb6m/s", 1 / 3.6, 0, 4, 0 }, { "m/s\xe2\x96\xb6km/h", 3.6, 0, 4, 1 },
  { "atm\xe2\x96\xb6Pa", 101325, 0, 5, 0 }, { "Pa\xe2\x96\xb6" "atm", 1 / 101325.0, 0, 5, 1 }, { "mmHg\xe2\x96\xb6Pa", 133.322387415, 0, 5, 0 }, { "Pa\xe2\x96\xb6mmHg", 1 / 133.322387415, 0, 5, 1 },
  { "kgf/cm\xc2\xb2\xe2\x96\xb6Pa", 98066.5, 0, 5, 0 }, { "Pa\xe2\x96\xb6kgf/cm\xc2\xb2", 1 / 98066.5, 0, 5, 1 },
  { "lbf/in\xc2\xb2\xe2\x96\xb6kPa", 6.894757293168, 0, 5, 0 }, { "kPa\xe2\x96\xb6lbf/in\xc2\xb2", 1 / 6.894757293168, 0, 5, 1 },
  { "kgf\xc2\xb7m\xe2\x96\xb6J", 9.80665, 0, 6, 0 }, { "J\xe2\x96\xb6kgf\xc2\xb7m", 1 / 9.80665, 0, 6, 1 }, { "J\xe2\x96\xb6" "cal15", 1 / 4.1855, 0, 6, 1 }, { "cal15\xe2\x96\xb6J", 4.1855, 0, 6, 0 },
  { "hp\xe2\x96\xb6kW", 0.74569987158227, 0, 7, 0 }, { "kW\xe2\x96\xb6hp", 1 / 0.74569987158227, 0, 7, 1 },
  { "\xc2\xb0" "F\xe2\x96\xb6\xc2\xb0" "C", 1 / 1.8, -32 / 1.8, 8, 0 }, { "\xc2\xb0" "C\xe2\x96\xb6\xc2\xb0" "F", 1.8, 32, 8, 1 },
};
const int UNIT_COUNT = sizeof UNITS / sizeof UNITS[0];

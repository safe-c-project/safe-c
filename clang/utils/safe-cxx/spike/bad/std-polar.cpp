// polar is undefined for a negative or NaN radius (issue #140).
// expect: 'polar' is not allowed
#include <complex>
std::complex<double> f(double r, double t) { return std::polar(r, t); }

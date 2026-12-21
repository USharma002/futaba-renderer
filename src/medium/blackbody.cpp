#include "blackbody.h"

#include <algorithm>
#include <cmath>

namespace futaba {

namespace {

// Planck's law, lambda in metres
double planck(double lambda, double kelvin) {
    const double c = 299792458.0;
    const double h = 6.62606957e-34;
    const double k = 1.3806488e-23;
    return (2.0 * h * c * c) / (std::pow(lambda, 5.0) * (std::exp((h * c) / (lambda * k * kelvin)) - 1.0));
}

double piecewiseGaussian(double lambda, double mean, double sigmaBelow, double sigmaAbove) {
    const double t = (lambda - mean) / (lambda < mean ? sigmaBelow : sigmaAbove);
    return std::exp(-0.5 * t * t);
}

// CIE 1931 fit of Wyman, Sloan and Shirley 2013
double cieX(double nm) {
    return 1.056 * piecewiseGaussian(nm, 599.8, 37.9, 31.0) + 0.362 * piecewiseGaussian(nm, 442.0, 16.0, 26.7)
         - 0.065 * piecewiseGaussian(nm, 501.1, 20.4, 26.2);
}

double cieY(double nm) {
    return 0.821 * piecewiseGaussian(nm, 568.8, 46.9, 40.5) + 0.286 * piecewiseGaussian(nm, 530.9, 16.3, 31.1);
}

double cieZ(double nm) {
    return 1.217 * piecewiseGaussian(nm, 437.0, 11.8, 36.0) + 0.681 * piecewiseGaussian(nm, 459.0, 26.0, 13.8);
}

} // namespace

Color3f blackbodyColour(float kelvin) {
    if (kelvin <= 0.f)
        return Color3f(0.f);

    const double peakWavelength = 2.8977721e-3 / kelvin;
    const double normalisation  = 1.0 / planck(peakWavelength, kelvin);

    double X = 0.0, Y = 0.0, Z = 0.0;
    for (int nm = 360; nm <= 830; ++nm) {
        const double value = planck(nm * 1e-9, kelvin) * normalisation;
        X += value * cieX(nm);
        Y += value * cieY(nm);
        Z += value * cieZ(nm);
    }

    const double r =  3.2404542 * X - 1.5371385 * Y - 0.4985314 * Z;
    const double g = -0.9692660 * X + 1.8760108 * Y + 0.0415560 * Z;
    const double b =  0.0556434 * X - 0.2040259 * Y + 1.0572252 * Z;
    return Color3f((float)std::max(r, 0.0), (float)std::max(g, 0.0), (float)std::max(b, 0.0));
}

} // namespace futaba

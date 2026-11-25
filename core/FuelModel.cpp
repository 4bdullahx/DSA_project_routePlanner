// FuelModel.cpp - simple fuel formulas.
#include "FuelModel.h"

// Default numbers from the brief.
FuelSettings::FuelSettings() {
    kmPerLitre = 10.0;
    pricePerLitre = 270.0;
    averageSpeedKmh = 25.0;
}

// litres = km / km_per_litre
double FuelSettings::litres(double km) const {
    return km / kmPerLitre;
}

// cost = litres * price
double FuelSettings::cost(double km) const {
    return litres(km) * pricePerLitre;
}

// minutes = hours * 60 = km / speed * 60
double FuelSettings::minutes(double km) const {
    return km / averageSpeedKmh * 60.0;
}

// Zero or negative numbers would give nonsense (or divide by zero).
bool FuelSettings::isValid() const {
    return kmPerLitre > 0.0 && pricePerLitre > 0.0 && averageSpeedKmh > 0.0;
}

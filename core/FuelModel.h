// FuelModel.h - petrol, cost and time for a given driving distance.
//   litres  = km / kmPerLitre
//   cost    = litres * pricePerLitre
//   minutes = km / averageSpeedKmh * 60
// Assumption: the same consumption and speed on every road, no live traffic.
#ifndef FUELMODEL_H
#define FUELMODEL_H

class FuelSettings {
public:
    FuelSettings();                       // defaults: 10 km/l, Rs 270 per litre, 25 km/h

    double kmPerLitre;                    // fuel economy (city driving)
    double pricePerLitre;                 // petrol price in rupees - update to today's price
    double averageSpeedKmh;               // average city speed

    double litres(double km) const;       // petrol needed for km
    double cost(double km) const;         // rupees for km
    double minutes(double km) const;      // driving time for km
    bool isValid() const;                 // all three numbers must be > 0
};

#endif

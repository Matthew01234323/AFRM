#include "Aircraft.hpp"

#include <stdexcept>

Aircraft::Aircraft(std::string registration, std::string model, double cruiseSpeed,
                   double burnRate, double efficiency, double maxWeight, bool midFlightRefuel,
                   FuelSystem fuelSystem)
    : registration(registration),
      model(model),
      cruiseSpeed(cruiseSpeed),
      burnRate(burnRate),
      efficiency(efficiency),
      maxWeight(maxWeight),
      midFlightRefuel(midFlightRefuel),
      fuelSystem(fuelSystem) {}

std::string Aircraft::getRegistration() const { return registration; }
std::string Aircraft::getModel() const { return model; }
FuelSystem& Aircraft::getFuelSystem() { return fuelSystem; }
const FuelSystem& Aircraft::getFuelSystem() const { return fuelSystem; }
double Aircraft::getEfficiency() const { return efficiency; }
double Aircraft::getBurnRate() const { return burnRate; }
double Aircraft::getCruiseSpeed() const { return cruiseSpeed; }
double Aircraft::getMaxWeight() const { return maxWeight; }
bool Aircraft::canRefuel() const { return midFlightRefuel; }

double Aircraft::fuelBurn(double distance, const Weather& weather, double heading) const {
    const double groundSpeed = cruiseSpeed - weather.headwind(heading);
    if (groundSpeed <= 0) throw std::domain_error("headwind is equal to or above cruise speed");
    const double hours = distance / groundSpeed;
    return hours * burnRate;
}

double Aircraft::maxRange() const {
    const double hours = fuelSystem.totalCapacity() / burnRate;
    return hours * cruiseSpeed;
}

#include "PlanForm.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>

#include "FlightPlan.hpp"
#include "FuelCalculator.hpp"
#include "InputLimits.hpp"

bool parseNumber(const std::string& text, double min, double max, double& value) {
    std::size_t first = text.find_first_not_of(" \t");
    std::size_t last = text.find_last_not_of(" \t");
    if (first == std::string::npos) return false;
    std::string trimmed = text.substr(first, last - first + 1);
    try {
        std::size_t used = 0;
        value = std::stod(trimmed, &used);
        return used == trimmed.size() && std::isfinite(value) && inRange(value, min, max);
    } catch (...) {
        return false;
    }
}

static std::string rangeText(double min, double max) {
    std::ostringstream out;
    out << min << " and " << max;
    return out.str();
}

static bool readField(const std::string& text, const std::string& name, double min, double max,
                      Field field, double& value, PlanFormResult& result) {
    if (parseNumber(text, min, max, value)) return true;
    result.error = name + " must be a number between " + rangeText(min, max) + ".";
    result.errorField = field;
    return false;
}

PlanFormResult calculatePlan(const std::vector<Aircraft>& presets, const PlanFormInput& input) {
    PlanFormResult result;
    if (input.preset >= presets.size()) {
        result.error = "Select an aircraft preset.";
        result.errorField = Field::Preset;
        return result;
    }

    double distance, heading, windSpeed, windDirection, temperature;
    if (!readField(input.distance, "Distance", limits::minDistance, limits::maxDistance,
                   Field::Distance, distance, result) ||
        !readField(input.heading, "Heading", limits::minHeading, limits::maxHeading,
                   Field::Heading, heading, result) ||
        !readField(input.windSpeed, "Wind speed", limits::minWindSpeed, limits::maxWindSpeed,
                   Field::WindSpeed, windSpeed, result) ||
        !readField(input.windDirection, "Wind direction", limits::minWindDirection,
                   limits::maxWindDirection, Field::WindDirection, windDirection, result) ||
        !readField(input.temperature, "Temperature", limits::minTemperature,
                   limits::maxTemperature, Field::Temperature, temperature, result)) {
        return result;
    }

    Aircraft aircraft = presets[input.preset];
    std::vector<FuelTank>& tanks = aircraft.getFuelSystem().getTanks();
    if (input.tankFuel.size() != tanks.size()) {
        result.error = "Enter the fuel for all " + std::to_string(tanks.size()) + " tanks.";
        result.errorField = Field::Tank;
        return result;
    }
    for (std::size_t i = 0; i < tanks.size(); i++) {
        double amount;
        if (!readField(input.tankFuel[i], "Fuel in " + tanks[i].getId(), 0, tanks[i].getCapacity(),
                       Field::Tank, amount, result)) {
            result.errorTank = i;
            return result;
        }
        tanks[i].addFuel(amount);
    }

    Route route(distance, heading);
    Weather weather(windSpeed, windDirection, temperature);
    FlightPlan plan(aircraft, route, weather);
    try {
        result.trip = FuelCalculator::tripFuel(aircraft, route, weather);
        result.required = plan.requiredFuel();
    } catch (const std::domain_error&) {
        result.error = "The headwind is equal to or above the cruise speed, so this flight cannot be planned.";
        result.errorField = Field::WindSpeed;
        return result;
    }

    result.ok = true;
    result.headwind = weather.headwind(heading);
    result.contingency = FuelCalculator::contingencyFuel(result.trip);
    result.reserve = FuelCalculator::reserveFuel(aircraft);
    result.onBoard = aircraft.getFuelSystem().totalFuel();
    result.maxRange = FuelCalculator::maxRange(aircraft);
    result.missing = std::max(0.0, result.required - result.onBoard);
    result.valid = plan.validate();
    return result;
}

std::string formatResult(const Aircraft& aircraft, const PlanFormResult& result) {
    if (!result.ok) return result.error;

    std::ostringstream out;
    out << std::fixed << std::setprecision(2);
    out << aircraft.getRegistration() << "  " << aircraft.getModel() << "\r\n\r\n"
        << "Headwind:        " << result.headwind << " kt\r\n"
        << "Trip fuel:       " << result.trip << " kg\r\n"
        << "Contingency:     " << result.contingency << " kg\r\n"
        << "Final reserve:   " << result.reserve << " kg\r\n"
        << "Required:        " << result.required << " kg\r\n"
        << "On board:        " << result.onBoard << " kg\r\n"
        << "Max range:       " << result.maxRange << " nm (with reserves)\r\n";
    if (result.missing > 0) {
        out << "\r\n"
            << (aircraft.canRefuel() ? "Mid-flight refuel needed: " : "Not enough fuel - short by ")
            << result.missing << " kg\r\n";
    }
    out << "\r\nFlight plan: " << (result.valid ? "VALID" : "NOT VALID");
    return out.str();
}

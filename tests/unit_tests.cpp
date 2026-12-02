#include <cmath>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "Aircraft.hpp"
#include "Fleet.hpp"
#include "FlightPlan.hpp"
#include "FuelCalculator.hpp"
#include "FuelTank.hpp"
#include "InputLimits.hpp"
#include "Route.hpp"
#include "TestSupport.hpp"
#include "Weather.hpp"

void testHeadwind(Checker& c) {
    Weather wind(25, 90, 15);
    c.check(near(wind.headwind(90), 25), "UT-01a", "Wind from ahead is a +25 kt headwind",
            show(wind.headwind(90)));
    c.check(near(wind.headwind(270), -25), "UT-01b", "Wind from behind is a -25 kt tailwind",
            show(wind.headwind(270)));
    c.check(near(wind.headwind(180), 0), "UT-01c", "Wind from the side has no headwind",
            show(wind.headwind(180)));

    Weather north(40, 30, 15);
    c.check(near(north.headwind(0), north.headwind(360), 1e-9), "UT-02",
            "Heading 0 and 360 give the same headwind");
}

void testFuelCalculations(Checker& c) {
    std::vector<Aircraft> presets = loadFleet();
    Aircraft sim2 = preset(presets, "SIM-002");
    Aircraft sim4 = preset(presets, "SIM-004");
    const Weather calm(0, 0, 15);

    double trip = FuelCalculator::tripFuel(sim2, Route(275, 90), calm);
    c.check(near(trip, 650.00), "UT-03", "SIM-002 trip fuel for 275 nm, no wind = 650.00 kg",
            show(trip));

    double contingency = FuelCalculator::contingencyFuel(650);
    c.check(near(contingency, 32.50), "UT-05", "Contingency for 650 kg trip = 32.50 kg",
            show(contingency));

    double reserve2 = FuelCalculator::reserveFuel(sim2);
    double reserve4 = FuelCalculator::reserveFuel(sim4);
    c.check(near(reserve2, 325.00), "UT-06a", "SIM-002 reserve = 325.00 kg", show(reserve2));
    c.check(near(reserve4, 428.57), "UT-06b", "SIM-004 reserve = 428.57 kg", show(reserve4));

    FlightPlan plan(sim2, Route(275, 90), calm);
    c.check(near(plan.requiredFuel(), 1007.50), "UT-07",
            "SIM-002 required fuel for 275 nm, no wind = 1007.50 kg", show(plan.requiredFuel()));

    double range2 = FuelCalculator::maxRange(sim2);
    double range4 = FuelCalculator::maxRange(sim4);
    c.check(near(range2, 1883.70), "UT-08a", "SIM-002 max range = 1883.70 nm", show(range2));
    c.check(near(range4, 2661.90), "UT-08b", "SIM-004 max range = 2661.90 nm", show(range4));
}

bool refused(const FlightPlan& plan) {
    try {
        plan.requiredFuel();
        return false;
    } catch (const std::domain_error&) {
        return true;
    }
}

void testGroundSpeed(Checker& c) {
    std::vector<Aircraft> presets = loadFleet();
    Aircraft sim2 = preset(presets, "SIM-002");
    sim2.getFuelSystem().getTanks()[0].addFuel(5000);

    double trip = FuelCalculator::tripFuel(sim2, Route(500, 90), Weather(250, 90, 15));
    c.check(near(trip, 13000.00), "UT-04a",
            "SIM-002, 500 nm, 250 kt headwind: trip fuel = 13000.00 kg", show(trip));

    FlightPlan equal(sim2, Route(500, 90), Weather(275, 90, 15));
    c.check(refused(equal), "UT-04b",
            "SIM-002, 500 nm, 275 kt headwind: fuel calculation is refused with an error");

    FlightPlan stronger(sim2, Route(500, 90), Weather(300, 90, 15));
    c.check(refused(stronger), "UT-04c",
            "SIM-002, 500 nm, 300 kt headwind: fuel calculation is refused with an error");
    c.check(!stronger.validate(), "UT-04d",
            "SIM-002, 500 nm, 300 kt headwind, 5000 kg on board: plan is NOT VALID", "VALID");
}

void checkLimit(Checker& c, const std::string& id, const std::string& name, double min,
                double max) {
    const double step = 0.1;
    bool ok = !inRange(min - step, min, max) && inRange(min, min, max) &&
              inRange(min + step, min, max) && inRange(max - step, min, max) &&
              inRange(max, min, max) && !inRange(max + step, min, max);
    c.check(ok, id, name + " boundaries (" + show(min) + " to " + show(max) + ")");
}

void testInputLimits(Checker& c) {
    checkLimit(c, "UT-09a", "Distance", limits::minDistance, limits::maxDistance);
    checkLimit(c, "UT-09b", "Heading", limits::minHeading, limits::maxHeading);
    checkLimit(c, "UT-09c", "Wind speed", limits::minWindSpeed, limits::maxWindSpeed);
    checkLimit(c, "UT-09d", "Wind direction", limits::minWindDirection, limits::maxWindDirection);
    checkLimit(c, "UT-09e", "Temperature", limits::minTemperature, limits::maxTemperature);

    c.check(limits::minDistance == 1 && limits::maxDistance == 10800, "UT-09f",
            "Distance limits match R-22 (1 to 10800 nm)");
    c.check(limits::maxWindSpeed == 200, "UT-09g", "Wind speed limit matches R-23 (200 kt)");
    c.check(limits::minTemperature == -60 && limits::maxTemperature == 50, "UT-09h",
            "Temperature limits match R-08 (-60 to 50 C)");
}

void testFuelTank(Checker& c) {
    c.check(!FuelTank("MAIN", 5000).addFuel(-0.1), "UT-10a", "Adding -0.1 kg is rejected");
    c.check(FuelTank("MAIN", 5000).addFuel(0), "UT-10b", "Adding 0 kg is accepted");
    c.check(FuelTank("MAIN", 5000).addFuel(5000), "UT-10c", "Filling to capacity is accepted");
    c.check(!FuelTank("MAIN", 5000).addFuel(5000.1), "UT-10d",
            "Adding 0.1 kg over capacity is rejected");

    FuelTank tank("MAIN", 5000);
    tank.addFuel(1000);
    c.check(!tank.removeFuel(1000.1), "UT-10e", "Removing more than the level is rejected");
    c.check(tank.removeFuel(1000) && tank.getLevel() == 0, "UT-10f",
            "Removing exactly the level empties the tank");
}

void testPresets(Checker& c) {
    std::vector<Aircraft> presets = loadFleet();
    c.check(!presets.empty(), "UT-11a", "At least one aircraft preset exists");

    std::set<std::string> registrations;
    bool complete = true;
    std::string problem;
    for (const Aircraft& aircraft : presets) {
        registrations.insert(aircraft.getRegistration());
        const FuelSystem& fuel = aircraft.getFuelSystem();
        bool tanksOk = !fuel.getTanks().empty();
        for (const FuelTank& tank : fuel.getTanks()) tanksOk = tanksOk && tank.getCapacity() > 0;
        if (aircraft.getRegistration().empty() || aircraft.getModel().empty() ||
            aircraft.getBurnRate() <= 0 || aircraft.getEfficiency() <= 0 ||
            aircraft.maxRange() <= 0 || !tanksOk) {
            complete = false;
            problem = aircraft.getRegistration();
        }
    }
    c.check(complete, "UT-11b",
            "Every preset defines registration, model, speed, burn rate, efficiency and tanks",
            problem);
    c.check(registrations.size() == presets.size(), "UT-11c", "Preset registrations are unique");

    c.check(preset(presets, "SIM-003").canRefuel() && !preset(presets, "SIM-001").canRefuel() &&
                !preset(presets, "SIM-002").canRefuel() && !preset(presets, "SIM-004").canRefuel(),
            "UT-11d", "Only SIM-003 is refuel-capable");
}

int main() {
    std::cout << "AFRM stage 1 - unit tests\n\n";
    Checker c;
    testHeadwind(c);
    testFuelCalculations(c);
    testGroundSpeed(c);
    testInputLimits(c);
    testFuelTank(c);
    testPresets(c);
    return c.summary();
}

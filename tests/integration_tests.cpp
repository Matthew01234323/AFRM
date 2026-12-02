#include <cmath>
#include <limits>
#include <string>
#include <vector>

#include "Fleet.hpp"
#include "FlightPlan.hpp"
#include "FuelCalculator.hpp"
#include "InputLimits.hpp"
#include "Route.hpp"
#include "TestSupport.hpp"
#include "Weather.hpp"

std::string planStatus(const std::string& registration, double distance,
                       const std::vector<double>& tankFuel) {
    std::vector<Aircraft> presets = loadFleet();
    Aircraft& aircraft = preset(presets, registration);
    std::vector<FuelTank>& tanks = aircraft.getFuelSystem().getTanks();
    for (std::size_t i = 0; i < tanks.size() && i < tankFuel.size(); i++) {
        tanks[i].addFuel(tankFuel[i]);
    }
    FlightPlan plan(aircraft, Route(distance, 90), Weather(0, 0, 15));
    return plan.validate() ? "VALID" : "NOT VALID";
}

void testValidationBoundary(Checker& c) {
    std::string below = planStatus("SIM-002", 275, {1007.49});
    std::string equal = planStatus("SIM-002", 275, {1007.50});
    std::string above = planStatus("SIM-002", 275, {1007.51});
    c.check(below == "NOT VALID", "IT-01a", "1007.49 kg on board for 1007.50 kg required is NOT VALID",
            below);
    c.check(equal == "VALID", "IT-01b", "1007.50 kg on board for 1007.50 kg required is VALID",
            equal);
    c.check(above == "VALID", "IT-01c", "1007.51 kg on board for 1007.50 kg required is VALID",
            above);
}

void testTotalFuel(Checker& c) {
    std::vector<Aircraft> presets = loadFleet();
    Aircraft& sim1 = preset(presets, "SIM-001");
    std::vector<FuelTank>& tanks = sim1.getFuelSystem().getTanks();
    tanks[0].addFuel(1000);
    tanks[1].addFuel(2000);
    tanks[2].addFuel(1000);
    double total = sim1.getFuelSystem().totalFuel();
    c.check(near(total, 4000), "IT-02", "SIM-001 tanks 1000 + 2000 + 1000 = 4000 kg", show(total));
}

void testShortfall(Checker& c) {
    std::vector<Aircraft> presets = loadFleet();
    Aircraft& sim2 = preset(presets, "SIM-002");
    sim2.getFuelSystem().getTanks()[0].addFuel(500);
    FlightPlan plan(sim2, Route(275, 90), Weather(0, 0, 15));
    double shortfall = plan.requiredFuel() - sim2.getFuelSystem().totalFuel();
    c.check(near(shortfall, 507.50), "IT-03a", "SIM-002 with 500 kg on board is 507.50 kg short",
            show(shortfall));
    c.check(FuelCalculator::needsRefuel(sim2, plan.requiredFuel()), "IT-03b",
            "Shortfall is flagged as needing fuel");
}

void testRefuelAircraft(Checker& c) {
    std::vector<Aircraft> presets = loadFleet();
    Aircraft& sim3 = preset(presets, "SIM-003");
    FlightPlan plan(sim3, Route(10800, 90), Weather(0, 0, 15));
    double refuel = plan.requiredFuel() - sim3.getFuelSystem().totalFuel();
    c.check(!plan.validate(), "IT-04a",
            "SIM-003 with 0 kg on board for 10800 nm is NOT VALID (R-15)",
            plan.validate() ? "marked VALID" : "");
    c.check(near(refuel, plan.requiredFuel()), "IT-04b",
            "Refuel amount equals the full required fuel", show(refuel));
}

void testInjectedErrors(Checker& c) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    c.check(!inRange(nan, limits::minDistance, limits::maxDistance), "IT-06a",
            "NaN distance is rejected");
    c.check(!inRange(inf, limits::minDistance, limits::maxDistance), "IT-06b",
            "Infinite distance is rejected");
    c.check(!inRange(1e9, limits::minDistance, limits::maxDistance), "IT-06c",
            "1e9 nm distance is rejected");

    FuelTank tank("MAIN", 5000);
    bool added = tank.addFuel(nan);
    c.check(!added && tank.getLevel() == 0, "IT-06d", "NaN fuel amount is rejected by the tank",
            added ? "accepted, level is " + show(tank.getLevel()) : "");

    FuelTank infTank("MAIN", 5000);
    c.check(!infTank.addFuel(inf), "IT-06e", "Infinite fuel amount is rejected by the tank");
}

int main() {
    std::cout << "AFRM stage 2 - integration tests\n\n";
    Checker c;
    testValidationBoundary(c);
    testTotalFuel(c);
    testShortfall(c);
    testRefuelAircraft(c);
    testInjectedErrors(c);
    return c.summary();
}

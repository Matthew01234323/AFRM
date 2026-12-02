#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "Fleet.hpp"

int main(int argc, char* argv[]) {
    long count = argc > 1 ? std::atol(argv[1]) : 9000;
    unsigned seed = argc > 2 ? static_cast<unsigned>(std::atol(argv[2])) : 2026;
    std::string outPath = argc > 3 ? argv[3] : "data/generated_flights.csv";

    std::mt19937 rng(seed);
    auto random = [&](double min, double max) {
        return std::uniform_real_distribution<double>(min, max)(rng);
    };
    const std::vector<Aircraft> presets = loadFleet();
    const std::vector<std::string> junk = {"abc", "", "nan", "inf", "1e9", "12abc", "--5"};

    std::ofstream out(outPath);
    out << "id,category,aircraft,distance,heading,wind_speed,wind_dir,temperature,tank_fuel,"
           "expected_required_kg,expected_low_tank,expected_status\n";

    for (long i = 1; i <= count; i++) {
        std::string category = i % 10 < 7 ? "typical" : i % 10 < 9 ? "stress" : "invalid";
        bool stress = category == "stress";
        std::size_t a = rng() % presets.size();

        std::vector<std::string> v = {
            std::to_string(a + 1),
            std::to_string(stress ? random(9000, 10800) : random(50, 3000)),
            std::to_string(random(0, 360)),
            std::to_string(stress ? random(150, 200) : random(0, 80)),
            std::to_string(random(0, 360)),
            std::to_string(random(-60, 50)),
        };

        std::string tanks;
        for (const FuelTank& tank : presets[a].getFuelSystem().getTanks()) {
            double fuel = stress ? (rng() % 2) * tank.getCapacity() : random(0, tank.getCapacity());
            tanks += (tanks.empty() ? "" : ";") + std::to_string(fuel);
        }

        std::string expected;
        if (category == "invalid") {
            v[rng() % v.size()] = junk[rng() % junk.size()];
            expected = "REJECTED";
        }

        out << "G" << i << "," << category;
        for (const std::string& value : v) out << "," << value;
        out << "," << tanks << ",,," << expected << "\n";
    }

    std::cout << "Generated " << count << " cases (seed " << seed << ") in " << outPath << "\n";
    return 0;
}

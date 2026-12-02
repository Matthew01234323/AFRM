#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <sstream>

#include "FlightPlan.hpp"
#include "FuelCalculator.hpp"
#include "InputLimits.hpp"
#include "TestSupport.hpp"

std::vector<std::string> split(const std::string& text, char separator) {
    std::vector<std::string> parts;
    std::stringstream stream(text);
    std::string part;
    while (std::getline(stream, part, separator)) parts.push_back(part);
    if (!text.empty() && text.back() == separator) parts.push_back("");
    return parts;
}

bool toNumber(const std::string& text, double& value) {
    try {
        std::size_t used = 0;
        value = std::stod(text, &used);
        return used == text.size();
    } catch (...) {
        return false;
    }
}

bool readInput(const std::string& text, double min, double max, double& value) {
    return toNumber(text, value) && inRange(value, min, max);
}

double required(const Aircraft& aircraft, double distance, double heading, double windSpeed,
                double windDirection) {
    return FlightPlan(aircraft, Route(distance, heading), Weather(windSpeed, windDirection, 15))
        .requiredFuel();
}

std::vector<std::string> brokenProperties(const Aircraft& aircraft, double distance,
                                          double heading, double windSpeed, double windDirection,
                                          double fuel, bool valid) {
    std::vector<std::string> broken;
    double req = required(aircraft, distance, heading, windSpeed, windDirection);
    double trip =
        FuelCalculator::tripFuel(aircraft, Route(distance, heading), Weather(windSpeed, windDirection, 15));
    double headwind = Weather(windSpeed, windDirection, 15).headwind(heading);
    double calm = required(aircraft, distance, heading, 0, windDirection);

    if (!std::isfinite(req) || req <= 0) broken.push_back("P1 required fuel positive");
    if (!near(req, trip * 1.05 + FuelCalculator::reserveFuel(aircraft), 1e-6))
        broken.push_back("P2 required = trip x 1.05 + reserve");
    if (!(required(aircraft, distance + 1, heading, windSpeed, windDirection) > req))
        broken.push_back("P3 more distance needs more fuel");
    if ((headwind > 1e-9 && req < calm) || (headwind < -1e-9 && req > calm))
        broken.push_back("P4 headwind adds fuel, tailwind saves fuel");
    if (!near(required(aircraft, distance, heading + 360, windSpeed, windDirection), req, 1e-6))
        broken.push_back("P5 heading +360 gives same result");
    if (valid != (fuel >= req)) broken.push_back("P6 VALID only when fuel on board >= required");
    return broken;
}

std::string stamp(const char* format) {
    std::time_t now = std::time(nullptr);
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), format, std::localtime(&now));
    return buffer;
}

int main(int argc, char* argv[]) {
    std::string testFile = argc > 1 ? argv[1] : "data/test_flights.csv";
    std::string folder = argc > 2 ? argv[2] : "results";

    std::ifstream input(testFile);
    if (!input) {
        std::cerr << "Could not open " << testFile << "\n";
        return 1;
    }
    std::filesystem::create_directories(folder);
    std::string resultsFile = folder + "/" + std::filesystem::path(testFile).stem().string() +
                              "_results_" + stamp("%Y-%m-%d_%H-%M-%S") + ".csv";
    std::ofstream output(resultsFile);
    output << "id,category,expected_status,actual_status,expected_required_kg,actual_required_kg,"
              "result,notes\n"
           << std::fixed << std::setprecision(2);

    const std::vector<Aircraft> presets = loadFleet();
    int total = 0, passed = 0;
    std::map<std::string, std::pair<int, int>> byCategory;
    std::map<std::string, int> byProperty;

    const double cpuStart = cpuMs();
    const auto start = std::chrono::steady_clock::now();

    std::string line;
    std::getline(input, line);
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::vector<std::string> f = split(line, ',');
        if (f.size() != 12) continue;

        std::string status = "REJECTED";
        double req = 0, choice, distance, heading, windSpeed, windDirection, temperature;
        std::vector<std::string> notes;

        bool ok = readInput(f[2], 1, presets.size(), choice) && choice == static_cast<int>(choice) &&
                  readInput(f[3], limits::minDistance, limits::maxDistance, distance) &&
                  readInput(f[4], limits::minHeading, limits::maxHeading, heading) &&
                  readInput(f[5], limits::minWindSpeed, limits::maxWindSpeed, windSpeed) &&
                  readInput(f[6], limits::minWindDirection, limits::maxWindDirection, windDirection) &&
                  readInput(f[7], limits::minTemperature, limits::maxTemperature, temperature);

        if (ok) {
            Aircraft aircraft = presets[static_cast<std::size_t>(choice) - 1];
            std::vector<FuelTank>& tanks = aircraft.getFuelSystem().getTanks();
            std::vector<std::string> fuel = split(f[8], ';');
            ok = fuel.size() == tanks.size();
            for (std::size_t i = 0; ok && i < tanks.size(); i++) {
                double amount;
                ok = readInput(fuel[i], 0, tanks[i].getCapacity(), amount) && tanks[i].addFuel(amount);
            }
            if (ok) {
                FlightPlan plan(aircraft, Route(distance, heading),
                                Weather(windSpeed, windDirection, temperature));
                req = plan.requiredFuel();
                status = plan.validate() ? "VALID" : "NOT VALID";
                notes = brokenProperties(aircraft, distance, heading, windSpeed, windDirection,
                                         aircraft.getFuelSystem().totalFuel(), plan.validate());
                for (const std::string& p : notes) byProperty[p]++;
            }
        }

        double expectedReq;
        if (f[11].empty() ? status == "REJECTED" : status != f[11]) notes.push_back("status differs");
        if (status != "REJECTED" && toNumber(f[9], expectedReq) && !near(req, expectedReq))
            notes.push_back("required fuel differs");

        bool pass = notes.empty();
        total++;
        passed += pass;
        byCategory[f[1]].second++;
        byCategory[f[1]].first += pass;

        output << f[0] << "," << f[1] << "," << f[11] << "," << status << "," << f[9] << ",";
        if (status != "REJECTED") output << req;
        output << "," << (pass ? "PASS" : "FAIL") << ",";
        for (std::size_t i = 0; i < notes.size(); i++) output << (i ? " | " : "") << notes[i];
        output << "\n";
    }

    double wallMs =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    double cpu = cpuMs() - cpuStart;
    double ram = peakRamMb();

    std::cout << "AFRM large-scale tests: " << testFile << "\n\n";
    for (const auto& [category, counts] : byCategory)
        std::cout << "  " << std::left << std::setw(12) << category << counts.first << " / "
                  << counts.second << " passed\n";
    for (const auto& [property, count] : byProperty)
        std::cout << "  Broken: " << property << " (" << count << ")\n";
    std::cout << std::fixed << std::setprecision(2) << "\nTotal: " << passed << " / " << total
              << " passed\nTime: " << wallMs << " ms (" << wallMs * 1000 / total
              << " us per case)\nCPU:  " << cpu << " ms (" << cpu / wallMs * 100
              << "% of one core)\nRAM:  " << ram << " MB peak\nResults: " << resultsFile << "\n";

    std::string historyFile = folder + "/run_history.csv";
    bool newFile = !std::filesystem::exists(historyFile);
    std::ofstream history(historyFile, std::ios::app);
    if (newFile) history << "date,test_file,total,passed,failed,time_ms,cpu_ms,peak_ram_mb\n";
    history << std::fixed << std::setprecision(2) << stamp("%Y-%m-%d %H:%M:%S") << "," << testFile
            << "," << total << "," << passed << "," << total - passed << "," << wallMs << ","
            << cpu << "," << ram << "\n";

    return passed == total ? 0 : 1;
}

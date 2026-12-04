#include "PresetStore.hpp"

#include <fstream>
#include <iomanip>
#include <sstream>

#include "InputLimits.hpp"
#include "PlanForm.hpp"

const std::size_t maxTanks = 4;

static std::vector<std::string> split(const std::string& text, char separator) {
    std::vector<std::string> parts;
    std::stringstream stream(text);
    std::string part;
    while (std::getline(stream, part, separator)) parts.push_back(part);
    if (!text.empty() && text.back() == separator) parts.push_back("");
    return parts;
}

static std::string trim(const std::string& text) {
    std::size_t first = text.find_first_not_of(" \t");
    if (first == std::string::npos) return "";
    return text.substr(first, text.find_last_not_of(" \t") - first + 1);
}

static bool validName(const std::string& name) {
    return !name.empty() && name.find_first_of(",;:\"") == std::string::npos;
}

static std::string number(const std::string& text, const std::string& name, double min, double max,
                          double& value) {
    if (parseNumber(text, min, max, value)) return "";
    std::ostringstream out;
    out << name << " must be a number between " << min << " and " << max << ".";
    return out.str();
}

std::string addPreset(const PresetInput& input, std::vector<Aircraft>& presets) {
    std::string registration = trim(input.registration);
    std::string model = trim(input.model);
    if (!validName(registration)) return "Registration is required and cannot contain , ; : or \".";
    if (!validName(model)) return "Model is required and cannot contain , ; : or \".";
    for (const Aircraft& aircraft : presets) {
        if (aircraft.getRegistration() == registration) return "A preset called " + registration + " already exists.";
    }

    double cruise, burn, efficiency, weight;
    std::string error = number(input.cruiseSpeed, "Cruise speed", 0, 1000, cruise);
    if (error.empty()) error = number(input.burnRate, "Burn rate", 1, 100000, burn);
    if (error.empty()) error = number(input.efficiency, "Efficiency", 0.5, 1.5, efficiency);
    if (error.empty()) error = number(input.maxWeight, "Max weight", 1, 1000000, weight);
    if (!error.empty()) return error;
    if (cruise <= limits::maxWindSpeed) {
        std::ostringstream out;
        out << "Cruise speed must be above the maximum wind speed (" << limits::maxWindSpeed << " kt).";
        return out.str();
    }

    std::vector<FuelTank> tanks;
    for (std::size_t i = 0; i < input.tankNames.size() && i < input.tankCapacities.size(); i++) {
        std::string name = trim(input.tankNames[i]);
        std::string capacityText = trim(input.tankCapacities[i]);
        if (name.empty() && capacityText.empty()) continue;
        if (!validName(name)) return "Tank " + std::to_string(i + 1) + " needs a name without , ; : or \".";
        for (const FuelTank& tank : tanks) {
            if (tank.getId() == name) return "Tank names must be different.";
        }
        double capacity;
        error = number(capacityText, "Capacity of " + name, 1, 100000, capacity);
        if (!error.empty()) return error;
        tanks.push_back(FuelTank(name, capacity));
    }
    if (tanks.empty()) return "A preset needs at least one tank.";
    if (tanks.size() > maxTanks) return "A preset can have at most 4 tanks.";

    presets.push_back(Aircraft(registration, model, cruise, burn, efficiency, weight, input.canRefuel, FuelSystem(tanks)));
    return "";
}

std::string deletePreset(std::vector<Aircraft>& presets, std::size_t index) {
    if (index >= presets.size()) return "Select a preset to delete.";
    if (presets.size() == 1) return "At least one preset must remain.";
    presets.erase(presets.begin() + static_cast<long>(index));
    return "";
}

std::string savePresets(const std::string& path, const std::vector<Aircraft>& presets) {
    std::ofstream file(path);
    if (!file) return "Could not save presets to " + path + ".";
    file << std::setprecision(10) << "registration,model,cruise_speed,burn_rate,efficiency,max_weight,refuel,tanks\n";
    for (const Aircraft& aircraft : presets) {
        file << aircraft.getRegistration() << "," << aircraft.getModel() << "," << aircraft.getCruiseSpeed() << ","
             << aircraft.getBurnRate() << "," << aircraft.getEfficiency() << "," << aircraft.getMaxWeight() << ","
             << (aircraft.canRefuel() ? "yes" : "no") << ",";
        const std::vector<FuelTank>& tanks = aircraft.getFuelSystem().getTanks();
        for (std::size_t i = 0; i < tanks.size(); i++) {
            file << (i ? ";" : "") << tanks[i].getId() << ":" << tanks[i].getCapacity();
        }
        file << "\n";
    }
    return file ? "" : "Could not save presets to " + path + ".";
}

std::string loadPresets(const std::string& path, std::vector<Aircraft>& presets) {
    std::ifstream file(path);
    if (!file) return "missing";

    std::vector<Aircraft> loaded;
    std::string line;
    std::getline(file, line);
    int lineNumber = 1;
    while (std::getline(file, line)) {
        lineNumber++;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;

        std::vector<std::string> f = split(line, ',');
        PresetInput input;
        std::string error;
        if (f.size() != 8 || (f[6] != "yes" && f[6] != "no")) {
            error = "wrong format";
        } else {
            input = {f[0], f[1], f[2], f[3], f[4], f[5], f[6] == "yes", {}, {}};
            for (const std::string& tank : split(f[7], ';')) {
                std::vector<std::string> parts = split(tank, ':');
                input.tankNames.push_back(parts.size() == 2 ? parts[0] : "");
                input.tankCapacities.push_back(parts.size() == 2 ? parts[1] : "");
            }
            error = addPreset(input, loaded);
        }
        if (!error.empty()) return "Line " + std::to_string(lineNumber) + " of " + path + ": " + error;
    }
    if (loaded.empty()) return path + " contains no presets.";
    presets = loaded;
    return "";
}

#pragma once
#include <string>
#include <vector>

#include "Aircraft.hpp"

struct PresetInput {
    std::string registration, model, cruiseSpeed, burnRate, efficiency, maxWeight;
    bool canRefuel = false;
    std::vector<std::string> tankNames, tankCapacities;
};

std::string addPreset(const PresetInput& input, std::vector<Aircraft>& presets);
std::string deletePreset(std::vector<Aircraft>& presets, std::size_t index);
std::string savePresets(const std::string& path, const std::vector<Aircraft>& presets);
std::string loadPresets(const std::string& path, std::vector<Aircraft>& presets);

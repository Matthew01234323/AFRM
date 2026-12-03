#pragma once
#include <string>
#include <vector>

#include "Aircraft.hpp"

enum class Field { None, Preset, Distance, Heading, WindSpeed, WindDirection, Temperature, Tank };

struct PlanFormInput {
    std::size_t preset = 0;
    std::string distance, heading, windSpeed, windDirection, temperature;
    std::vector<std::string> tankFuel;
};

struct PlanFormResult {
    bool ok = false;
    std::string error;
    Field errorField = Field::None;
    std::size_t errorTank = 0;
    double headwind = 0, trip = 0, contingency = 0, reserve = 0, required = 0, onBoard = 0,
           maxRange = 0, missing = 0;
    bool valid = false;
};

bool parseNumber(const std::string& text, double min, double max, double& value);
PlanFormResult calculatePlan(const std::vector<Aircraft>& presets, const PlanFormInput& input);
std::string formatResult(const Aircraft& aircraft, const PlanFormResult& result);

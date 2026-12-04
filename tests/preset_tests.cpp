#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

#include "Fleet.hpp"
#include "PlanForm.hpp"
#include "PresetStore.hpp"
#include "TestSupport.hpp"

PresetInput validPreset() {
    PresetInput input;
    input.registration = "SIM-005";
    input.model = "Test freighter";
    input.cruiseSpeed = "300";
    input.burnRate = "1200";
    input.efficiency = "1.0";
    input.maxWeight = "40000";
    input.tankNames = {"LEFT", "RIGHT"};
    input.tankCapacities = {"3000", "3000"};
    return input;
}

bool refused(PresetInput input) {
    std::vector<Aircraft> presets = loadFleet();
    return !addPreset(input, presets).empty() && presets.size() == 4;
}

void testCreate(Checker& c) {
    std::vector<Aircraft> presets = loadFleet();
    std::string error = addPreset(validPreset(), presets);
    c.check(error.empty() && presets.size() == 5 && presets.back().getRegistration() == "SIM-005", "PT-01",
            "A valid new preset is added to the list", error);

    PlanFormInput plan;
    plan.preset = 4;
    plan.distance = "300";
    plan.heading = "90";
    plan.windSpeed = "0";
    plan.windDirection = "0";
    plan.temperature = "15";
    plan.tankFuel = {"1500", "1500"};
    PlanFormResult result = calculatePlan(presets, plan);
    c.check(result.ok && near(result.required, 1860.00), "PT-02",
            "The new preset plans a flight: 300 nm at 300 kt needs 1860.00 kg", show(result.required));
}

void testValidation(Checker& c) {
    PresetInput duplicate = validPreset();
    duplicate.registration = "SIM-002";
    c.check(refused(duplicate), "PT-03", "A registration that already exists is refused");

    PresetInput slow = validPreset(), fast = validPreset();
    slow.cruiseSpeed = "200";
    fast.cruiseSpeed = "200.1";
    std::vector<Aircraft> presets = loadFleet();
    c.check(refused(slow) && addPreset(fast, presets).empty(), "PT-04",
            "Cruise speed 200 kt refused, 200.1 kt accepted (must beat the maximum wind)");

    PresetInput noTanks = validPreset();
    noTanks.tankNames = {"", ""};
    noTanks.tankCapacities = {"", ""};
    c.check(refused(noTanks), "PT-05", "A preset with no tanks is refused");

    PresetInput sameNames = validPreset();
    sameNames.tankNames = {"MAIN", "MAIN"};
    c.check(refused(sameNames), "PT-06", "Two tanks with the same name are refused");

    bool allRefused = true;
    for (std::string PresetInput::*field : {&PresetInput::cruiseSpeed, &PresetInput::burnRate,
                                            &PresetInput::efficiency, &PresetInput::maxWeight}) {
        for (const char* text : {"", "abc", "nan", "inf", "-1", "0"}) {
            PresetInput input = validPreset();
            input.*field = text;
            allRefused = allRefused && refused(input);
        }
    }
    c.check(allRefused, "PT-07", "Blank, text, NaN, infinite, negative and zero values are refused");

    PresetInput badName = validPreset();
    badName.registration = "SIM,005";
    c.check(refused(badName), "PT-08", "A registration containing a comma is refused");
}

void testDelete(Checker& c) {
    std::vector<Aircraft> presets = loadFleet();
    std::string error = deletePreset(presets, 1);
    c.check(error.empty() && presets.size() == 3 && presets[1].getRegistration() == "SIM-003", "PT-09",
            "Deleting SIM-002 removes it from the list", error);

    std::vector<Aircraft> last = {presets.front()};
    c.check(!deletePreset(last, 0).empty() && last.size() == 1, "PT-10", "The last remaining preset cannot be deleted");
}

void testFile(Checker& c) {
    const std::string path = "preset_test.csv";
    std::vector<Aircraft> presets = loadFleet();
    addPreset(validPreset(), presets);
    std::vector<Aircraft> loaded;
    std::string saveError = savePresets(path, presets);
    std::string loadError = loadPresets(path, loaded);

    bool same = loaded.size() == presets.size();
    for (std::size_t i = 0; same && i < loaded.size(); i++) {
        same = loaded[i].getRegistration() == presets[i].getRegistration() &&
               loaded[i].getCruiseSpeed() == presets[i].getCruiseSpeed() &&
               loaded[i].getFuelSystem().getTanks().size() == presets[i].getFuelSystem().getTanks().size() &&
               loaded[i].canRefuel() == presets[i].canRefuel();
    }
    c.check(saveError.empty() && loadError.empty() && same, "PT-11",
            "Presets saved to a file load back exactly the same", saveError + loadError);

    std::ofstream damaged(path);
    damaged << "registration,model,cruise_speed,burn_rate,efficiency,max_weight,refuel,tanks\n"
            << "SIM-001,Narrow-body jet,450,2500,1,79000,no,MAIN:5000\n"
            << "SIM-009,Broken,abc,2500,1,79000,no,MAIN:5000\n";
    damaged.close();
    std::vector<Aircraft> untouched = loadFleet();
    std::string damagedError = loadPresets(path, untouched);
    c.check(!damagedError.empty() && untouched.size() == 4, "PT-12",
            "A damaged file is reported and no partial presets are loaded", damagedError);

    std::remove(path.c_str());
    c.check(loadPresets(path, untouched) == "missing", "PT-13", "A missing file is reported as missing");
}

int main() {
    std::cout << "AFRM stage 3 - preset tests\n\n";
    Checker c;
    testCreate(c);
    testValidation(c);
    testDelete(c);
    testFile(c);
    return c.summary();
}

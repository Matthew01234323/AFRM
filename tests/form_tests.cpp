#include <string>
#include <vector>

#include "Fleet.hpp"
#include "PlanForm.hpp"
#include "TestSupport.hpp"

const std::vector<Aircraft> presets = loadFleet();

PlanFormInput form(std::size_t preset, std::vector<std::string> fuel) {
    PlanFormInput input;
    input.preset = preset;
    input.distance = "275";
    input.heading = "90";
    input.windSpeed = "0";
    input.windDirection = "0";
    input.temperature = "15";
    input.tankFuel = fuel;
    return input;
}

PlanFormInput typical() { return form(1, {"1007.5"}); }

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

void testPresetSelection(Checker& c) {
    PlanFormResult none = calculatePlan(presets, form(4, {"1000"}));
    c.check(!none.ok && none.errorField == Field::Preset, "ST-01a", "A preset that does not exist is refused");
    c.check(calculatePlan(presets, typical()).ok, "ST-01b", "Selecting SIM-002 is accepted");
}

void testTankFields(Checker& c) {
    const std::vector<std::vector<std::string>> fuel = {{"1000", "1000", "1000"}, {"1000"},
                                                        {"1000", "1000", "1000", "1000"}, {"1000"}};
    for (std::size_t i = 0; i < presets.size(); i++) {
        std::string reg = presets[i].getRegistration();
        c.check(calculatePlan(presets, form(i, fuel[i])).ok, "ST-02" + std::string(1, 'a' + i),
                reg + " accepts fuel for its " + std::to_string(fuel[i].size()) + " tank(s)");
    }
    PlanFormResult missing = calculatePlan(presets, form(0, {"1000", "1000"}));
    c.check(!missing.ok && missing.errorField == Field::Tank, "ST-02e",
            "SIM-001 with only 2 of its 3 tanks filled in is refused");
}

void boundary(Checker& c, const std::string& id, const std::string& name, std::string PlanFormInput::*field,
              const std::string& below, const std::string& edge, const std::string& above) {
    PlanFormInput low = typical(), ok = typical(), high = typical();
    low.*field = below;
    ok.*field = edge;
    high.*field = above;
    bool pass = !calculatePlan(presets, low).ok && calculatePlan(presets, ok).ok &&
                !calculatePlan(presets, high).ok;
    c.check(pass, id, name + ": " + below + " refused, " + edge + " accepted, " + above + " refused");
}

void testBoundaries(Checker& c) {
    boundary(c, "ST-03a", "Distance", &PlanFormInput::distance, "0", "10800", "10800.1");
    boundary(c, "ST-03b", "Heading", &PlanFormInput::heading, "-0.1", "360", "360.1");
    boundary(c, "ST-03c", "Wind speed", &PlanFormInput::windSpeed, "-0.1", "200", "200.1");
    boundary(c, "ST-03d", "Temperature", &PlanFormInput::temperature, "-60.1", "50", "50.1");

    PlanFormInput full = typical(), over = typical();
    full.tankFuel = {"5000"};
    over.tankFuel = {"5000.1"};
    c.check(calculatePlan(presets, full).ok && !calculatePlan(presets, over).ok, "ST-03e",
            "Tank fuel: 5000 accepted, 5000.1 refused");
}

void testInvalidText(Checker& c) {
    const std::vector<std::string> junk = {"abc", "nan", "inf", "12abc", "1e9", "--5"};
    std::string::size_type failures = 0;
    std::string firstProblem;
    std::string PlanFormInput::*fields[] = {&PlanFormInput::distance, &PlanFormInput::heading,
                                            &PlanFormInput::windSpeed, &PlanFormInput::windDirection,
                                            &PlanFormInput::temperature};
    for (auto field : fields) {
        for (const std::string& text : junk) {
            PlanFormInput input = typical();
            input.*field = text;
            PlanFormResult result = calculatePlan(presets, input);
            if (result.ok || !contains(result.error, "must be a number")) {
                failures++;
                if (firstProblem.empty()) firstProblem = "'" + text + "' accepted";
            }
        }
    }
    for (const std::string& text : junk) {
        PlanFormInput input = typical();
        input.tankFuel = {text};
        if (calculatePlan(presets, input).ok) {
            failures++;
            if (firstProblem.empty()) firstProblem = "tank '" + text + "' accepted";
        }
    }
    c.check(failures == 0, "ST-04", "Text, NaN and infinite values are refused in every field with a message",
            firstProblem);
}

void testBlankFields(Checker& c) {
    PlanFormInput blank = typical();
    blank.heading = "";
    PlanFormResult result = calculatePlan(presets, blank);
    c.check(!result.ok && result.errorField == Field::Heading && contains(result.error, "Heading"), "ST-05",
            "A blank field is refused straight away and named in the message");
}

void testOutput(Checker& c) {
    std::string text = formatResult(presets[1], calculatePlan(presets, typical()));
    bool all = true;
    for (const char* label : {"Headwind:", "Trip fuel:", "Contingency:", "Final reserve:", "Required:",
                                     "On board:", "Max range:", "Flight plan: VALID"}) {
        all = all && contains(text, label);
    }
    c.check(all, "ST-06a", "A typical plan shows every fuel figure, the max range and VALID");

    std::string shortText = formatResult(presets[1], calculatePlan(presets, form(1, {"500"})));
    c.check(contains(shortText, "Not enough fuel - short by 507.50 kg") && contains(shortText, "NOT VALID"),
            "ST-06b", "SIM-002 with 500 kg shows it is 507.50 kg short and NOT VALID");

    PlanFormInput refuel = form(2, {"0", "0", "0", "0"});
    refuel.distance = "10800";
    std::string refuelText = formatResult(presets[2], calculatePlan(presets, refuel));
    c.check(contains(refuelText, "Mid-flight refuel needed") && contains(refuelText, "Flight plan: NOT VALID"),
            "ST-06c", "SIM-003 with empty tanks shows the refuel amount and NOT VALID");
}

int main() {
    std::cout << "AFRM stage 3 - system tests (GUI form)\n\n";
    Checker c;
    testPresetSelection(c);
    testTankFields(c);
    testBoundaries(c);
    testInvalidText(c);
    testBlankFields(c);
    testOutput(c);
    return c.summary();
}

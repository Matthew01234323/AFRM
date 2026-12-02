#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using Row = std::map<std::string, std::string>;

std::vector<std::string> split(const std::string& text, const std::string& separator) {
    std::vector<std::string> parts;
    std::size_t start = 0, end;
    while ((end = text.find(separator, start)) != std::string::npos) {
        parts.push_back(text.substr(start, end - start));
        start = end + separator.size();
    }
    parts.push_back(text.substr(start));
    return parts;
}

std::vector<Row> readCsv(const std::string& path) {
    std::vector<Row> rows;
    std::ifstream file(path);
    std::string line;
    if (!std::getline(file, line)) return rows;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    std::vector<std::string> header = split(line, ",");
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        std::vector<std::string> values = split(line, ",");
        Row row;
        for (std::size_t i = 0; i < header.size() && i < values.size(); i++) row[header[i]] = values[i];
        rows.push_back(row);
    }
    return rows;
}

std::string latest(const std::string& folder, const std::string& prefix) {
    std::string found;
    for (const auto& entry : fs::directory_iterator(folder)) {
        std::string name = entry.path().filename().string();
        if (name.rfind(prefix, 0) == 0 && entry.path().string() > found) found = entry.path().string();
    }
    return found;
}

std::string barChart(const std::string& title, const std::string& xLabel,
                     const std::map<std::string, int>& counts) {
    std::string labels, values;
    int highest = 1;
    for (const auto& [label, count] : counts) {
        labels += (labels.empty() ? "\"" : ", \"") + label + "\"";
        values += (values.empty() ? "" : ", ") + std::to_string(count);
        highest = std::max(highest, count);
    }
    return "```mermaid\nxychart-beta\n    title \"" + title + "\"\n    x-axis \"" + xLabel +
           "\" [" + labels + "]\n    y-axis \"Failed tests\" 0 --> " +
           std::to_string(highest + highest / 10 + 1) + "\n    bar [" + values + "]\n```\n";
}

int main(int argc, char* argv[]) {
    std::string folder = argc > 1 ? argv[1] : "results";
    const std::vector<std::string> sets = {"test_flights", "generated_flights", "acceptance_flights"};

    std::map<std::string, int> byCause = {{"P1", 0}, {"P2", 0}, {"P3", 0}, {"P4", 0}, {"P5", 0}, {"P6", 0}}, byAircraft = {{"SIM-001", 0}, {"SIM-002", 0}, {"SIM-003", 0}, {"SIM-004", 0}};
    int total = 0, failed = 0;

    for (const std::string& set : sets) {
        std::string resultsFile = latest(folder, set + "_results_");
        if (resultsFile.empty()) continue;

        std::map<std::string, std::string> aircraftById;
        for (const Row& r : readCsv("data/" + set + ".csv")) aircraftById[r.at("id")] = r.at("aircraft");

        for (const Row& r : readCsv(resultsFile)) {
            total++;
            if (r.at("result") != "FAIL") continue;
            failed++;
            std::string aircraft = aircraftById[r.at("id")];
            if (aircraft.size() == 1 && aircraft >= "1" && aircraft <= "4") byAircraft["SIM-00" + aircraft]++;
            for (const std::string& note : split(r.at("notes"), " | ")) {
                std::string cause = note.rfind("P", 0) == 0 ? note.substr(0, 2) : note;
                byCause[cause]++;
            }
        }
    }

    if (total == 0) {
        std::cerr << "No results found in " << folder << " - run the tests first.\n";
        return 1;
    }

    std::string summary = std::to_string(failed) + " of " + std::to_string(total) + " tests failed";
    std::ofstream out(folder + "/charts.md");
    out << "# AFRM test results\n\n" << summary << ".\n\n"
        << "## Figure X: Failed tests by cause\n\n"
        << barChart("Failed tests by cause (" + summary + ")", "Cause", byCause)
        << "\nP1 required fuel positive, P2 required = trip x 1.05 + reserve, P3 more distance needs "
           "more fuel, P4 headwind adds fuel, P5 heading +360 gives same result, P6 VALID only when "
           "fuel on board >= required.\n\n"
        << "## Figure Y: Failed tests by aircraft preset\n\n"
        << barChart("Failed tests by aircraft preset", "Aircraft preset", byAircraft);

    std::cout << summary << "\nCharts saved to " << folder << "/charts.md\n";
    return 0;
}

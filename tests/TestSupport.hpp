#pragma once
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#undef near
#undef far
#else
#include <sys/resource.h>
#endif

#include "Fleet.hpp"

struct Checker {
    int passed = 0, failed = 0;

    void check(bool ok, const std::string& id, const std::string& name,
               const std::string& detail = "") {
        ok ? passed++ : failed++;
        std::cout << (ok ? "  PASS  " : "  FAIL  ") << id << "  " << name;
        if (!ok && !detail.empty()) std::cout << "  (" << detail << ")";
        std::cout << "\n";
    }

    int summary() const {
        std::cout << "\n" << passed << " / " << passed + failed << " passed\n";
        return failed == 0 ? 0 : 1;
    }
};

inline bool near(double actual, double expected, double tolerance = 0.01) {
    return std::isfinite(actual) && std::fabs(actual - expected) <= tolerance;
}

inline std::string show(double value) { return std::to_string(value); }

inline Aircraft& preset(std::vector<Aircraft>& presets, const std::string& registration) {
    for (Aircraft& aircraft : presets) {
        if (aircraft.getRegistration() == registration) return aircraft;
    }
    throw std::runtime_error("preset not found: " + registration);
}

inline double cpuMs() {
#ifdef _WIN32
    FILETIME created, exited, kernel, user;
    GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user);
    return (kernel.dwLowDateTime + user.dwLowDateTime +
            4294967296.0 * (kernel.dwHighDateTime + user.dwHighDateTime)) / 10000.0;
#else
    rusage usage{};
    getrusage(RUSAGE_SELF, &usage);
    return (usage.ru_utime.tv_sec + usage.ru_stime.tv_sec) * 1000.0 +
           (usage.ru_utime.tv_usec + usage.ru_stime.tv_usec) / 1000.0;
#endif
}

inline double peakRamMb() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS counters;
    GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters));
    return counters.PeakWorkingSetSize / 1048576.0;
#else
    rusage usage{};
    getrusage(RUSAGE_SELF, &usage);
    return usage.ru_maxrss / 1024.0;
#endif
}

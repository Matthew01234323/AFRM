#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct Point {
    double flights, cpuMs;
};

std::vector<Point> readHistory(const std::string& path) {
    std::vector<Point> points;
    std::ifstream file(path);
    std::string line;
    std::getline(file, line);
    while (std::getline(file, line)) {
        std::vector<std::string> f;
        std::stringstream stream(line);
        std::string part;
        while (std::getline(stream, part, ',')) f.push_back(part);
        if (f.size() >= 7 && f[1].find("scale_") != std::string::npos) {
            points.push_back({std::stod(f[2]), std::stod(f[6])});
        }
    }
    return points;
}

std::string fmt(double value, int decimals) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(decimals) << value;
    return out.str();
}

double niceStep(double range) {
    double raw = range / 5, magnitude = std::pow(10, std::floor(std::log10(raw)));
    for (double m : {1.0, 2.0, 2.5, 5.0, 10.0}) {
        if (m * magnitude >= raw) return m * magnitude;
    }
    return 10 * magnitude;
}

int main(int argc, char* argv[]) {
    std::string folder = argc > 1 ? argv[1] : "results";
    std::vector<Point> points = readHistory(folder + "/run_history.csv");
    if (points.size() < 2) {
        std::cerr << "Need at least 2 scale runs in " << folder << "/run_history.csv - run scale_test.bat first.\n";
        return 1;
    }

    double n = points.size(), sx = 0, sy = 0, sxy = 0, sxx = 0;
    for (const Point& p : points) {
        sx += p.flights;
        sy += p.cpuMs;
        sxy += p.flights * p.cpuMs;
        sxx += p.flights * p.flights;
    }
    double slope = (n * sxy - sx * sy) / (n * sxx - sx * sx);
    double intercept = (sy - slope * sx) / n;
    double ssTotal = 0, ssResidual = 0;
    for (const Point& p : points) {
        ssTotal += std::pow(p.cpuMs - sy / n, 2);
        ssResidual += std::pow(p.cpuMs - (intercept + slope * p.flights), 2);
    }
    double rSquared = ssTotal > 0 ? 1 - ssResidual / ssTotal : 1;

    double maxX = 0, maxY = 0;
    for (const Point& p : points) {
        maxX = std::max(maxX, p.flights);
        maxY = std::max(maxY, p.cpuMs);
    }
    double stepX = niceStep(maxX), stepY = niceStep(maxY);
    maxX = std::ceil(maxX / stepX) * stepX;
    maxY = std::ceil(maxY / stepY) * stepY;

    const double width = 800, height = 500, left = 90, right = 30, top = 60, bottom = 70;
    auto px = [&](double x) { return left + x / maxX * (width - left - right); };
    auto py = [&](double y) { return height - bottom - y / maxY * (height - top - bottom); };

    std::ofstream svg(folder + "/cpu_scatter.svg");
    svg << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << width << "\" height=\"" << height
        << "\" font-family=\"Arial\" font-size=\"13\">\n"
        << "<rect width=\"100%\" height=\"100%\" fill=\"white\"/>\n"
        << "<text x=\"" << width / 2 << "\" y=\"30\" text-anchor=\"middle\" font-size=\"17\" font-weight=\"bold\">"
        << "CPU time against number of flights tested</text>\n";

    for (double x = 0; x <= maxX + 1e-9; x += stepX) {
        svg << "<line x1=\"" << px(x) << "\" y1=\"" << py(0) << "\" x2=\"" << px(x) << "\" y2=\"" << py(maxY)
            << "\" stroke=\"#e5e5e5\"/>\n<text x=\"" << px(x) << "\" y=\"" << py(0) + 20
            << "\" text-anchor=\"middle\">" << fmt(x, 0) << "</text>\n";
    }
    for (double y = 0; y <= maxY + 1e-9; y += stepY) {
        svg << "<line x1=\"" << px(0) << "\" y1=\"" << py(y) << "\" x2=\"" << px(maxX) << "\" y2=\"" << py(y)
            << "\" stroke=\"#e5e5e5\"/>\n<text x=\"" << px(0) - 10 << "\" y=\"" << py(y) + 4
            << "\" text-anchor=\"end\">" << fmt(y, 0) << "</text>\n";
    }
    svg << "<line x1=\"" << px(0) << "\" y1=\"" << py(0) << "\" x2=\"" << px(maxX) << "\" y2=\"" << py(0)
        << "\" stroke=\"black\"/>\n<line x1=\"" << px(0) << "\" y1=\"" << py(0) << "\" x2=\"" << px(0)
        << "\" y2=\"" << py(maxY) << "\" stroke=\"black\"/>\n"
        << "<text x=\"" << (left + width - right) / 2 << "\" y=\"" << height - 20
        << "\" text-anchor=\"middle\">Number of flights tested</text>\n"
        << "<text transform=\"translate(25," << (top + height - bottom) / 2
        << ") rotate(-90)\" text-anchor=\"middle\">CPU time (ms)</text>\n";

    double lineEnd = std::min(maxX, (maxY - intercept) / slope);
    svg << "<line x1=\"" << px(0) << "\" y1=\"" << py(std::max(0.0, intercept)) << "\" x2=\"" << px(lineEnd)
        << "\" y2=\"" << py(intercept + slope * lineEnd) << "\" stroke=\"#d9534f\" stroke-width=\"2\" stroke-dasharray=\"6 4\"/>\n";
    for (const Point& p : points) {
        svg << "<circle cx=\"" << px(p.flights) << "\" cy=\"" << py(p.cpuMs)
            << "\" r=\"5\" fill=\"#2b6cb0\" fill-opacity=\"0.8\"/>\n";
    }

    double perThousand = slope * 1000;
    svg << "<rect x=\"" << left + 15 << "\" y=\"" << top << "\" width=\"330\" height=\"62\" fill=\"white\" stroke=\"#cccccc\"/>\n"
        << "<circle cx=\"" << left + 30 << "\" cy=\"" << top + 18 << "\" r=\"5\" fill=\"#2b6cb0\"/>\n"
        << "<text x=\"" << left + 42 << "\" y=\"" << top + 22 << "\">Test run (" << points.size() << " runs)</text>\n"
        << "<line x1=\"" << left + 22 << "\" y1=\"" << top + 42 << "\" x2=\"" << left + 38 << "\" y2=\"" << top + 42
        << "\" stroke=\"#d9534f\" stroke-width=\"2\" stroke-dasharray=\"6 4\"/>\n"
        << "<text x=\"" << left + 42 << "\" y=\"" << top + 46 << "\">Best fit: " << fmt(perThousand, 2)
        << " ms per 1,000 flights (R² = " << fmt(rSquared, 4) << ")</text>\n</svg>\n";

    std::cout << "Best fit: CPU time = " << fmt(slope, 6) << " x flights + " << fmt(intercept, 2) << " ms\n"
              << "That is " << fmt(perThousand, 2) << " ms per 1,000 flights, R squared = " << fmt(rSquared, 4) << "\n"
              << "Chart saved to " << folder << "/cpu_scatter.svg\n";
    return 0;
}

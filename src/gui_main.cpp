#include <windows.h>

#include <sstream>
#include <string>
#include <vector>

#include "Fleet.hpp"
#include "InputLimits.hpp"
#include "PlanForm.hpp"

enum ControlId { PresetBox = 100, DistanceBox, HeadingBox, WindSpeedBox, WindDirectionBox, TemperatureBox, ResultsBox, TankBox = 200, TankLabel = 300 };

const int maxTanks = 4;
const int labelX = 20, boxX = 230, boxWidth = 140, rowHeight = 30;

std::vector<Aircraft> presets;
HWND window, presetBox, resultsBox;
HWND fieldBoxes[5];
HWND tankBoxes[maxTanks], tankLabels[maxTanks];
HFONT font, monoFont;

std::string limitText(double min, double max, const std::string& unit) {
    std::ostringstream out;
    out << " (" << min << " - " << max << " " << unit << ")";
    return out.str();
}

HWND addControl(const char* type, const std::string& text, DWORD style, int x, int y, int w, int h, int id) {
    HWND control = CreateWindowExA(0, type, text.c_str(), WS_CHILD | WS_VISIBLE | style, x, y, w, h,
                                   window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
    SendMessageA(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    return control;
}

HWND addBox(int y, int id) {
    HWND box = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                               boxX, y, boxWidth, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
    SendMessageA(box, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    return box;
}

std::string textOf(HWND control) {
    char buffer[64] = {};
    GetWindowTextA(control, buffer, sizeof(buffer));
    return buffer;
}

void showTanks() {
    int index = static_cast<int>(SendMessageA(presetBox, CB_GETCURSEL, 0, 0));
    const std::vector<FuelTank>& tanks = presets[static_cast<std::size_t>(index)].getFuelSystem().getTanks();
    for (int i = 0; i < maxTanks; i++) {
        bool used = i < static_cast<int>(tanks.size());
        if (used) {
            const FuelTank& tank = tanks[static_cast<std::size_t>(i)];
            SetWindowTextA(tankLabels[i], ("Fuel in " + tank.getId() + limitText(0, tank.getCapacity(), "kg")).c_str());
        }
        SetWindowTextA(tankBoxes[i], "");
        ShowWindow(tankLabels[i], used ? SW_SHOW : SW_HIDE);
        ShowWindow(tankBoxes[i], used ? SW_SHOW : SW_HIDE);
    }
    SetWindowTextA(resultsBox, "");
}

void calculate() {
    PlanFormInput input;
    input.preset = static_cast<std::size_t>(SendMessageA(presetBox, CB_GETCURSEL, 0, 0));
    input.distance = textOf(fieldBoxes[0]);
    input.heading = textOf(fieldBoxes[1]);
    input.windSpeed = textOf(fieldBoxes[2]);
    input.windDirection = textOf(fieldBoxes[3]);
    input.temperature = textOf(fieldBoxes[4]);
    std::size_t tankCount = presets[input.preset].getFuelSystem().getTanks().size();
    for (std::size_t i = 0; i < tankCount; i++) input.tankFuel.push_back(textOf(tankBoxes[i]));

    PlanFormResult result = calculatePlan(presets, input);
    SetWindowTextA(resultsBox, formatResult(presets[input.preset], result).c_str());

    HWND badBox = nullptr;
    switch (result.errorField) {
        case Field::Distance: badBox = fieldBoxes[0]; break;
        case Field::Heading: badBox = fieldBoxes[1]; break;
        case Field::WindSpeed: badBox = fieldBoxes[2]; break;
        case Field::WindDirection: badBox = fieldBoxes[3]; break;
        case Field::Temperature: badBox = fieldBoxes[4]; break;
        case Field::Tank: badBox = tankBoxes[result.errorTank]; break;
        default: break;
    }
    if (badBox) {
        SetFocus(badBox);
        SendMessageA(badBox, EM_SETSEL, 0, -1);
    }
}

void buildForm() {
    int y = 20;
    addControl("STATIC", "Aircraft preset", 0, labelX, y + 3, 200, 20, -1);
    presetBox = addControl("COMBOBOX", "", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, boxX, y, 260, 200, PresetBox);
    for (const Aircraft& aircraft : presets) {
        SendMessageA(presetBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>((aircraft.getRegistration() + "  " + aircraft.getModel()).c_str()));
    }
    SendMessageA(presetBox, CB_SETCURSEL, 0, 0);

    const std::string labels[5] = {
        "Distance" + limitText(limits::minDistance, limits::maxDistance, "nm"),
        "Heading" + limitText(limits::minHeading, limits::maxHeading, "deg"),
        "Wind speed" + limitText(limits::minWindSpeed, limits::maxWindSpeed, "kt"),
        "Wind from" + limitText(limits::minWindDirection, limits::maxWindDirection, "deg"),
        "Temperature" + limitText(limits::minTemperature, limits::maxTemperature, "C"),
    };
    for (int i = 0; i < 5; i++) {
        y += rowHeight;
        addControl("STATIC", labels[i], 0, labelX, y + 3, 205, 20, -1);
        fieldBoxes[i] = addBox(y, DistanceBox + i);
    }
    for (int i = 0; i < maxTanks; i++) {
        y += rowHeight;
        tankLabels[i] = addControl("STATIC", "", 0, labelX, y + 3, 205, 20, TankLabel + i);
        tankBoxes[i] = addBox(y, TankBox + i);
    }

    y += rowHeight + 10;
    addControl("BUTTON", "Calculate", WS_TABSTOP | BS_DEFPUSHBUTTON, boxX, y, 120, 30, IDOK);

    y += 45;
    resultsBox = addControl("EDIT", "", WS_BORDER | ES_MULTILINE | ES_READONLY | WS_VSCROLL, labelX, y, 470, 230, ResultsBox);
    SendMessageA(resultsBox, WM_SETFONT, reinterpret_cast<WPARAM>(monoFont), TRUE);

    showTanks();
    SetFocus(fieldBoxes[0]);
}

LRESULT CALLBACK onMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_COMMAND:
            if (LOWORD(wParam) == IDOK) calculate();
            if (LOWORD(wParam) == PresetBox && HIWORD(wParam) == CBN_SELCHANGE) showTanks();
            return 0;
        case WM_CTLCOLORSTATIC:
            SetBkMode(reinterpret_cast<HDC>(wParam), TRANSPARENT);
            return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_WINDOW));
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hwnd, message, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show) {
    presets = loadFleet();
    font = CreateFontA(-15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
    monoFont = CreateFontA(-15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Consolas");

    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = onMessage;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClass.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    windowClass.lpszClassName = "AFRM";
    RegisterClassA(&windowClass);

    window = CreateWindowExA(0, "AFRM", "AFRM - Aircraft Fuel and Range Management (simulated data, not for operational use)",
                             WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, CW_USEDEFAULT, CW_USEDEFAULT,
                             530, 720, nullptr, nullptr, instance, nullptr);
    buildForm();
    ShowWindow(window, show);

    MSG message;
    while (GetMessageA(&message, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageA(window, &message)) {
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
    }
    return 0;
}

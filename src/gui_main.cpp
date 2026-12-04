#include <windows.h>

#include <sstream>
#include <string>
#include <vector>

#include "Fleet.hpp"
#include "InputLimits.hpp"
#include "PlanForm.hpp"
#include "PresetStore.hpp"

enum ControlId { PresetBox = 100, NewPresetButton, DeletePresetButton, ResultsBox, RefuelBox };

const int maxTanks = 4;
const int labelX = 20, labelWidth = 255, boxX = 280, boxWidth = 140, rowHeight = 30;

std::vector<Aircraft> presets;
std::string presetPath;
HINSTANCE appInstance;
HWND window, presetBox, resultsBox, presetWindow;
HWND fieldBoxes[5];
HWND tankBoxes[maxTanks], tankLabels[maxTanks];
HWND newFields[6], newTankNames[maxTanks], newTankCapacities[maxTanks], refuelBox;
HFONT font, monoFont;

std::string limitText(double min, double max, const std::string& unit) {
    std::ostringstream out;
    out << " (" << min << " - " << max << " " << unit << ")";
    return out.str();
}

HWND addControl(HWND parent, const char* type, const std::string& text, DWORD style, int x, int y, int w, int h,
                int id) {
    HWND control = CreateWindowExA(0, type, text.c_str(), WS_CHILD | WS_VISIBLE | style, x, y, w, h, parent,
                                   reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
    SendMessageA(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    return control;
}

HWND addBox(HWND parent, int x, int y, int w) {
    HWND box = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                               x, y, w, 24, parent, nullptr, nullptr, nullptr);
    SendMessageA(box, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    return box;
}

std::string textOf(HWND control) {
    char buffer[128] = {};
    GetWindowTextA(control, buffer, sizeof(buffer));
    return buffer;
}

std::size_t selectedPreset() {
    return static_cast<std::size_t>(SendMessageA(presetBox, CB_GETCURSEL, 0, 0));
}

void showTanks() {
    const std::vector<FuelTank>& tanks = presets[selectedPreset()].getFuelSystem().getTanks();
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

void listPresets(std::size_t select) {
    SendMessageA(presetBox, CB_RESETCONTENT, 0, 0);
    for (const Aircraft& aircraft : presets) {
        std::string name = aircraft.getRegistration() + "  " + aircraft.getModel();
        SendMessageA(presetBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(name.c_str()));
    }
    SendMessageA(presetBox, CB_SETCURSEL, static_cast<WPARAM>(select), 0);
    showTanks();
}

bool save() {
    std::string error = savePresets(presetPath, presets);
    if (!error.empty()) MessageBoxA(window, error.c_str(), "AFRM", MB_ICONERROR);
    return error.empty();
}

void calculate() {
    PlanFormInput input;
    input.preset = selectedPreset();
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

void deleteSelected() {
    std::size_t index = selectedPreset();
    std::string question = "Delete preset " + presets[index].getRegistration() + "? This cannot be undone.";
    if (MessageBoxA(window, question.c_str(), "AFRM", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    std::string error = deletePreset(presets, index);
    if (!error.empty()) {
        MessageBoxA(window, error.c_str(), "AFRM", MB_ICONWARNING);
        return;
    }
    save();
    listPresets(0);
}

void closePresetWindow() {
    EnableWindow(window, TRUE);
    DestroyWindow(presetWindow);
    presetWindow = nullptr;
    SetForegroundWindow(window);
}

void createFromForm() {
    PresetInput input;
    input.registration = textOf(newFields[0]);
    input.model = textOf(newFields[1]);
    input.cruiseSpeed = textOf(newFields[2]);
    input.burnRate = textOf(newFields[3]);
    input.efficiency = textOf(newFields[4]);
    input.maxWeight = textOf(newFields[5]);
    input.canRefuel = SendMessageA(refuelBox, BM_GETCHECK, 0, 0) == BST_CHECKED;
    for (int i = 0; i < maxTanks; i++) {
        input.tankNames.push_back(textOf(newTankNames[i]));
        input.tankCapacities.push_back(textOf(newTankCapacities[i]));
    }
    std::string error = addPreset(input, presets);
    if (!error.empty()) {
        MessageBoxA(presetWindow, error.c_str(), "AFRM", MB_ICONWARNING);
        return;
    }
    save();
    closePresetWindow();
    listPresets(presets.size() - 1);
}

LRESULT CALLBACK onPresetMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_COMMAND:
            if (LOWORD(wParam) == IDOK) createFromForm();
            if (LOWORD(wParam) == IDCANCEL) closePresetWindow();
            return 0;
        case WM_CTLCOLORSTATIC:
            SetBkMode(reinterpret_cast<HDC>(wParam), TRANSPARENT);
            return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_WINDOW));
        case WM_CLOSE:
            closePresetWindow();
            return 0;
    }
    return DefWindowProcA(hwnd, message, wParam, lParam);
}

void openPresetWindow() {
    presetWindow = CreateWindowExA(0, "AFRMPreset", "New aircraft preset", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
                                   CW_USEDEFAULT, CW_USEDEFAULT, 470, 520, window, nullptr, appInstance, nullptr);
    std::ostringstream cruise;
    cruise << "Cruise speed (above " << limits::maxWindSpeed << " kt)";
    const std::string labels[6] = {"Registration", "Model", cruise.str(), "Burn rate (kg/h)",
                                   "Efficiency (0.5 - 1.5)", "Max weight (kg)"};
    int y = 20;
    for (int i = 0; i < 6; i++) {
        addControl(presetWindow, "STATIC", labels[i], 0, 20, y + 3, 220, 20, -1);
        newFields[i] = addBox(presetWindow, 245, y, 190);
        y += rowHeight;
    }
    refuelBox = addControl(presetWindow, "BUTTON", "Can refuel mid-flight", WS_TABSTOP | BS_AUTOCHECKBOX, 245, y, 190,
                           24, RefuelBox);
    y += rowHeight + 10;
    addControl(presetWindow, "STATIC", "Tank name", 0, 20, y, 150, 20, -1);
    addControl(presetWindow, "STATIC", "Capacity (kg)", 0, 245, y, 150, 20, -1);
    y += 24;
    for (int i = 0; i < maxTanks; i++) {
        newTankNames[i] = addBox(presetWindow, 20, y, 200);
        newTankCapacities[i] = addBox(presetWindow, 245, y, 190);
        y += rowHeight;
    }
    y += 10;
    addControl(presetWindow, "BUTTON", "Create preset", WS_TABSTOP | BS_DEFPUSHBUTTON, 245, y, 120, 30, IDOK);
    addControl(presetWindow, "BUTTON", "Cancel", WS_TABSTOP, 375, y, 60, 30, IDCANCEL);

    EnableWindow(window, FALSE);
    ShowWindow(presetWindow, SW_SHOW);
    SetFocus(newFields[0]);
}

void buildForm() {
    int y = 20;
    addControl(window, "STATIC", "Aircraft preset", 0, labelX, y + 3, labelWidth, 20, -1);
    presetBox = addControl(window, "COMBOBOX", "", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, boxX, y, 260, 200,
                           PresetBox);
    y += rowHeight + 2;
    addControl(window, "BUTTON", "New preset...", WS_TABSTOP, boxX, y, 125, 28, NewPresetButton);
    addControl(window, "BUTTON", "Delete preset", WS_TABSTOP, boxX + 135, y, 125, 28, DeletePresetButton);

    const std::string labels[5] = {
        "Distance" + limitText(limits::minDistance, limits::maxDistance, "nm"),
        "Heading" + limitText(limits::minHeading, limits::maxHeading, "deg"),
        "Wind speed" + limitText(limits::minWindSpeed, limits::maxWindSpeed, "kt"),
        "Wind from" + limitText(limits::minWindDirection, limits::maxWindDirection, "deg"),
        "Temperature" + limitText(limits::minTemperature, limits::maxTemperature, "C"),
    };
    y += 8;
    for (int i = 0; i < 5; i++) {
        y += rowHeight;
        addControl(window, "STATIC", labels[i], 0, labelX, y + 3, labelWidth, 20, -1);
        fieldBoxes[i] = addBox(window, boxX, y, boxWidth);
    }
    for (int i = 0; i < maxTanks; i++) {
        y += rowHeight;
        tankLabels[i] = addControl(window, "STATIC", "", 0, labelX, y + 3, labelWidth, 20, -1);
        tankBoxes[i] = addBox(window, boxX, y, boxWidth);
    }

    y += rowHeight + 10;
    addControl(window, "BUTTON", "Calculate", WS_TABSTOP | BS_DEFPUSHBUTTON, boxX, y, 120, 30, IDOK);

    y += 45;
    resultsBox = addControl(window, "EDIT", "", WS_BORDER | ES_MULTILINE | ES_READONLY | WS_VSCROLL, labelX, y, 520,
                            230, ResultsBox);
    SendMessageA(resultsBox, WM_SETFONT, reinterpret_cast<WPARAM>(monoFont), TRUE);

    listPresets(0);
    SetFocus(fieldBoxes[0]);
}

LRESULT CALLBACK onMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_COMMAND:
            if (LOWORD(wParam) == IDOK) calculate();
            if (LOWORD(wParam) == NewPresetButton) openPresetWindow();
            if (LOWORD(wParam) == DeletePresetButton) deleteSelected();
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

void loadPresetFile() {
    char exePath[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, exePath, MAX_PATH);
    presetPath = exePath;
    presetPath = presetPath.substr(0, presetPath.find_last_of("\\/") + 1) + "presets.csv";

    std::string error = loadPresets(presetPath, presets);
    if (error.empty()) return;
    presets = loadFleet();
    if (error == "missing") {
        savePresets(presetPath, presets);
        return;
    }
    std::string message = "The presets file could not be read, so the built-in presets have been loaded instead.\n\n" +
                          error + "\n\nCreating or deleting a preset will replace the file.";
    MessageBoxA(nullptr, message.c_str(), "AFRM", MB_ICONWARNING);
}

void registerClass(const char* name, WNDPROC handler) {
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = handler;
    windowClass.hInstance = appInstance;
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClass.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    windowClass.lpszClassName = name;
    RegisterClassA(&windowClass);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show) {
    appInstance = instance;
    loadPresetFile();
    font = CreateFontA(-15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
    monoFont = CreateFontA(-15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Consolas");

    registerClass("AFRM", onMessage);
    registerClass("AFRMPreset", onPresetMessage);

    window = CreateWindowExA(0, "AFRM", "AFRM - Aircraft Fuel and Range Management (simulated data, not for operational use)",
                             WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, CW_USEDEFAULT, CW_USEDEFAULT,
                             580, 760, nullptr, nullptr, instance, nullptr);
    buildForm();
    ShowWindow(window, show);

    MSG message;
    while (GetMessageA(&message, nullptr, 0, 0) > 0) {
        HWND active = GetActiveWindow();
        if (!active || !IsDialogMessageA(active, &message)) {
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
    }
    return 0;
}

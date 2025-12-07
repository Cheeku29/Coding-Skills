#include <windows.h>
#include <string>
#include <queue>
#include <fstream>
#include <sstream>
#include <vector>

// -----------------------------
// Definitions & Control IDs
// -----------------------------

#define MAX_QUEUE_SIZE       5

#define IDC_FLIGHT_EDIT      101
#define IDC_AIRLINE_EDIT     102

#define IDC_ADD_BUTTON       201
#define IDC_TAKEOFF_BUTTON   202
#define IDC_REFRESH_BUTTON   203
#define IDC_FRONT_BUTTON     204
#define IDC_ISEMPTY_BUTTON   205
#define IDC_ISFULL_BUTTON    206
#define IDC_SIZE_BUTTON      207
#define IDC_EXIT_BUTTON      208

#define IDC_LISTBOX          301

// -----------------------------
// Global variables
// -----------------------------

HINSTANCE ghInst = NULL;
HWND hFlightEdit = NULL;
HWND hAirlineEdit = NULL;
HWND hListBox = NULL;

// -----------------------------
// Plane structure
// -----------------------------

struct Plane {
    std::string flightNo;
    std::string airline;

    Plane() {}
    Plane(const std::string &f, const std::string &a)
        : flightNo(f), airline(a) {}
};

// -----------------------------
// Helper: trim string
// -----------------------------

std::string trim(const std::string &s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";

    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

// -----------------------------
// RunwayQueue class
// -----------------------------

class RunwayQueue {
    std::queue<Plane> q;

public:
    RunwayQueue() {
        loadFromFile();
    }

    void loadFromFile() {
        // Clear current queue
        while (!q.empty()) q.pop();

        std::ifstream fin("runway.txt");
        if (!fin.is_open()) return;

        std::string line;
        while (std::getline(fin, line)) {
            if (line.empty()) continue;

            size_t pos = line.find(" - ");
            if (pos == std::string::npos) continue;

            std::string flight  = line.substr(0, pos);
            std::string airline = line.substr(pos + 3);

            if (q.size() < MAX_QUEUE_SIZE) {
                q.push(Plane(flight, airline));
            }
        }
    }

    void saveToFile() const {
        std::ofstream fout("runway.txt", std::ios::trunc);
        if (!fout.is_open()) return;

        std::queue<Plane> temp = q;
        while (!temp.empty()) {
            Plane p = temp.front();
            temp.pop();
            fout << p.flightNo << " - " << p.airline << "\n";
        }
    }

    bool isEmpty() const {
        return q.empty();
    }

    bool isFull() const {
        return q.size() >= MAX_QUEUE_SIZE;
    }

    int size() const {
        return static_cast<int>(q.size());
    }

    bool pushPlane(const Plane &p) {
        if (isFull()) return false;
        q.push(p);
        saveToFile();
        return true;
    }

    bool popPlane(Plane &outPlane) {
        if (isEmpty()) return false;
        outPlane = q.front();
        q.pop();
        saveToFile();
        return true;
    }

    bool peekFront(Plane &outPlane) const {
        if (isEmpty()) return false;
        outPlane = q.front();
        return true;
    }

    std::vector<Plane> listAll() const {
        std::vector<Plane> result;
        std::queue<Plane> temp = q;
        while (!temp.empty()) {
            result.push_back(temp.front());
            temp.pop();
        }
        return result;
    }
};

// Global instance of the queue
RunwayQueue gRunwayQueue;

// -----------------------------
// Helper: show info message box
// -----------------------------

void ShowInfo(HWND hwnd, const std::string &title, const std::string &msg) {
    MessageBoxA(hwnd, msg.c_str(), title.c_str(),
                MB_OK | MB_ICONINFORMATION);
}

// -----------------------------
// Refresh ListBox display
// -----------------------------

void RefreshListBox(HWND hList, const RunwayQueue &rq) {
    SendMessageA(hList, LB_RESETCONTENT, 0, 0);

    std::vector<Plane> list = rq.listAll();

    if (list.empty()) {
        SendMessageA(hList, LB_ADDSTRING, 0,
                     (LPARAM)"<Queue is empty>");
        return;
    }

    for (size_t i = 0; i < list.size(); ++i) {
        // Decorative separator line
        std::string sep = "------------------------------";
        SendMessageA(hList, LB_ADDSTRING, 0, (LPARAM)sep.c_str());

        std::ostringstream oss;
        oss << "Flight: " << list[i].flightNo
            << " | Airline: " << list[i].airline;
        std::string entry = oss.str();

        SendMessageA(hList, LB_ADDSTRING, 0,
                     (LPARAM)entry.c_str());
    }
}

// -----------------------------
// Button Handlers
// -----------------------------

void OnAddPlane(HWND hwnd) {
    char bufFlight[128];
    char bufAirline[128];

    GetWindowTextA(hFlightEdit, bufFlight, sizeof(bufFlight));
    GetWindowTextA(hAirlineEdit, bufAirline, sizeof(bufAirline));

    std::string flight  = trim(bufFlight);
    std::string airline = trim(bufAirline);

    if (flight.empty() || airline.empty()) {
        ShowInfo(hwnd, "Error",
                 "Please enter BOTH Flight Number and Airline.");
        return;
    }

    if (gRunwayQueue.isFull()) {
        ShowInfo(hwnd, "Queue Status",
                 "Queue is FULL. Cannot add more planes.");
        return;
    }

    Plane p(flight, airline);
    if (!gRunwayQueue.pushPlane(p)) {
        ShowInfo(hwnd, "Error",
                 "Failed to add plane to queue.");
        return;
    }

    // Clear input boxes
    SetWindowTextA(hFlightEdit, "");
    SetWindowTextA(hAirlineEdit, "");

    RefreshListBox(hListBox, gRunwayQueue);

    ShowInfo(hwnd, "Success",
             "Plane added to the runway queue.");
}

void OnAllowTakeoff(HWND hwnd) {
    if (gRunwayQueue.isEmpty()) {
        ShowInfo(hwnd, "Queue Status",
                 "Queue is EMPTY. No plane to take off.");
        return;
    }

    Plane p;
    if (!gRunwayQueue.popPlane(p)) {
        ShowInfo(hwnd, "Error",
                 "Failed to remove plane from queue.");
        return;
    }

    // Log to file
    std::ofstream log("takeoff_log.txt", std::ios::app);
    if (log.is_open()) {
        log << "Plane Taking Off: Flight " << p.flightNo
            << ", Airline: " << p.airline << "\n";
    }

    std::ostringstream msg;
    msg << "Plane Taking Off:\n\n"
        << "Flight: " << p.flightNo << "\n"
        << "Airline: " << p.airline;

    ShowInfo(hwnd, "Takeoff", msg.str());

    RefreshListBox(hListBox, gRunwayQueue);
}

void OnRefreshQueue(HWND) {
    RefreshListBox(hListBox, gRunwayQueue);
}

void OnFrontPlane(HWND hwnd) {
    if (gRunwayQueue.isEmpty()) {
        ShowInfo(hwnd, "Queue Status",
                 "Queue is EMPTY. No front plane.");
        return;
    }

    Plane p;
    if (!gRunwayQueue.peekFront(p)) {
        ShowInfo(hwnd, "Error",
                 "Failed to read front plane.");
        return;
    }

    std::ostringstream msg;
    msg << "Front Plane Details:\n\n"
        << "Flight: " << p.flightNo << "\n"
        << "Airline: " << p.airline;

    ShowInfo(hwnd, "Front Plane", msg.str());
}

void OnIsEmpty(HWND hwnd) {
    if (gRunwayQueue.isEmpty()) {
        ShowInfo(hwnd, "Queue Status", "Queue is EMPTY.");
    } else {
        ShowInfo(hwnd, "Queue Status", "Queue is NOT empty.");
    }
}

void OnIsFull(HWND hwnd) {
    if (gRunwayQueue.isFull()) {
        ShowInfo(hwnd, "Queue Status", "Queue is FULL.");
    } else {
        ShowInfo(hwnd, "Queue Status", "Queue is NOT full.");
    }
}

void OnQueueSize(HWND hwnd) {
    int sz = gRunwayQueue.size();

    std::ostringstream msg;
    msg << "Queue Size: " << sz << " / " << MAX_QUEUE_SIZE;

    ShowInfo(hwnd, "Queue Size", msg.str());
}

// -----------------------------
// Window Procedure
// -----------------------------

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg,
                         WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
    {
        // Labels
        CreateWindowA("STATIC", "Flight No:",
                      WS_CHILD | WS_VISIBLE,
                      20, 20, 80, 20,
                      hwnd, NULL, ghInst, NULL);

        CreateWindowA("STATIC", "Airline:",
                      WS_CHILD | WS_VISIBLE,
                      20, 60, 80, 20,
                      hwnd, NULL, ghInst, NULL);

        // Edit boxes
        hFlightEdit = CreateWindowA("EDIT", "",
                                    WS_CHILD | WS_VISIBLE | WS_BORDER | ES_LEFT,
                                    110, 20, 200, 20,
                                    hwnd, (HMENU)IDC_FLIGHT_EDIT,
                                    ghInst, NULL);

        hAirlineEdit = CreateWindowA("EDIT", "",
                                     WS_CHILD | WS_VISIBLE | WS_BORDER | ES_LEFT,
                                     110, 60, 200, 20,
                                     hwnd, (HMENU)IDC_AIRLINE_EDIT,
                                     ghInst, NULL);

        // Buttons
        CreateWindowA("BUTTON", "Add Plane",
                      WS_CHILD | WS_VISIBLE,
                      340, 20, 120, 25,
                      hwnd, (HMENU)IDC_ADD_BUTTON,
                      ghInst, NULL);

        CreateWindowA("BUTTON", "Allow Takeoff",
                      WS_CHILD | WS_VISIBLE,
                      340, 55, 120, 25,
                      hwnd, (HMENU)IDC_TAKEOFF_BUTTON,
                      ghInst, NULL);

        CreateWindowA("BUTTON", "Refresh Queue",
                      WS_CHILD | WS_VISIBLE,
                      480, 20, 120, 25,
                      hwnd, (HMENU)IDC_REFRESH_BUTTON,
                      ghInst, NULL);

        CreateWindowA("BUTTON", "Front Plane",
                      WS_CHILD | WS_VISIBLE,
                      480, 55, 120, 25,
                      hwnd, (HMENU)IDC_FRONT_BUTTON,
                      ghInst, NULL);

        CreateWindowA("BUTTON", "Is Empty?",
                      WS_CHILD | WS_VISIBLE,
                      620, 20, 120, 25,
                      hwnd, (HMENU)IDC_ISEMPTY_BUTTON,
                      ghInst, NULL);

        CreateWindowA("BUTTON", "Is Full?",
                      WS_CHILD | WS_VISIBLE,
                      620, 55, 120, 25,
                      hwnd, (HMENU)IDC_ISFULL_BUTTON,
                      ghInst, NULL);

        CreateWindowA("BUTTON", "Queue Size",
                      WS_CHILD | WS_VISIBLE,
                      760, 20, 120, 25,
                      hwnd, (HMENU)IDC_SIZE_BUTTON,
                      ghInst, NULL);

        CreateWindowA("BUTTON", "Exit",
                      WS_CHILD | WS_VISIBLE,
                      760, 55, 120, 25,
                      hwnd, (HMENU)IDC_EXIT_BUTTON,
                      ghInst, NULL);

        // List box for displaying queue
        hListBox = CreateWindowA("LISTBOX", "",
                                 WS_CHILD | WS_VISIBLE | WS_BORDER |
                                 WS_VSCROLL | LBS_NOTIFY,
                                 20, 110, 860, 300,
                                 hwnd, (HMENU)IDC_LISTBOX,
                                 ghInst, NULL);

        // Initial refresh from file data
        RefreshListBox(hListBox, gRunwayQueue);
        return 0;
    }

    case WM_COMMAND:
    {
        int id = LOWORD(wParam);
        switch (id) {
        case IDC_ADD_BUTTON:
            OnAddPlane(hwnd);
            break;
        case IDC_TAKEOFF_BUTTON:
            OnAllowTakeoff(hwnd);
            break;
        case IDC_REFRESH_BUTTON:
            OnRefreshQueue(hwnd);
            break;
        case IDC_FRONT_BUTTON:
            OnFrontPlane(hwnd);
            break;
        case IDC_ISEMPTY_BUTTON:
            OnIsEmpty(hwnd);
            break;
        case IDC_ISFULL_BUTTON:
            OnIsFull(hwnd);
            break;
        case IDC_SIZE_BUTTON:
            OnQueueSize(hwnd);
            break;
        case IDC_EXIT_BUTTON:
            PostMessage(hwnd, WM_CLOSE, 0, 0);
            break;
        default:
            break;
        }
        return 0;
    }

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

// -----------------------------
// WinMain - Entry Point
// -----------------------------

int WINAPI WinMain(HINSTANCE hInstance,
                   HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine,
                   int nCmdShow) {
    ghInst = hInstance;

    const char CLASS_NAME[] = "AirportQueueWindowClass";

    WNDCLASSA wc = {};
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = ghInst;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon         = LoadIcon(NULL, IDI_APPLICATION);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    if (!RegisterClassA(&wc)) {
        MessageBoxA(NULL, "Failed to register window class.",
                    "Error", MB_OK | MB_ICONERROR);
        return 0;
    }

    HWND hwnd = CreateWindowExA(
        0,
        CLASS_NAME,
        "Airport Takeoff Queue - Win32 GUI",
        (WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME), // non-resizable
        CW_USEDEFAULT, CW_USEDEFAULT,
        920, 480, // window size
        NULL,
        NULL,
        ghInst,
        NULL
    );

    if (!hwnd) {
        MessageBoxA(NULL, "Failed to create main window.",
                    "Error", MB_OK | MB_ICONERROR);
        return 0;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}

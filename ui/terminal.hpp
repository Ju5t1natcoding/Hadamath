#pragma once
#include <iostream>
#include <string>

#ifdef _WIN32
    #define NOMINMAX
    #include <windows.h>
    #ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
        #define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
    #endif
#endif

inline void enableANSI() {
#ifdef _WIN32
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;

    if (GetConsoleMode(hConsole, &mode)) {
        SetConsoleMode(hConsole, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
#endif
}

inline void enterAltScreen() {
    std::cout << "\033[?1049h\033[?25l" << std::flush; ///alt screen + hide cursor
}

inline void leaveAltScreen() {
    std::cout << "\033[?25h\033[?1049l" << std::flush;
}

struct AltScreen {
    AltScreen() {
        enterAltScreen();
    }

    ~AltScreen() {
        leaveAltScreen();
    }

    AltScreen(const AltScreen&) = delete;
    AltScreen& operator=(const AltScreen&) = delete;
};

inline void drawFrame(const std::string& frame) {
    std::string out = "\033[H"; ///cursor position set to top-left
    for (char ch : frame) {
        if (ch == '\n') {
            out += "\033[K"; ///erases leftovers at the end of each line
        }

        out += ch;
    }

    out += "\033[K\033[J"; ///erases everything below the frame
    std::cout << out << std::flush;
}
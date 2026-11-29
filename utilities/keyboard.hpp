#pragma once
#include <cstdint>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <termios.h>
    #include <unistd.h>
#endif

namespace Keyboard {
#ifndef _WIN32

    struct RawMode { ///raw mode while the object lives, restored automatically
        termios old{};
        bool active = false;

        RawMode() {
            if (tcgetattr(STDIN_FILENO, &old) == 0) {
                termios raw = old;
                raw.c_lflag &= (!ICANON | ECHO);
                raw.c_cc[VMIN] = 1;
                raw.c_cc[VTIME] = 0;
                active = tcsetattr(STDIN_FILENO, TCSANOW, &raw) == 0;
            }
        }

        ~RawMode() {
            if (active) {
                tcsetattr(STDIN_FILENO, TCSANOW, &old);
            }
        }

        RawMode(const RawMode) = delete;
        RawMode& operator=(const RawMode&) = delete;
    };

    inline bool waitInput(int32_t ms) { ///-1 -> wait forever
        pollfd p{STDIN_FILENO, POLLIN, 0};
        return poll(&p, 1, ms) > 0;
    }

#else

    struct RawMode {
    };

#endif

    enum class Key {
        UP, DOWN, ENTER, ESC, C, NUM_1, NUM_2, NUM_3, OTHER, NONE
    };

#ifndef _WIN32

    inline Keyboard::Key readChar(int32_t timeoutMs = -1) {
        if (!waitInput(timeoutMs)) {
            return Keyboard::Key::NONE;
        }

        char c = 0;

        if (read(STDIN_FILENO, &c, 1) != 1) { ///reads a singular character
            return Keyboard::Key::NONE;
        }

        if (c == 27) {
            char seq[2] = {0, 0};
            
            if (!waitInput(30) || read(STDIN_FILENO, &seq[0], 1) != 1) {
                return Keyboard::Key::ESC;
            }

            if (seq[0] != '[' && seq[0] != 'O') {
                return Key::OTHER;
            }

            if (!waitInput(30) || read(STDIN_FILENO, &seq[1], 1) != 1) {
                return Keyboard::Key::OTHER;
            }

            if (seq[0] == '[') {
                return seq[1] == 'A' ? Keyboard::Key::UP : seq[1] == 'B' ? Keyboard::Key::DOWN : Keyboard::Key::OTHER;
            }
        }

        switch (c) {
            case '\n':
            case '\r':
                return Keyboard::Key::ENTER;
            case 'c':
            case 'C':
                return Keyboard::Key::C;
            case '1':
                return Keyboard::Key::NUM_1;
            case '2':
                return Keyboard::Key::NUM_2;
            case '3':
                return Keyboard::Key::NUM_3;
            default:
                return Keyboard::Key::OTHER;
        }
    }

#else

    inline Keyboard::Key readChar(int32_t timeoutMs = -1) {
        HANDLE hInput = GetStdHandle(STD_INPUT_HANDLE);
        const DWORD wait = timeoutMs < 0 ? INFINITE : static_cast<DWORD>(timeoutMs);

        while (WaitForSingleObject(hInput, wait) == WAIT_OBJECT_0) {
            INPUT_RECORD input;
            DWORD events;

            if (!ReadConsoleInput(hInput, &input, 1, &events)) {
                return Keyboard::Key::NONE;
            }

            if (input.EventType != KEY_EVENT || !input.Event.KeyEvent.bKeyDown) {
                continue;
            }

            WORD key = input.Event.KeyEvent.wVirtualKeyCode;

            switch (key) {
                case VK_UP:
                    return Keyboard::Key::UP;
                case VK_DOWN:
                    return Keyboard::Key::DOWN;
                case VK_RETURN:
                    return Keyboard::Key::ENTER;
                case VK_ESCAPE:
                    return Keyboard::Key::ESC;
                case '1':
                    return Keyboard::Key::NUM_1;
                case '2':
                    return Keyboard::Key::NUM_2;
                case '3':
                    return Keyboard::Key::NUM_3;
                case 'C':
                    return Keyboard::Key::C;
                default:
                    return Keyboard::Key::OTHER;
            }
        }

        return Keyboard::Key::NONE; ///timeout
    }

#endif

    inline Key readKey(int32_t timeoutMs = -1) {
        return readChar(timeoutMs);
    }
};
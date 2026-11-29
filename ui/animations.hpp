/**
    ANIMATIONS - because why not :))
**/

#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>

/**banner

 _    _   ______   ______    ______   ___    ___   ______   _______   _    _
| |  | | |  __  | |  __  \  |  __  | | \ \__/ / | |  __  | |__   __| | |  | |
| |__| | | |__| | | |  \  | | |__| | |  \____/  | | |__| |    | |    | |__| |
|  __  | |  __  | | |  |  | |  __  | |  |    |  | |  __  |    | |    |  __  |
| |  | | | |  | | | |__/  | | |  | | |  |    |  | | |  | |    | |    | |  | |
\_/  \_/ \_/  \_/ |______/  \_/  \_/ \__/    \__/ \_/  \_/    \_/    \_/  \_/

**/

///banner waving behind a plane: the left end is attached, the right end flaps the most
inline std::string waveFrame(const std::vector<std::string>& lines, uint32_t tick) {
    const double AMP = 1.0; ///max vertical shift
    const double K = 0.07; ///wave length - lower = longer, calmer waves
    const double SPEED = 0.25; ///how fast the wave travels, per frame
    size_t width = 0;

    for (const auto& l : lines) {
        width = std::max<size_t>(width, l.size());
    }

    auto blank = [&](size_t c) -> bool {
        for (const auto& l : lines) {
            if (c < l.size() && l[c] != ' ') {
                return false;
            }
        }

        return true;
    };

    std::vector<double> waveX(width);
    for (size_t x = 0; x < width;) {
        if (blank(x)) {
            waveX[x] = static_cast<double>(x);
            x++;
            continue;
        }

        size_t e = x;

        while (e < width && !blank(e)) {
            ++e;
        }

        for (size_t c = x; c < e; ++c) {
            waveX[c] = (x + e - 1) / 2.0;
        }

        x = e;
    }

    const int32_t pad = static_cast<int32_t>(std::ceil(AMP)); ///empty rows above/below so the wave has room
    const int32_t h = static_cast<int32_t>(lines.size());
    std::vector<std::string> grid(h + 2 * pad, std::string(width, ' '));

    for (size_t x = 0; x < width; ++x) {
        const double anchor = waveX[x] / width; ///0 -> attached end | 1 -> free end
        const int32_t dy = static_cast<int32_t>(std::lround(AMP * anchor * std::sin(K * waveX[x] - SPEED * tick)));

        for (int32_t y = 0; y < h; ++y) {
            if (x < lines[y].size()) {
                grid[y + pad + dy][x] = lines[y][x];
            }
        }
    }

    std::string out;
    for (const auto& row : grid) {
        out += row + "\n";
    }

    return out;
}

inline std::string titleFrame(uint32_t tick) {
    static const std::vector<std::string> banner = {" _    _   ______   ______    ______   ___    ___   ______   _______   _    _",
                                                    "| |  | | |  __  | |  __  \\  |  __  | | \\ \\__/ / | |  __  | |__   __| | |  | |",
                                                    "| |__| | | |__| | | |  \\  | | |__| | |  \\____/  | | |__| |    | |    | |__| |",
                                                    "|  __  | |  __  | | |  |  | |  __  | |  |    |  | |  __  |    | |    |  __  |",
                                                    "| |  | | | |  | | | |__/  | | |  | | |  |    |  | | |  | |    | |    | |  | |",
                                                    "\\_/  \\_/ \\_/  \\_/ |______/  \\_/  \\_/ \\__/    \\__/ \\_/  \\_/    \\_/    \\_/  \\_/"};
    return waveFrame(banner, tick);
}

inline std::string menuFrame(int8_t selected, uint32_t tick) {
    static const char* opts[] = {"1. real", "2. bits", "3. qubits"};
    const bool on = (tick / 15) & 1;
    std::string out;

    for (int8_t i = 0; i < 3; ++i) {
        if (i == selected) {
            out += std::string(on ? "  > " : "    ") + "\033[7m" + opts[i] + "\033[0m\n"; ///\033[7m = inverted colors
        } else {
            out += std::string("    ") + opts[i] + "\n";
        }
    }

    return out;
}

inline std::string blochFrame(/*uint32_t tick*/) {
    ///placeholder
    return "";
}
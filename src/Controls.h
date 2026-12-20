// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cwctype>
#include <iterator>
#include <string>

namespace cargo_box {
inline constexpr int invalidControl = -2;
inline constexpr int followInteract = -1;
inline constexpr const wchar_t* buttons[] = {L"Off", L"A",  L"B",    L"X",    L"Y",    L"LB",
                                             L"RB",  L"LT", L"RT",   L"Menu", L"View", L"LS",
                                             L"RS",  L"Up", L"Down", L"Left", L"Right"};

inline int readKey(const std::wstring& text) {
    if (text.empty() || !_wcsicmp(text.c_str(), L"Interact"))
        return followInteract;
    if (text.size() == 1) {
        int c = std::towupper(text[0]);
        if (c >= 'A' && c <= 'Z')
            return 15 + c - 'A';
        if (c >= '1' && c <= '9')
            return 41 + c - '1';
        if (c == '0')
            return 50;
    }
    for (int i = 1; i <= 12; ++i)
        if (!_wcsicmp(text.c_str(), (L"F" + std::to_wstring(i)).c_str()))
            return 94 + i;
    return !_wcsicmp(text.c_str(), L"Off") ? 0 : invalidControl;
}

inline int readPad(const std::wstring& text) {
    if (text.empty() || !_wcsicmp(text.c_str(), L"Interact"))
        return followInteract;
    for (int i = 0; i < std::ssize(buttons); i++)
        if (!_wcsicmp(text.c_str(), buttons[i]))
            return i;
    return invalidControl;
}
} // namespace cargo_box

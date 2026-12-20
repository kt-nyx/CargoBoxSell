// SPDX-License-Identifier: GPL-3.0-or-later
#include "Controls.h"
#include "Logic.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <limits>
using namespace cargo_box;

void testControls() {
    assert(readKey(L"") == followInteract && readPad(L"") == followInteract);
    assert(readKey(L"k") == 25 && readKey(L"F12") == 106 && readKey(L"0") == 50);
    assert(readPad(L"rb") == 6 && readPad(L"Y") == 4);
    assert(readKey(L"Off") == 0 && readPad(L"off") == 0);
    assert(readKey(L"K1") == invalidControl && readPad(L"unknown") == invalidControl);
}

void testGestures() {
    Target t{nullptr, nullptr, 42, 4};
    Gesture g;
    auto poll = [&](int frame, bool down, bool held, bool release, bool shared = true) {
        return g.poll(t, frame, 0.05f, 0.65f, down, held, release, shared);
    };
    assert(poll(1, true, true, false) == Action::None);
    assert(poll(2, false, false, true) == Action::Pickup);
    assert(poll(3, true, false, true) == Action::Pickup);
    int sales = 0;
    for (int f = 4; f <= 60; ++f) {
        auto action = poll(f, f == 4, true, false);
        assert(action != Action::Pickup);
        if (action == Action::Sell) {
            assert(f == 17);
            ++sales;
        }
    }
    assert(sales == 1 && poll(61, false, false, true) == Action::None);
    poll(62, true, true, false);
    ++t.id;
    assert(poll(63, false, true, false) == Action::None && !g.tracking);
    assert(poll(64, false, false, true) == Action::None);
    poll(65, true, true, false);
    assert(poll(67, false, false, true) == Action::None);
    poll(68, true, true, false, false);
    assert(poll(69, false, false, true, false) == Action::None);
    assert(g.poll(t, 70, 1.f, 0.65f, true, true, false, true) == Action::None);
    assert(g.poll(t, 71, 1.f, 0.65f, false, true, false, true) == Action::None);
    puts("Passed tap, fast tap, single hold, cancellation, custom button and frame hitch.");
    for (int button : {0, 4, 8}) {
        t.button = button;
        for (bool shared : {true, false}) {
            auto step = [&](unsigned i, bool down, bool held) {
                return g.poll(t, i, 0.05f, 1.0f, down, held, !held, down && shared);
            };
            assert(step(1, true, true) == Action::None);
            assert(step(2, false, false) == (shared ? Action::Pickup : Action::None));
            for (unsigned f = 3; f < 23; ++f)
                assert(step(f, f == 3, true) == Action::None);
            assert(step(23, false, true) == Action::Sell);
            assert(step(24, false, true) == Action::None);
            assert(step(25, false, false) == Action::None);
        }
    }
    puts("Passed one-second holds and taps with shared and separate controls.");
    assert(parseSeconds(L"0") == 0 && parseSeconds(L"0.00") == 0);
    assert(parseSeconds(L"0.1") == 0.1f && parseSeconds(L"1.5") == 1.5f);
    for (auto bad : {L"", L" ", L"bad", L"0s", L"-1", L"nan", L"inf", L"1e-100"})
        assert(parseSeconds(bad) == 1);
    for (int button : {0, 4, 6}) {
        t.button = button;
        for (bool shared : {true, false}) {
            // A short click within a single frame still sells. No pickup,
            // repeats while held or delayed pickup on release.
            assert(g.poll(t, 1, 0.05f, 0, true, false, true, shared) == Action::Sell);
            assert(g.poll(t, 2, 0.05f, 0, true, true, false, shared) == Action::Sell);
            assert(g.poll(t, 3, 0.05f, 0, false, true, false, shared) == Action::None);
            assert(g.poll(t, 4, 0.05f, 0, false, false, true, shared) == Action::None);
            for (unsigned i = 5; i < 35; ++i)
                assert(g.poll(t, i, 0.05f, 1.5f, i == 5, true, false, shared) == Action::None);
            assert(g.poll(t, 35, 0.05f, 1.5f, false, true, false, shared) == Action::Sell);
        }
    }
}

void testPrompts() {
    std::wstring text;
    auto title = L"Take cargo \u00b7 9 kg";
    formatPrompt(text, title, L"", 1, 9);
    assert(text == L"Take cargo \u00b7 9 kg\nHold to sell");
    formatPrompt(text, title, L"K", 1.5f, 9);
    assert(text == L"Take cargo \u00b7 9 kg\nHold K to sell");
    formatPrompt(text, title, L"RB", 0, 9);
    assert(text == L"Take cargo \u00b7 9 kg\nRB to sell");
    formatPrompt(text, title, L"", 0, 9);
    assert(text == L"Sell cargo \u00b7 9 kg");
    formatPrompt(text, L"Take cargo  |  1,642 kg", L"", 0, 1642);
    assert(text == L"Sell cargo  |  1,642 kg");
    formatPrompt(text, L"Prendre  \u00b7  18,5 kg", L"", 0, 18.5);
    assert(text == L"Sell cargo  \u00b7  18,5 kg");
    formatPrompt(text, L"Pickup", L"", 0, 18.5);
    assert(text == L"Sell cargo \u00b7 18.5 kg");
    puts("Passed two-line prompts, instant sell, native punctuation and weight formatting.");
}

void testSales() {
    Cargo all = {1.5, 40, 0, 18.125, 0, 1200.25, 0.125};
    int commits = 0, quotes = 0;
    auto quote = [&](int type, double amount, Credit& q) {
        assert(amount > 0 && all[type] == amount);
        ++quotes;
        q.sold += amount;
        return true;
    };
    auto commit = [&](Credit& q) {
        ++commits;
        assert(q.sold == 1260 && all[5] == 1200.25);
    };
    assert(transfer(all, 999999, quote, commit) == Result::Full);
    assert(transfer(
               all, 0,
               [&](int type, double amount, Credit& q) { return type != 5 && quote(type, amount, q); },
               commit) == Result::Refused);
    assert(commits == 0 && all[0] == 1.5 && all[5] == 1200.25);
    quotes = 0;
    assert(transfer(all, 0, quote, commit) == Result::Ok);
    assert(commits == 1 && quotes == 5);
    for (auto n : all)
        assert(n == 0);
    assert(transfer(all, 0, quote, commit) == Result::Invalid);
    all[4] = -1;
    assert(transfer(all, 0, quote, commit) == Result::Invalid);
    all[4] = std::numeric_limits<double>::quiet_NaN();
    assert(transfer(all, 0, quote, commit) == Result::Invalid && commits == 1);
    puts("Passed mixed cargo, full station, partial refusal, duplicate sale and invalid amounts.");
}

int main() {
    testControls();
    testGestures();
    testPrompts();
    testSales();
}

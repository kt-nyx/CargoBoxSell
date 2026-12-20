// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cwchar>
#include <string>
#include <string_view>

namespace cargo_box {
inline float parseSeconds(const wchar_t* value) {
    // Only an explicit numeric zero enables an immediate, irreversible sale.
    wchar_t* end{};
    errno = 0;
    float result = std::wcstof(value, &end);
    if (end == value || *end || errno == ERANGE || !std::isfinite(result) || result < 0)
        return 1.0f;
    return result;
}

// The game draws the Interact icon separately, before this text.
inline void formatPrompt(std::wstring& out, std::wstring_view original, std::wstring_view custom,
                         float seconds, double kg) {
    if (seconds == 0 && custom.empty()) {
        // Keep the exact separator, spacing, localized number and unit.
        constexpr std::wstring_view take = L"Take cargo";
        out = L"Sell cargo";
        if (original.starts_with(take) && original.size() > take.size()) {
            out.append(original.substr(take.size()));
            return;
        }
        // For translated titles, keep the suffix starting at the native divider.
        auto divider = original.find_last_of(L"\u00b7\u2022\u2013\u2014|:");
        if (divider != original.npos && divider > 0 && divider + 1 < original.size()) {
            auto start = original.find_last_not_of(L" \t\u00a0", divider - 1);
            out.append(original.substr(start == original.npos ? divider : start + 1));
            return;
        }
        // If the game uses no recognizable divider, preserve its weight when possible.
        auto number = original.find_first_of(L"0123456789");
        if (number != original.npos) {
            out += L" ";
            out.append(original.substr(number));
            return;
        }
        wchar_t weight[64]{};
        std::swprintf(weight, 64, L" \u00b7 %.8g kg", kg);
        out += weight;
        return;
    }

    out.assign(original);
    out += L'\n';
    if (seconds > 0)
        out += L"Hold ";
    if (!custom.empty()) {
        out.append(custom);
        out += L" ";
    }
    out += L"to sell";
}

enum class Action { None, Pickup, Sell };

struct Target {
    void* interaction;
    void* world;
    int id;
    int button;
    bool operator==(const Target&) const = default;
};

struct Gesture {
    Target target{};
    uint32_t frame{};
    double elapsed{};
    bool pickupOnTap{};
    bool tracking{};

    Action poll(Target now, uint32_t tick, float delta, float threshold, bool down, bool held,
                bool released, bool shared) {
        if (threshold == 0) {
            tracking = false;
            return down ? Action::Sell : Action::None;
        }
        if (!(now == target) || tick != frame + 1)
            tracking = false;
        frame = tick;
        if (down) {
            target = now;
            tracking = true;
            pickupOnTap = shared;
            elapsed = 0;
        }
        if (!tracking)
            return Action::None;
        if (!held) {
            tracking = false;
            return pickupOnTap && released ? Action::Pickup : Action::None;
        }
        // A single long frame (e.g. a loading hitch) cannot complete a hold.
        if (!down && delta > 0)
            elapsed += delta < 0.1f ? delta : 0.1f;
        if (elapsed < threshold)
            return Action::None;
        tracking = false;
        return Action::Sell;
    }
};

// Two System.Decimal fields followed by the accumulated mass in kg.
struct Credit {
    unsigned char contribution[16], premium[16];
    double sold;
};

static_assert(sizeof(Credit) == 40);
inline constexpr int cargoCount = 7;
using Cargo = double[cargoCount];
enum class Result { Ok, Invalid, Full, Refused };

template <class Quote, class Commit>
Result transfer(Cargo& cargo, double stored, Quote quote, Commit commit) {
    double sum = 0;
    for (double mass : cargo) {
        if (!std::isfinite(mass) || mass < 0)
            return Result::Invalid;
        sum += mass;
    }
    if (!std::isfinite(stored) || stored < 0 || !std::isfinite(sum) || sum <= 1e-8)
        return Result::Invalid;
    // MoonWorld.FeedStation supplies this limit to DepositCanisterFromSource.
    if (sum > 1000000.0 - stored)
        return Result::Full;
    alignas(16) Credit credit{};
    for (int i = 0; i < cargoCount; ++i)
        if (cargo[i] > 0 && !quote(i, cargo[i], credit))
            return Result::Refused;
    if (credit.sold != sum)
        return Result::Refused;

    // No callbacks, input polling or save requests between these two operations.
    commit(credit);
    for (double& mass : cargo)
        mass = 0;
    return Result::Ok;
}
} // namespace cargo_box

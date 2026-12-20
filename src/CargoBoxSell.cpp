// SPDX-License-Identifier: GPL-3.0-or-later
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "Controls.h"
#include "GameBuild.h"
#include "Logic.h"
#include <MinHook.h>
#include <array>
#include <bcrypt.h>
#include <cstdio>
#include <filesystem>
#include <intrin.h>
#include <string>
#include <string_view>
#include <utility>
#include <windows.h>

namespace fs = std::filesystem;

namespace {
using namespace cargo_box;
using Obj = void*;
uintptr_t game;
Obj (*newString)(const char*);
Obj (*newWideString)(const wchar_t*, int);
using ShowFn = void (*)(Obj, Obj, Obj, bool, float, bool, Obj);
ShowFn showOriginal;
using UpdateFn = void (*)(Obj, Obj);
using PressedFn = bool (*)(Obj, Obj);
UpdateFn updateOriginal;
PressedFn pressedOriginal;
thread_local Obj currentInteraction;
Gesture gesture;
fs::path folder;
int key, pad;
std::wstring keyLabel;
float seconds;

void logLine(const char* text) {
    FILE* f{};
    if (!_wfopen_s(&f, (folder / L"CargoBoxSell.log").c_str(), L"a")) {
        fprintf(f, "%s\n", text);
        fclose(f);
    }
}

void configure() {
    auto ini = folder / L"CargoBoxSell.ini";
    auto option = [&](const wchar_t* name, const wchar_t* fallback) {
        wchar_t value[80]{};
        GetPrivateProfileStringW(L"Controls", name, fallback, value,
                                 static_cast<DWORD>(std::size(value)), ini.c_str());
        return std::wstring(value);
    };
    auto name = option(L"Keyboard", L"");
    key = readKey(name);
    if (key == invalidControl) {
        logLine("Invalid keyboard key. Keyboard selling disabled.");
        key = 0;
    }
    keyLabel = name;
    for (auto& c : keyLabel)
        c = std::towupper(c);
    pad = readPad(option(L"Gamepad", L""));
    if (pad == invalidControl) {
        logLine("Invalid gamepad button. Gamepad selling disabled.");
        pad = 0;
    }
    seconds = parseSeconds(option(L"HoldSeconds", L"1").c_str());
}

// All addresses below are relative to the verified 1.1.1 GameAssembly image.
// The final argument of generated IL2CPP methods is a MethodInfo pointer.
template <class R, class... A> R invoke(uintptr_t offset, A... args) {
    return reinterpret_cast<R (*)(A..., Obj)>(game + offset)(args..., nullptr);
}

template <class T = Obj> T& field(Obj object, uintptr_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(object) + offset);
}

void notice(Obj interaction, const char* message) {
    if (Obj hud = invoke<Obj>(rva::hudFor, interaction))
        invoke<void>(rva::showNotice, hud, newString(message), 2.4f);
}

bool isGuest(Obj world) { return invoke<bool>(rva::joinedCrew) || invoke<bool>(rva::guestCopy, world); }

Obj findBox(Obj w, int id) {
    // This also initializes the generic dictionary lookup used below.
    if (!(invoke<double>(rva::recoveryBoxKilograms, w, id) > 0))
        return nullptr;
    Obj dict = field(w, offset::boxes), box = nullptr;

    Obj info = *reinterpret_cast<Obj*>(game + rva::boxLookupInfo);
    using Lookup = bool (*)(Obj, int, Obj*, Obj);
    if (!dict || !info || !reinterpret_cast<Lookup>(game + rva::tryGetBox)(dict, id, &box, info) ||
        !box || field<int>(box, offset::boxId) != id)
        return nullptr;

    return box;
}

bool inReach(Target t, Obj player, Obj box) {
    Obj w = t.world;

    // Also enforce TakeRecoveryBox's player-to-centre distance check.
    struct Vec {
        float x, y, z;
    };

    auto position = [](Obj object) {
        Vec v{};
        invoke<Vec*>(rva::position, &v, invoke<Obj>(rva::transform, object));
        return v;
    };
    auto p = position(t.interaction), origin = position(w), b = field<Vec>(box, offset::boxPosition);
    float x = p.x - origin.x - b.x, y = p.y - origin.y - b.y, z = p.z - origin.z - b.z;
    float reach = invoke<float>(rva::canisterReach, w, player);
    return reach > 0 && std::isfinite(reach) && x * x + y * y + z * z <= reach * reach;
}

// Read a game string without retaining its managed storage between frames.
std::wstring_view textOf(Obj value) {
    if (!value)
        return {};
    return {&field<wchar_t>(value, offset::stringChars), field<uint32_t>(value, offset::stringLength)};
}

// Win64 passes System.Decimal by address, with a separate result buffer.
struct alignas(16) Decimal {
    unsigned char bytes[16];
};

std::string saleReceipt(Obj world, Obj player, const std::array<double, cargoCount>& contents) {
    // Price just this box at the station's current rate, including the player's bonus.
    // Sum in the game's decimal precision before applying the wallet's abbreviations.
    Decimal total{};
    for (unsigned char type = 0; type < contents.size(); ++type) {
        if (contents[type] <= 0)
            continue;
        Decimal value{}, sum{};
        invoke<Decimal*>(rva::saleWorth, &value, world, player, type, contents[type]);
        invoke<Decimal*>(rva::decimalAdd, &sum, &total, &value);
        total = sum;
    }
    auto balance = textOf(invoke<Obj>(rva::formatWalletBalance, &total));
    char utf8[96]{};
    if (!balance.empty() &&
        WideCharToMultiByte(CP_UTF8, 0, balance.data(), static_cast<int>(balance.size()), utf8,
                            sizeof(utf8) - 1, nullptr, nullptr))
        return std::string("Cargo box sold ($") + utf8 + ")";
    return "Cargo box sold";
}

void sell(Target t) {
    auto w = t.world;
    if (isGuest(w))
        return notice(t.interaction, "Only the host can sell cargo boxes.");
    Obj save = invoke<Obj>(rva::pendingSave, w);
    if (!save || invoke<bool>(rva::taskFaulted, save) || field<bool>(w, offset::worldPickupBlocked) ||
        invoke<bool>(rva::lockerWaiting, w) || invoke<bool>(rva::restoringRendering, w))
        return notice(t.interaction, "Sale unavailable. Cargo box unchanged.");

    // Same actor, box and dictionary lookup as the game's pickup branch.
    Obj inventory = field(t.interaction, offset::inventory);
    Obj player = inventory ? field(inventory, offset::player) : nullptr;
    if (!player)
        return;
    Obj box = findBox(w, t.id);
    if (!box)
        return;

    if (!inReach(t, player, box))
        return notice(t.interaction, "Move closer to the cargo box.");

    Obj array = field(box, offset::cargo);
    if (!array || field<size_t>(array, offset::arrayLength) != cargoCount)
        return notice(t.interaction, "Unknown cargo layout. Sale cancelled.");
    auto& kg = field<Cargo>(array, offset::arrayData);
    const auto contents = std::to_array(kg); // A successful transfer empties the box.
    auto result = transfer(
        kg, invoke<double>(rva::storedStationKg, w),
        [&](int type, double mass, Credit& q) {
            return invoke<bool>(rva::quoteStationCredit, w, player, static_cast<unsigned char>(type),
                                mass, &q);
        },
        [&](Credit& q) {
            // Win64 passes the 40-byte StationCredit by address.
            invoke<void>(rva::commitStationCredit, w, player, &q);
        });
    if (result != Result::Ok)
        return notice(t.interaction, result == Result::Full
                                         ? "Station full. Cargo box unchanged."
                                         : "Station refused cargo. Cargo box unchanged.");

    invoke<void>(rva::applyCrewBox, w, box); // ApplyCrewBox removes an empty box
    invoke<void>(rva::boxChanged, w, box);   // BoxChanged informs connected players
    invoke<void>(rva::requestSave, w);       // RequestSave, using normal scheduling
    if (Obj prompt = field(t.interaction, offset::prompt))
        invoke<void>(rva::hidePrompt, prompt);
    auto receipt = saleReceipt(w, player, contents);
    notice(t.interaction, receipt.c_str());
    logLine(receipt.c_str());
}

// Binding.Keys understands the current keyboard and mouse mapping, including
// user rebinds. Use Unity's key control only for a specific INI override.
bool keyboardState(Obj binding, int state) {
    if (key == followInteract)
        return invoke<bool>(rva::bindingKeys, binding, state);
    if (!key)
        return false;
    Obj keyboard = invoke<Obj>(rva::playKeyboard);
    if (!keyboard)
        return false;
    Obj control = invoke<Obj>(rva::keyboardItem, keyboard, key);
    return control && invoke<bool>(rva::bindingState, control, state);
}

void show(Obj card, Obj label, Obj title, bool ready, float progress, bool done, Obj method) {
    if (currentInteraction && uintptr_t(_ReturnAddress()) == game + rva::afterBoxPrompt && ready &&
        title && !invoke<bool>(rva::joinedCrew)) {
        bool controller = invoke<bool>(rva::usingGamepad);
        int control = controller ? pad : key;
        if (control) {
            std::wstring_view custom;
            if (control != followInteract) {
                if (controller) {
                    auto name = invoke<Obj>(rva::padLabel, control); // Same PadLabel as Interact
                    custom = textOf(name);
                    if (custom.empty())
                        custom = buttons[control];
                } else
                    custom = keyLabel;
                // An explicit override equal to Interact cannot also offer
                // pickup on a zero-second press.
                if (!seconds && custom == textOf(label))
                    custom = {};
            }
            thread_local std::wstring text;
            formatPrompt(text, textOf(title), custom, seconds,
                         field<double>(currentInteraction, offset::displayedKg));
            if (seconds > 0 && gesture.tracking && gesture.target.interaction == currentInteraction &&
                gesture.target.id == field<int>(currentInteraction, offset::aimedBox) &&
                gesture.frame + 1 == invoke<uint32_t>(rva::frameCount))
                progress = static_cast<float>(gesture.elapsed / seconds);
            Obj shown = field(card, offset::lastTitle);
            title = textOf(shown) == text ? shown
                                          : newWideString(text.data(), static_cast<int>(text.size()));
        }
    }
    showOriginal(card, label, title, ready, progress, done, method);
}

bool boxInput(Obj binding, bool vanilla) {
    Obj self = currentInteraction, walker = field(self, offset::walker);
    Obj world = walker ? field(walker, offset::world) : nullptr;
    int box = field<int>(self, offset::aimedBox);
    if (!world || !box || field<bool>(walker, offset::walkerBlocked) || !invoke<bool>(rva::isFocused) ||
        invoke<int>(rva::cursorLockState) != 1 || !(invoke<float>(rva::timeScale) > 0) ||
        invoke<bool>(rva::typing) || invoke<bool>(rva::lockerWaiting, world) || isGuest(world)) {
        gesture = {};
        return vanilla;
    }

    // With both controls following Interact, consume the exact original press.
    // Even a refused sale must never fall through to the vanilla take action.
    if (seconds == 0 && key == followInteract && pad == followInteract) {
        if (vanilla)
            sell({self, world, box, 0});
        return false;
    }

    int interact = field<int>(binding, offset::interactPad);
    int button = pad == followInteract ? interact : pad;
    bool keyDown = keyboardState(binding, 0);
    bool padDown = button && (button == interact ? invoke<bool>(rva::bindingPadPressed, binding)
                                                 : invoke<bool>(rva::padPressed, button));
    if (!keyDown && !padDown && vanilla) {
        // A separate sell shortcut leaves ordinary pickup immediate.
        gesture = {};
        return true;
    }
    if (!keyDown && !padDown && !gesture.tracking)
        return false;

    // Zero identifies the keyboard/mouse. Never finish one device's hold
    // with input from the other. A tap only picks up if Interact started it.
    bool keyboard = keyDown || (!padDown && gesture.target.button == 0);
    Target t{self, world, box, keyboard ? 0 : button};
    bool held =
        seconds > 0 && (keyboard ? keyboardState(binding, 1)
                                 : (button == interact ? invoke<bool>(rva::bindingPadHeld, binding)
                                                       : invoke<bool>(rva::padHeld, button)));
    bool released = seconds > 0 && !held &&
                    (keyboard ? keyboardState(binding, 2) : invoke<bool>(rva::padReleased, button));
    Action action =
        gesture.poll(t, invoke<uint32_t>(rva::frameCount), invoke<float>(rva::unscaledDeltaTime),
                     seconds, keyDown || padDown, held, released, vanilla);
    if (action == Action::Sell)
        sell(t);
    return action == Action::Pickup;
}

bool pressed(Obj binding, Obj method) {
    bool vanilla = pressedOriginal(binding, method);
    // Exactly the Interact query after the cargo box prompt. Every other
    // binding query (including silos, supplies and menus) passes straight through.
    if (!currentInteraction || uintptr_t(_ReturnAddress()) != game + rva::afterBoxPress)
        return vanilla;
    return boxInput(binding, vanilla);
}

void update(Obj self, Obj method) {
    // Limit shared prompt and input hooks to this update, including nested updates.
    Obj previous = std::exchange(currentInteraction, self);
    updateOriginal(self, method);
    currentInteraction = previous;
    if (field<int>(self, offset::aimedBox) != gesture.target.id)
        gesture = {};
}

// Reject unknown patches before accessing any game fields or installing hooks.
bool matches(const fs::path& file, const char* expected) {
    FILE* f{};
    if (_wfopen_s(&f, file.c_str(), L"rb"))
        return false;
    BCRYPT_HASH_HANDLE hash{};
    bool good = BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE, &hash, nullptr, 0, nullptr, 0, 0) >= 0;
    UCHAR block[32768], digest[32];
    while (good) {
        auto n = fread(block, 1, sizeof block, f);
        if (!n)
            break;
        good = BCryptHashData(hash, block, static_cast<ULONG>(n), 0) >= 0;
    }
    good = good && !ferror(f) && BCryptFinishHash(hash, digest, sizeof digest, 0) >= 0;
    if (hash)
        BCryptDestroyHash(hash);
    fclose(f);
    if (!good)
        return false;
    char actual[65]{};
    for (int i = 0; i < 32; i++)
        sprintf_s(actual + 2 * i, 3, "%02X", digest[i]);
    return !strcmp(actual, expected);
}

bool hookGame() {
    if (MH_Initialize() != MH_OK)
        return false;
    if (MH_CreateHook(reinterpret_cast<Obj>(game + rva::storageUpdate), &update,
                      reinterpret_cast<Obj*>(&updateOriginal)) != MH_OK ||
        MH_CreateHook(reinterpret_cast<Obj>(game + rva::bindingPressed), &pressed,
                      reinterpret_cast<Obj*>(&pressedOriginal)) != MH_OK ||
        MH_CreateHook(reinterpret_cast<Obj>(game + rva::showPrompt), &show,
                      reinterpret_cast<Obj*>(&showOriginal)) != MH_OK ||
        MH_EnableHook(MH_ALL_HOOKS) != MH_OK) {
        MH_Uninitialize();
        return false;
    }
    return true;
}

DWORD WINAPI initialize(void*) {
    wchar_t path[32768]{};
    auto length = GetModuleFileNameW(nullptr, path, static_cast<DWORD>(std::size(path)));
    if (!length || length >= std::size(path))
        return 0;
    fs::path exe(path);
    if (_wcsicmp(exe.filename().c_str(), L"MoonSweepers.exe"))
        return 0;
    auto root = exe.parent_path();
    folder = root / "scripts";
    logLine("Cargo Box Sell 0.5.1 starting.");
    if (!matches(root / "GameAssembly.dll", assemblyHash) ||
        !matches(root / "MoonSweepers_Data/il2cpp_data/Metadata/global-metadata.dat", metadataHash)) {
        logLine("Disabled. Game files do not match Steam build 27529147.");
        return 0;
    }
    configure();
    for (int i = 0; i < 1200; ++i) {
        auto module = GetModuleHandleW(L"GameAssembly.dll");
        if (module) {
            game = reinterpret_cast<uintptr_t>(module);
            newString =
                reinterpret_cast<decltype(newString)>(GetProcAddress(module, "il2cpp_string_new"));
            newWideString = reinterpret_cast<decltype(newWideString)>(
                GetProcAddress(module, "il2cpp_string_new_utf16"));
            logLine(newString && newWideString && hookGame() ? "Ready. Moon Sweepers 1.1.1."
                                                             : "Disabled. Hook setup failed.");
            return 0;
        }
        Sleep(50);
    }
    logLine("Disabled. GameAssembly did not load.");
    return 0;
}
} // namespace

extern "C" __declspec(dllexport) void InitializeASI() {
    static LONG started = 0;
    if (InterlockedExchange(&started, 1))
        return;
    if (HANDLE thread = CreateThread(nullptr, 0, initialize, nullptr, 0, nullptr))
        CloseHandle(thread);
}

// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>

// Moon Sweepers 1.1.1, Windows x64, Steam build 27529147.
// Never update the checksums without verifying the associated layout.
namespace cargo_box {
inline constexpr char assemblyHash[] =
    "F63F970255436884263318ACCA7CA5B41FA6257BD6A34F8109FD47131F803D00";
inline constexpr char metadataHash[] =
    "9F6162E87D61CBD1906E1CEB2EB5D196F5135656B4552369987EE912F57835A0";
static_assert(sizeof(void*) == 8);

// Addresses relative to GameAssembly.dll in memory.
namespace rva {
inline constexpr uintptr_t storageUpdate = 0xa555d0;
inline constexpr uintptr_t bindingPressed = 0x6805a0;
inline constexpr uintptr_t showPrompt = 0x6314e0;
inline constexpr uintptr_t hidePrompt = 0x630a50;
inline constexpr uintptr_t hudFor = 0x681660;
inline constexpr uintptr_t showNotice = 0x682770;
inline constexpr uintptr_t joinedCrew = 0x562050;
inline constexpr uintptr_t guestCopy = 0x4d4620;
inline constexpr uintptr_t pendingSave = 0x4d6360;
inline constexpr uintptr_t taskFaulted = 0x1aacef0;
inline constexpr uintptr_t lockerWaiting = 0x4d52e0;
inline constexpr uintptr_t restoringRendering = 0x4d4930;
inline constexpr uintptr_t recoveryBoxKilograms = 0x4279f0;
inline constexpr uintptr_t boxLookupInfo = 0x2a0c6b8;
inline constexpr uintptr_t tryGetBox = 0x153bd60;
inline constexpr uintptr_t position = 0x20a3280;
inline constexpr uintptr_t transform = 0x20864e0;
inline constexpr uintptr_t canisterReach = 0x358260;
inline constexpr uintptr_t storedStationKg = 0x4d7e30;
inline constexpr uintptr_t quoteStationCredit = 0x419de0;
inline constexpr uintptr_t commitStationCredit = 0x36ca60;
inline constexpr uintptr_t saleWorth = 0x451d00;
inline constexpr uintptr_t decimalAdd = 0x1a88470;
inline constexpr uintptr_t formatWalletBalance = 0x841160;
inline constexpr uintptr_t applyCrewBox = 0x32f930;
inline constexpr uintptr_t boxChanged = 0x51b2a0;
inline constexpr uintptr_t requestSave = 0x436ae0;
inline constexpr uintptr_t bindingKeys = 0x67ee90;
inline constexpr uintptr_t playKeyboard = 0x693e50;
inline constexpr uintptr_t keyboardItem = 0x1c37bc0;
inline constexpr uintptr_t bindingState = 0x67fb40;
inline constexpr uintptr_t usingGamepad = 0x694a50;
inline constexpr uintptr_t padLabel = 0x68c890;
inline constexpr uintptr_t frameCount = 0x209f580;
inline constexpr uintptr_t isFocused = 0x202dd50;
inline constexpr uintptr_t cursorLockState = 0x2076870;
inline constexpr uintptr_t timeScale = 0x209f720;
inline constexpr uintptr_t typing = 0x694780;
inline constexpr uintptr_t bindingPadPressed = 0x680500;
inline constexpr uintptr_t padPressed = 0x68cf30;
inline constexpr uintptr_t bindingPadHeld = 0x680480;
inline constexpr uintptr_t padHeld = 0x688c90;
inline constexpr uintptr_t padReleased = 0x68d820;
inline constexpr uintptr_t unscaledDeltaTime = 0x209f780;
// Restrict both shared hooks to the cargo box branch of Update.
inline constexpr uintptr_t afterBoxPrompt = storageUpdate + 0x694;
inline constexpr uintptr_t afterBoxPress = storageUpdate + 0x6b6;
} // namespace rva

// Byte offsets within the game's runtime objects.
namespace offset {
inline constexpr uintptr_t worldPickupBlocked = 0x11c8;
inline constexpr uintptr_t inventory = 0x28;
inline constexpr uintptr_t player = 0x20;
inline constexpr uintptr_t boxes = 0x1350;
inline constexpr uintptr_t boxId = 0x10;
inline constexpr uintptr_t boxPosition = 0x14;
inline constexpr uintptr_t cargo = 0x20;
inline constexpr uintptr_t arrayLength = 0x18;
inline constexpr uintptr_t arrayData = 0x20;
inline constexpr uintptr_t prompt = 0x40;
inline constexpr uintptr_t stringChars = 0x14;
inline constexpr uintptr_t stringLength = 0x10;
inline constexpr uintptr_t displayedKg = 0x58;
inline constexpr uintptr_t aimedBox = 0x50;
inline constexpr uintptr_t lastTitle = 0x70;
inline constexpr uintptr_t walker = 0x20;
inline constexpr uintptr_t world = 0x30;
inline constexpr uintptr_t walkerBlocked = 0xe1;
inline constexpr uintptr_t interactPad = 0x58;
} // namespace offset
} // namespace cargo_box

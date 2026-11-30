#include "config.h"

#include <iterator>

namespace pomodorolockcpp {

// Default settings.
const wchar_t kDefaultThemeId[] = L"paper";
const wchar_t kIgnoreError[] = L"can't save ignore words";
const bool kDefaultEnglishTask = true;
const bool kDefaultMcqTask = true;
const bool kDefaultJapaneseTask = true;
const bool kDefaultDumbbellTask = true;
const bool kDefaultSquatTask = false;
const bool kDefaultAlphabetTask = true;
const double kDefaultMasterVolume = 1.0;
const bool kDefaultChromeFreeze = false;
const bool kDefaultAutoStart = false;
const bool kDefaultAutoTheme = false;
const wchar_t kDefaultYoloDevice[] = L"gpu";

// Theme definitions: id, display name, description, palette.
const ThemeConfig kThemes[] = {
    {L"paper", L"Paper", L"Warm neutral paper",
     {RGB(0xfb, 0xfa, 0xf7), RGB(0x1f, 0x29, 0x37), L"Georgia", false}},
    {L"brutal", L"Brutal", L"High-contrast primary colors",
     {RGB(0xff, 0xf5, 0x9d), RGB(0, 0, 0), L"Arial Black", true}},
    {L"candy", L"Candy", L"Soft pink pastels",
     {RGB(0xff, 0xe4, 0xef), RGB(0x83, 0x18, 0x43), L"Comic Sans MS", false}},
    {L"glass", L"Glass", L"Frosted translucent panels",
     {RGB(0xe0, 0xf2, 0xfe), RGB(0x1e, 0x3a, 0x8a), L"Segoe UI", false}},
    {L"midnight", L"Midnight", L"Deep navy and cool accents",
     {RGB(0x1e, 0x29, 0x3b), RGB(0xe2, 0xe8, 0xf0), L"Georgia", false}},
    {L"notebook", L"Notebook", L"Lined notebook paper",
     {RGB(0xff, 0xfe, 0xf8), RGB(0x1e, 0x29, 0x3b), L"Segoe Print", false}},
    {L"sakura", L"Sakura", L"Cherry blossom pink",
     {RGB(0xff, 0xe3, 0xea), RGB(0x7f, 0x1d, 0x3a), L"Georgia", false}},
    {L"synthwave", L"Synthwave", L"Neon sunset glow",
     {RGB(0x2d, 0x1b, 0x4e), RGB(0xf5, 0xd0, 0xfe), L"Courier New", true}},
    {L"terminal", L"Terminal", L"Classic green screen",
     {RGB(0x04, 0x14, 0x0a), RGB(0x4a, 0xde, 0x80), L"Consolas", false}},
    {L"zen", L"Zen", L"Calm stone neutrals",
     {RGB(0xfa, 0xfa, 0xf9), RGB(0x44, 0x40, 0x3c), L"Georgia", false}},
};
const std::size_t kThemeCount = std::size(kThemes);

}  // namespace pomodorolockcpp

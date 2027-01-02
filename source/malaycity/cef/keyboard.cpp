// C++17, source/malaycity/cef/keyboard.cpp, semua platform. Lihat keyboard.h.
#include "keyboard.h"

#include "mc_samp.h"

namespace
{
struct Known
{
    uint16_t scancode;
    int number;
    const char *code, *key;  // key NULL = sama dengan code
};
const Known Named[] = {
    {40, 13, "Enter", nullptr},         {41, 27, "Escape", nullptr},        {42, 8, "Backspace", nullptr},      {43, 9, "Tab", nullptr},
    {44, 32, "Space", " "},             {57, 20, "CapsLock", nullptr},      {70, 44, "PrintScreen", nullptr},   {71, 145, "ScrollLock", nullptr},
    {72, 19, "Pause", nullptr},         {73, 45, "Insert", nullptr},        {74, 36, "Home", nullptr},          {75, 33, "PageUp", nullptr},
    {76, 46, "Delete", nullptr},        {77, 35, "End", nullptr},           {78, 34, "PageDown", nullptr},      {79, 39, "ArrowRight", nullptr},
    {80, 37, "ArrowLeft", nullptr},     {81, 40, "ArrowDown", nullptr},     {82, 38, "ArrowUp", nullptr},       {83, 144, "NumLock", nullptr},
    {84, 111, "NumpadDivide", "/"},     {85, 106, "NumpadMultiply", "*"},   {86, 109, "NumpadSubtract", "-"},   {87, 107, "NumpadAdd", "+"},
    {88, 13, "NumpadEnter", "Enter"},   {101, 93, "ContextMenu", nullptr},  {224, 17, "ControlLeft", "Control"}, {225, 16, "ShiftLeft", "Shift"},
    {226, 18, "AltLeft", "Alt"},        {227, 91, "MetaLeft", "Meta"},      {228, 17, "ControlRight", "Control"}, {229, 16, "ShiftRight", "Shift"},
    {230, 18, "AltRight", "Alt"},       {231, 92, "MetaRight", "Meta"},
};

// Kekunci tanda baca dan nombor pada susun atur US: tanda biasa, kemudian tanda dengan SHIFT
struct Sign
{
    uint16_t scancode;
    int number;
    const char *code;
    char plain, shifted;
};
const Sign Signs[] = {
    {45, 189, "Minus", '-', '_'},       {46, 187, "Equal", '=', '+'},      {47, 219, "BracketLeft", '[', '{'}, {48, 221, "BracketRight", ']', '}'},
    {49, 220, "Backslash", '\\', '|'},  {51, 186, "Semicolon", ';', ':'},  {52, 222, "Quote", '\'', '"'},      {53, 192, "Backquote", '`', '~'},
    {54, 188, "Comma", ',', '<'},       {55, 190, "Period", '.', '>'},     {56, 191, "Slash", '/', '?'},       {100, 226, "IntlBackslash", '\\', '|'},
};
const char ShiftedDigits[] = ")!@#$%^&*(";

// Pad nombor: NUM LOCK padam = anak panah dan kawannya
const struct
{
    const char *key;
    int number;
} PadWithoutNumbers[] = {{"Insert", 45}, {"End", 35},        {"ArrowDown", 40}, {"PageDown", 34}, {"ArrowLeft", 37},
                         {"Clear", 12},  {"ArrowRight", 39}, {"Home", 36},      {"ArrowUp", 38},  {"PageUp", 33}};

std::string letter(uint32_t c)
{
    std::string out;
    if (c < 0x80)
        out += (char)c;
    else if (c < 0x800)
        (out += (char)(0xC0 | c >> 6)) += (char)(0x80 | (c & 0x3F));
    else
        ((out += (char)(0xE0 | (c >> 12 & 0xF))) += (char)(0x80 | (c >> 6 & 0x3F))) += (char)(0x80 | (c & 0x3F));
    return out;
}
}  // namespace

namespace malaycity
{
PageKey page_key(const mcsamp::ExtensionKey &k)
{
    const bool shift = k.held & MC_HELD_SHIFT, numbers = k.held & MC_HELD_NUM;
    const uint16_t at = k.scancode;
    PageKey out;
    if (at >= 4 && at <= 29)
    {
        // huruf ikut susun atur pemain (AZERTY: kekunci KeyQ menulis "a"), tempatnya tetap
        const char place = (char)('A' + at - 4);
        uint32_t c = k.symbol ? k.symbol : (uint32_t)(place + 0x20);
        out.code = std::string("Key") + place;
        out.number = c >= 'a' && c <= 'z' ? (int)c - 0x20 : place;
        if (c >= 'a' && c <= 'z' && shift != ((k.held & MC_HELD_CAPS) != 0))
            c -= 0x20;
        out.key = letter(c);
        return out;
    }
    if (at >= 30 && at <= 39)
    {
        const int digit = (at - 29) % 10;
        out.code = "Digit" + std::to_string(digit);
        out.number = '0' + digit;
        out.key = shift ? ShiftedDigits[digit] : (char)('0' + digit);
        return out;
    }
    if ((at >= 58 && at <= 69) || (at >= 104 && at <= 115))
    {
        const int n = at <= 69 ? at - 57 : at - 91;
        out.key = out.code = "F" + std::to_string(n);
        out.number = 111 + n;
        return out;
    }
    if ((at >= 89 && at <= 98) || at == 99)
    {
        const bool dot = at == 99;
        const int digit = dot ? 0 : (at - 88) % 10;
        out.code = dot ? "NumpadDecimal" : "Numpad" + std::to_string(digit);
        if (numbers)
        {
            out.key = dot ? '.' : (char)('0' + digit);
            out.number = dot ? 110 : 96 + digit;
        }
        else
        {
            out.key = dot ? "Delete" : PadWithoutNumbers[digit].key;
            out.number = dot ? 46 : PadWithoutNumbers[digit].number;
        }
        return out;
    }
    for (const Known &n : Named)
        if (n.scancode == at)
            return {n.key ? n.key : n.code, n.code, n.number};
    for (const Sign &s : Signs)
        if (s.scancode == at)
            return {std::string(1, shift ? s.shifted : s.plain), s.code, s.number};
    return out;
}
}  // namespace malaycity

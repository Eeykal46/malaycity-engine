// C++17, source/malaycity/cef/keyboard.h, semua platform.
// Kekunci papan kekunci dalam bahasa halaman web (KeyboardEvent): untuk halaman yang mendengar kekunci tanpa memegang fokus.
#pragma once

#include "extension.h"

#include <string>

namespace malaycity
{
struct PageKey
{
    std::string key;   // KeyboardEvent.key: "a", "A", "Enter", "ArrowUp"
    std::string code;  // KeyboardEvent.code: "KeyA", "Digit2", "ShiftLeft"
    int number = 0;    // KeyboardEvent.keyCode dan which, kod kekunci maya Windows
};

// number 0 = kekunci yang pelayar pun tak kenal
PageKey page_key(const mcsamp::ExtensionKey &key);
}  // namespace malaycity

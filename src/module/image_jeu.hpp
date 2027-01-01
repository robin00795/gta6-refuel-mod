#pragma once
// Where the game is: the program itself, or loaded at 0x140000000 by cnf.exe (CNF).
#include <windows.h>
#include <cstdint>
static uint8_t*image_jeu(){static uint8_t*r=GetModuleHandleW(L"cnf.exe")?(uint8_t*)0x140000000ull:(uint8_t*)GetModuleHandleW(nullptr);return r;}

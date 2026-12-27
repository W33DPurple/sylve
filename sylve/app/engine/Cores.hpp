#pragma once
#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include <windows.h>
#include <vector>
namespace appeng {
std::vector<ULONG> fastCpuSets();
}
#endif

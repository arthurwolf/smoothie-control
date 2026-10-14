#pragma once
#include <cwctype>
// Test substitute for FatFs Unicode case folding. ASCII collision semantics
// are exercised here; full FatFs Unicode behavior requires SDK qualification.
inline unsigned ff_wtoupper(unsigned value){return std::towupper(value);}

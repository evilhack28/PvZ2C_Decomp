//
//  bad_alloc.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-30.
//  Based on libsupc++ (GCC 4.9, GPL v3 with GCC Runtime Library Exception).
//

#include <new>

std::bad_alloc::~bad_alloc() _GLIBCXX_USE_NOEXCEPT { }

const char*
std::bad_alloc::what() const _GLIBCXX_USE_NOEXCEPT
{
  return "std::bad_alloc";
}

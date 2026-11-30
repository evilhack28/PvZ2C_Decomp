//
//  bad_cast.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-30.
//  Based on libsupc++ (GCC 4.9, GPL v3 with GCC Runtime Library Exception).
//

#include <typeinfo>

namespace std
{

bad_cast::~bad_cast() _GLIBCXX_USE_NOEXCEPT { }

const char*
bad_cast::what() const _GLIBCXX_USE_NOEXCEPT
{ return "std::bad_cast"; }

} // namespace std

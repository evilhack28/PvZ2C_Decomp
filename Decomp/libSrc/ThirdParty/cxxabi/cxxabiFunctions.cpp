//
//  cxxabiFunctions.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-30.
//  Based on libsupc++ eh_terminate.cc (GCC 4.9, GPL v3 with GCC Runtime Library Exception).
//

#include "typeinfo"
#include "exception"
#include <cstdlib>
#include "libsupc++/unwind-cxx.h"
#include <bits/exception_defines.h>

using namespace __cxxabiv1;

void
__cxxabiv1::__terminate (std::terminate_handler handler) throw ()
{
  __try 
    {
      handler ();
      std::abort ();
    } 
  __catch(...) 
    { std::abort (); }
}

void
__cxxabiv1::__unexpected (std::unexpected_handler handler)
{
  handler();
  std::terminate ();
}

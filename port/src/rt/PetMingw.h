// Compiled first (-include) when the runtime is built with MinGW (GCC): the original uses the macro of Visual C++ (_M_IX86) for the
// inline assembler of the 8087 in MSVC syntax; GCC takes the portable code instead.
#if defined(__MINGW32__)
#include <stddef.h>
#ifdef _M_IX86
#undef _M_IX86
#endif
#endif

// The Windows API for the editor on systems that have none (Linux, Android).  On Windows the real <windows.h> is used.
// Types here are the ones of the 32 bit Windows (LONG and DWORD are 32 bit), whatever the size of the pointer.
#ifndef WINSHIM_H
#define WINSHIM_H

#include "../rt/PetBase.h"

#ifndef PET_NO_WINSHIM_TYPES
#include "WinTypes.h"
#include "WinConsts.h"
#include "WinDecl.h"
#include "WinMacros.h"
#include "WinExtra.h"
#include "WinApi.h"
#endif

#endif

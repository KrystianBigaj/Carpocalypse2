#ifndef __MACMEMORY__
#define __MACMEMORY__

#include "c2_hooks.h"
#include "MacTypes.h"

extern OSErr C2_HOOK_CDECL MemError(void);

extern Handle C2_HOOK_CDECL NewHandle(long byteCount);

extern void C2_HOOK_CDECL HLock(Handle h);

extern void C2_HOOK_CDECL MoveHHi(Handle h);

extern void C2_HOOK_CDECL DisposeHandle(Handle h);

#endif /* __MACMEMORY__ */

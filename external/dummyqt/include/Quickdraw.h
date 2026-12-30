#ifndef __QUICKDRAW__
#define __QUICKDRAW__

#include "MacTypes.h"

enum {
    RGBDirect                     = 16,
};

#ifdef _MSC_VER
#pragma pack(push, 2)
#endif
typedef struct PixMap {
    Ptr                 baseAddr;
    short               rowBytes;
    Rect                bounds;
    short               pmVersion;
    short               packType;
    int32_t             packSize;
    int32_t             hRes;
    int32_t             vRes;
    short               pixelType;
    short               pixelSize;
    short               cmpCount;
    short               cmpSize;
    int32_t             planeBytes;
    Handle              pmTable;
    int32_t             pmReserved;
}
#if defined(__GNUC__) && !defined(_MSC_VER)
__attribute__((packed))
#endif
PixMap;
#ifdef _MSC_VER
#pragma pack(pop)
#endif

typedef PixMap *                  PixMapPtr;
typedef PixMapPtr *               PixMapHandle;
typedef struct ColorTable **      CTabHandle;

#endif /* __QUICKDRAW__ */

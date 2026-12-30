#ifndef __IMAGECOOMPRESSION__
#define __IMAGECOOMPRESSION__

#include "c2_hooks.h"
#include "ConditionalMacros.h"
#include "MacTypes.h"
#include "Quickdraw.h"

typedef long                            ImageSequence;
typedef OSType                          CodecType;
typedef unsigned long                   CodecQ;
typedef unsigned short                  CodecFlags;
typedef struct ComponentRecord *        CompressorComponent;
typedef struct ICMCompletionProcRecord *ICMCompletionProcRecordPtr;

enum {
    kAnimationCodecType                 = FOUR_CHAR_CODE('r', 'l', 'e', ' '),
    kVideoCodecType                     = FOUR_CHAR_CODE('r', 'p', 'z', 'a'),
    kJPEGCodecType                      = FOUR_CHAR_CODE('j', 'p', 'e', 'g'),
    kRawCodecType                       = FOUR_CHAR_CODE('r', 'a', 'w', ' '),
};

enum {
    codecNormalQuality                  = 0x200,
};

enum {
    codecFlagUpdatePreviousComp         = 1 << 6,
    codecFlagForceKeyFrame              = 1 << 7,
};

enum {
    noCodecErr                          = -8961,
    codecErr                            = -8960,
};

#define bestFidelityCodec               ((CompressorComponent)-2)

#ifdef _MSC_VER
#pragma pack(push, 2)
#endif
typedef struct ImageDescription {
    int32_t             idSize;
    uint32_t            cType;
    int32_t             resvd1;
    short               resvd2;
    short               dataRefIndex;
    short               version;
    short               revisionLevel;
    int32_t             vendor;
    uint32_t            temporalQuality;
    uint32_t            spatialQuality;
    short               width;
    short               height;
    int32_t             hRes;
    int32_t             vRes;
    int32_t             dataSize;
    short               frameCount;
    unsigned char       name[32];
    short               depth;
    short               clutID;
}
#if defined(__GNUC__) && !defined(_MSC_VER)
__attribute__((packed))
#endif
ImageDescription;
#ifdef _MSC_VER
#pragma pack(pop)
#endif

typedef ImageDescription *              ImageDescriptionPtr;
typedef ImageDescriptionPtr *           ImageDescriptionHandle;

extern OSErr C2_HOOK_CDECL GetMaxCompressionSize(
    PixMapHandle        src,
    const Rect *        srcRect,
    short               colorDepth,
    CodecQ              quality,
    CodecType           cType,
    CompressorComponent codec,
    long *              size);

extern OSErr C2_HOOK_CDECL CompressSequenceBegin(
    ImageSequence *     seqID,
    PixMapHandle        src,
    PixMapHandle        prev,
    const Rect *        srcRect,
    const Rect *        prevRect,
    short               colorDepth,
    CodecType           cType,
    CompressorComponent codec,
    CodecQ              spatialQuality,
    CodecQ              temporalQuality,
    long                keyFrameRate,
    CTabHandle          ctable,
    CodecFlags          flags,
    ImageDescriptionHandle desc);

extern OSErr C2_HOOK_CDECL CompressSequenceFrame(
    ImageSequence       seqID,
    PixMapHandle        src,
    const Rect *        srcRect,
    CodecFlags          flags,
    Ptr                 data,
    long *              dataSize,
    UInt8 *             similarity,
    ICMCompletionProcRecordPtr asyncCompletionProc);

extern OSErr C2_HOOK_CDECL CDSequenceEnd(ImageSequence seqID);

#endif /* __IMAGECOOMPRESSION__ */

/*
 * QuickTime for Windows, as the matching build needs it: the functions only pass
 * the call on to the library of Apple. The port has its own ones in quicktime.c.
 */
#include "QTML.h"

#include "Files.h"
#include "MacTypes.h"
#include "Movies.h"
#include "TextUtils.h"
#include "ToolUtils.h"

#include "c2_hooks.h"

#include <windows.h>

extern char gMatchString_0067370c[];

typedef void (C2_HOOK_CDECL *tQuickTime_trap_cbfn)(void);

#define QUICKTIME_TRAP(SELECTOR)                        \
    __asm mov eax, dword ptr [gQuickTime_trap_callback] \
    __asm or eax, eax                                   \
    __asm je no_callback                                \
    __asm call dword ptr [gQuickTime_trap_callback]     \
    __asm no_callback:                                  \
    __asm mov eax, SELECTOR                             \
    __asm jmp dword ptr [gQuickTime_trap_dispatcher]

// FUNCTION: CARMA2_HW 0x005756e0
C2_NAKED static void C2_HOOK_CDECL QuickTime_default_dispatcher(void) {
    __asm {
        mov ax, 0xf7d1
        ret
    }
}

// GLOBAL: CARMA2_HW 0x006736a8
tQuickTime_trap_cbfn gQuickTime_trap_callback = NULL;

// GLOBAL: CARMA2_HW 0x006736b0
HMODULE gQuickTime_module;

// GLOBAL: CARMA2_HW 0x006736b4
tQuickTime_trap_cbfn gQuickTime_trap_dispatcher = QuickTime_default_dispatcher;

// GLOBAL: CARMA2_HW 0x006736b8
FARPROC gQuickTime_call_component;

// GLOBAL: CARMA2_HW 0x006736bc
FARPROC gQuickTime_call_component_with_storage;

// FUNCTION: CARMA2_HW 0x005757d0
C2_NAKED void* C2_HOOK_CDECL LoadQuickTimeModule(void) {
    __asm {
            sub esp, 0x104
            push esi
            push edi
            xor esi, esi
            push offset gMatchString_0067370c
            _emit 0xff
        _emit 0x15
        _emit 0x98
        _emit 0x90
        _emit 0x58
        _emit 0x00
            test eax, eax
            je L00575818
            lea ecx, [esp + 8]
            push 0x104
            push ecx
            _emit 0x8b
        _emit 0x3d
        _emit 0x7c
        _emit 0x91
        _emit 0x58
        _emit 0x00
            push eax
            call edi
            test eax, eax
            je L0057581e
            lea eax, [esp + 8]
            push eax
            _emit 0xff
        _emit 0x15
        _emit 0xa8
        _emit 0x91
        _emit 0x58
        _emit 0x00
            mov esi, eax
            pop edi
            mov eax, esi
            pop esi
            add esp, 0x104
            ret
    L00575818:
            _emit 0x8b
        _emit 0x3d
        _emit 0x7c
        _emit 0x91
        _emit 0x58
        _emit 0x00
    L0057581e:
            lea eax, [esp + 8]
            push 0x104
            push eax
            push 0
            call edi
            test eax, eax
            je L005758b5
            lea edi, [esp + 8]
            mov ecx, 0xffffffff
            sub eax, eax
            repne scasb
            not ecx
            lea eax, [esp + 8]
            lea ecx, [esp + ecx + 6]
            cmp ecx, eax
            jb L00575862
    L0057584f:
            mov al, byte ptr [ecx]
            cmp al, 0x5c
            je L00575862
            cmp al, 0x2f
            je L00575862
            dec ecx
            lea eax, [esp + 8]
            cmp ecx, eax
            jae L0057584f
    L00575862:
            lea eax, [esp + 8]
            cmp ecx, eax
            jb L005758b5
            mov edi, offset gMatchString_0067370c
            sub eax, eax
            mov byte ptr [ecx + 1], 0
            mov ecx, 0xffffffff
            repne scasb
            not ecx
            sub edi, ecx
            mov edx, ecx
            mov esi, edi
            mov ecx, 0xffffffff
            lea edi, [esp + 8]
            sub eax, eax
            repne scasb
            dec edi
            mov ecx, edx
            shr ecx, 2
            rep movsd
            mov ecx, edx
            and ecx, 3
            rep movsb
            lea eax, [esp + 8]
            push eax
            _emit 0xff
        _emit 0x15
        _emit 0xa8
        _emit 0x91
        _emit 0x58
        _emit 0x00
            mov esi, eax
            test esi, esi
            jne L0057593a
    L005758b5:
            lea eax, [esp + 8]
            push 0x104
            push eax
            _emit 0xff
        _emit 0x15
        _emit 0x14
        _emit 0x91
        _emit 0x58
        _emit 0x00
            test eax, eax
            je L0057593a
            mov edi, 0x662528
            mov ecx, 0xffffffff
            sub eax, eax
            repne scasb
            not ecx
            sub edi, ecx
            mov edx, ecx
            mov esi, edi
            mov ecx, 0xffffffff
            lea edi, [esp + 8]
            sub eax, eax
            repne scasb
            dec edi
            mov ecx, edx
            shr ecx, 2
            rep movsd
            mov ecx, edx
            and ecx, 3
            rep movsb
            mov edi, offset gMatchString_0067370c
            mov ecx, 0xffffffff
            sub eax, eax
            repne scasb
            not ecx
            sub edi, ecx
            mov edx, ecx
            mov esi, edi
            mov ecx, 0xffffffff
            lea edi, [esp + 8]
            sub eax, eax
            repne scasb
            dec edi
            mov ecx, edx
            shr ecx, 2
            rep movsd
            mov ecx, edx
            and ecx, 3
            rep movsb
            lea eax, [esp + 8]
            push eax
            _emit 0xff
        _emit 0x15
        _emit 0xa8
        _emit 0x91
        _emit 0x58
        _emit 0x00
            mov esi, eax
    L0057593a:
            mov eax, esi
            pop edi
            pop esi
            add esp, 0x104
            ret
    }
}

// FUNCTION: CARMA2_HW 0x00575730
void C2_NAKED C2_HOOK_CDECL FUN_00575730(void) {
    __asm {
            push esi
            mov eax, dword ptr [gQuickTime_module]
            push edi
            xor esi, esi
            cmp eax, esi
            jne L00575750
            call LoadQuickTimeModule
            mov dword ptr [gQuickTime_module], eax
            test eax, eax
            je L005757c3
            mov esi, 1
    L00575750:
            push 0x6736e8
            _emit 0x8b
        _emit 0x3d
        _emit 0xa4
        _emit 0x91
        _emit 0x58
        _emit 0x00
            push eax
            mov dword ptr [gQuickTime_module], eax
            call edi
            mov dword ptr [gQuickTime_call_component_with_storage], eax
            test eax, eax
            je L005757a9
            push 0x6736d8
            mov eax, dword ptr [gQuickTime_module]
            push eax
            call edi
            mov dword ptr [gQuickTime_call_component], eax
            test eax, eax
            mov eax, dword ptr [gQuickTime_module]
            je L005757ae
            push 0x6736c0
            push eax
            call edi
            mov dword ptr [gQuickTime_trap_dispatcher], eax
            test eax, eax
            mov eax, dword ptr [gQuickTime_module]
            je L005757ae
            mov dword ptr [gQuickTime_trap_callback], 0
            jmp L005757ae
    L005757a9:
            mov eax, dword ptr [gQuickTime_module]
    L005757ae:
            test esi, esi
            je L005757c3
            push eax
            _emit 0xff
        _emit 0x15
        _emit 0x18
        _emit 0x91
        _emit 0x58
        _emit 0x00
            mov dword ptr [gQuickTime_module], 0
    L005757c3:
            pop edi
            pop esi
            ret
    }
}

// STUB: CARMA2_HW 0x00575950
OSErr C2_HOOK_CDECL InitializeQTML(long flag) {
    (void)flag;
    return (OSErr)0xf7d3;
}

// FUNCTION: CARMA2_HW 0x0056a8e0
C2_NAKED OSErr C2_HOOK_CDECL EnterMovies(void) {
    QUICKTIME_TRAP(0x20001)
}

// FUNCTION: CARMA2_HW 0x0056a900
C2_NAKED OSErr C2_HOOK_CDECL ExitMovies(void) {
    QUICKTIME_TRAP(0x20002)
}

// FUNCTION: CARMA2_HW 0x0056a920
C2_NAKED OSErr C2_HOOK_CDECL GetMoviesError(void) {
    QUICKTIME_TRAP(0x20003)
}

// FUNCTION: CARMA2_HW 0x0056a940
C2_NAKED OSErr C2_HOOK_CDECL GetMoviesStickyError(void) {
    QUICKTIME_TRAP(0x20004)
}

// FUNCTION: CARMA2_HW 0x0056abe0
C2_NAKED void C2_HOOK_CDECL DisposeMovie(Movie theMovie) {
    QUICKTIME_TRAP(0x20023)
}

// FUNCTION: CARMA2_HW 0x0056ac00
C2_NAKED unsigned int C2_HOOK_CDECL FUN_0056ac00(void) {
    QUICKTIME_TRAP(0x20026)
}

// FUNCTION: CARMA2_HW 0x0056b240
C2_NAKED TimeValue C2_HOOK_CDECL GetMediaDuration(Media theMedia) {
    QUICKTIME_TRAP(0x2006a)
}

// FUNCTION: CARMA2_HW 0x0056b260
C2_NAKED unsigned int C2_HOOK_CDECL FUN_0056b260(void) {
    QUICKTIME_TRAP(0x2006b)
}

// FUNCTION: CARMA2_HW 0x0056b340
C2_NAKED OSErr C2_HOOK_CDECL BeginMediaEdits(Media theMedia) {
    QUICKTIME_TRAP(0x20072)
}

// FUNCTION: CARMA2_HW 0x0056b360
C2_NAKED OSErr C2_HOOK_CDECL EndMediaEdits(Media theMedia) {
    QUICKTIME_TRAP(0x20073)
}

// FUNCTION: CARMA2_HW 0x0056b380
C2_NAKED unsigned int C2_HOOK_CDECL FUN_0056b380(void) {
    QUICKTIME_TRAP(0x20074)
}

// FUNCTION: CARMA2_HW 0x0056b440
C2_NAKED OSErr C2_HOOK_CDECL AddMediaSample(Media theMedia, Handle dataIn, long inOffset, unsigned long size, TimeValue durationPerSample, ImageDescriptionHandle sampleDescriptionH, long numberOfSamples, short sampleFlags, TimeValue* sampleTime) {
    QUICKTIME_TRAP(0x2007c)
}

// FUNCTION: CARMA2_HW 0x0056b460
C2_NAKED unsigned int C2_HOOK_CDECL FUN_0056b460(void) {
    QUICKTIME_TRAP(0x2007d)
}

// FUNCTION: CARMA2_HW 0x0056baa0
C2_NAKED OSErr C2_HOOK_CDECL CloseMovieFile(short resRefNum) {
    QUICKTIME_TRAP(0x200d5)
}

// FUNCTION: CARMA2_HW 0x0056bac0
C2_NAKED unsigned int C2_HOOK_CDECL FUN_0056bac0(void) {
    QUICKTIME_TRAP(0x200d7)
}

// FUNCTION: CARMA2_HW 0x0056c600
C2_NAKED OSErr C2_HOOK_CDECL InsertMediaIntoTrack(Track theTrack, TimeValue trackStart, TimeValue mediaTime, TimeValue mediaDuration, Fixed mediaRate) {
    QUICKTIME_TRAP(0x20183)
}

// FUNCTION: CARMA2_HW 0x0056c620
C2_NAKED unsigned int C2_HOOK_CDECL FUN_0056c620(void) {
    QUICKTIME_TRAP(0x20187)
}

// FUNCTION: CARMA2_HW 0x0056c640
C2_NAKED Track C2_HOOK_CDECL NewMovieTrack(Movie theMovie, Fixed width, Fixed height, short trackVolume) {
    QUICKTIME_TRAP(0x20188)
}

// FUNCTION: CARMA2_HW 0x0056c660
C2_NAKED unsigned int C2_HOOK_CDECL FUN_0056c660(void) {
    QUICKTIME_TRAP(0x2018a)
}

// FUNCTION: CARMA2_HW 0x0056c6e0
C2_NAKED Media C2_HOOK_CDECL NewTrackMedia(Track theTrack, OSType mediaType, long timeScale, Handle dataRef, OSType dataRefType) {
    QUICKTIME_TRAP(0x2018e)
}

// FUNCTION: CARMA2_HW 0x0056c700
C2_NAKED unsigned int C2_HOOK_CDECL FUN_0056c700(void) {
    QUICKTIME_TRAP(0x20190)
}

// FUNCTION: CARMA2_HW 0x0056c720
C2_NAKED OSErr C2_HOOK_CDECL CreateMovieFile(const FSSpec* fileSpec, OSType creator, ScriptCode scriptTag, long createMovieFileFlags, short* resRefNum, Movie* newmovie) {
    QUICKTIME_TRAP(0x20191)
}

// FUNCTION: CARMA2_HW 0x0056c740
C2_NAKED unsigned int C2_HOOK_CDECL FUN_0056c740(void) {
    QUICKTIME_TRAP(0x20192)
}

// FUNCTION: CARMA2_HW 0x0056c800
C2_NAKED Movie C2_HOOK_CDECL FlattenMovieData(Movie theMovie, long movieFlattenFlags, const FSSpec* theFile, OSType creator, ScriptCode scriptTag, long createMovieFileFlags) {
    QUICKTIME_TRAP(0x2019c)
}

// FUNCTION: CARMA2_HW 0x0056c820
C2_NAKED unsigned int C2_HOOK_CDECL FUN_0056c820(void) {
    QUICKTIME_TRAP(0x2019e)
}

// FUNCTION: CARMA2_HW 0x0056d7e0
C2_NAKED OSErr C2_HOOK_CDECL GetMaxCompressionSize(PixMapHandle src, const Rect* srcRect, short colorDepth, CodecQ quality, CodecType cType, CompressorComponent codec, long* size) {
    QUICKTIME_TRAP(0x30004)
}

// FUNCTION: CARMA2_HW 0x0056d800
C2_NAKED unsigned int C2_HOOK_CDECL FUN_0056d800(void) {
    QUICKTIME_TRAP(0x30005)
}

// FUNCTION: CARMA2_HW 0x0056d8a0
C2_NAKED OSErr C2_HOOK_CDECL CompressSequenceBegin(ImageSequence* seqID, PixMapHandle src, PixMapHandle prev, const Rect* srcRect, const Rect* prevRect, short colorDepth, CodecType cType, CompressorComponent codec, CodecQ spatialQuality, CodecQ temporalQuality, long keyFrameRate, CTabHandle ctable, CodecFlags flags, ImageDescriptionHandle desc) {
    QUICKTIME_TRAP(0x3000a)
}

// FUNCTION: CARMA2_HW 0x0056d8c0
C2_NAKED OSErr C2_HOOK_CDECL CompressSequenceFrame(ImageSequence seqID, PixMapHandle src, const Rect* srcRect, CodecFlags flags, Ptr data, long* dataSize, UInt8* similarity, ICMCompletionProcRecordPtr asyncCompletionProc) {
    QUICKTIME_TRAP(0x3000b)
}

// FUNCTION: CARMA2_HW 0x0056d8e0
C2_NAKED unsigned int C2_HOOK_CDECL FUN_0056d8e0(void) {
    QUICKTIME_TRAP(0x3000c)
}

// FUNCTION: CARMA2_HW 0x0056dac0
C2_NAKED OSErr C2_HOOK_CDECL CDSequenceEnd(ImageSequence seqID) {
    QUICKTIME_TRAP(0x3001b)
}

// FUNCTION: CARMA2_HW 0x0056dae0
C2_NAKED unsigned int C2_HOOK_CDECL FUN_0056dae0(void) {
    QUICKTIME_TRAP(0x3001c)
}

// FUNCTION: CARMA2_HW 0x0056e760
C2_NAKED unsigned int C2_HOOK_CDECL FUN_0056e760(void) {
    QUICKTIME_TRAP(0x1d0008)
}

// FUNCTION: CARMA2_HW 0x0056e780
C2_NAKED unsigned int C2_HOOK_CDECL FUN_0056e780(void) {
    QUICKTIME_TRAP(0x1d0009)
}

// FUNCTION: CARMA2_HW 0x0056fde0
C2_NAKED Fixed C2_HOOK_CDECL FixRatio(short numer, short denom) {
    QUICKTIME_TRAP(0x100001)
}

// FUNCTION: CARMA2_HW 0x0056fe00
C2_NAKED void C2_HOOK_CDECL FUN_0056fe00(void) {
    QUICKTIME_TRAP(0x100002)
}

// FUNCTION: CARMA2_HW 0x005705c0
C2_NAKED OSErr C2_HOOK_CDECL MemError(void) {
    QUICKTIME_TRAP(0x150006)
}

// FUNCTION: CARMA2_HW 0x005705e0
C2_NAKED void C2_HOOK_CDECL FUN_005705e0(void) {
    QUICKTIME_TRAP(0x150007)
}

// FUNCTION: CARMA2_HW 0x00570600
C2_NAKED Handle C2_HOOK_CDECL NewHandle(long byteCount) {
    QUICKTIME_TRAP(0x150008)
}

// FUNCTION: CARMA2_HW 0x00570620
C2_NAKED void C2_HOOK_CDECL FUN_00570620(void) {
    QUICKTIME_TRAP(0x150009)
}

// FUNCTION: CARMA2_HW 0x005707e0
C2_NAKED void C2_HOOK_CDECL HLock(Handle h) {
    QUICKTIME_TRAP(0x150019)
}

// FUNCTION: CARMA2_HW 0x00570800
C2_NAKED void C2_HOOK_CDECL FUN_00570800(void) {
    QUICKTIME_TRAP(0x15001a)
}

// FUNCTION: CARMA2_HW 0x00570a40
C2_NAKED void C2_HOOK_CDECL MoveHHi(Handle h) {
    QUICKTIME_TRAP(0x15002e)
}

// FUNCTION: CARMA2_HW 0x00570a60
C2_NAKED void C2_HOOK_CDECL FUN_00570a60(void) {
    QUICKTIME_TRAP(0x15002f)
}

// FUNCTION: CARMA2_HW 0x00570ac0
C2_NAKED void C2_HOOK_CDECL DisposeHandle(Handle h) {
    QUICKTIME_TRAP(0x150032)
}

// FUNCTION: CARMA2_HW 0x00570ae0
C2_NAKED void C2_HOOK_CDECL FUN_00570ae0(void) {
    QUICKTIME_TRAP(0x150033)
}

// FUNCTION: CARMA2_HW 0x00575340
C2_NAKED StringPtr C2_HOOK_CDECL c2pstr(char* aStr) {
    QUICKTIME_TRAP(0x280017)
}

// FUNCTION: CARMA2_HW 0x00575360
C2_NAKED unsigned int C2_HOOK_CDECL FUN_00575360(void) {
    QUICKTIME_TRAP(0x280018)
}

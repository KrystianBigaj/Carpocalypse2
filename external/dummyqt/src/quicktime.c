/*
 * The part of QuickTime that the game needs to save an action replay as a movie.
 *
 * The original uses Apple's QuickTime for Windows, which is not available any
 * more. The functions here have the same names and parameters. They write a
 * QuickTime movie with one video track. The samples go to the file of the
 * movie; FlattenMovieData makes the final file, which every player can read.
 */
#include "Movies.h"
#include "QTML.h"
#include "TextUtils.h"
#include "ToolUtils.h"

#include "qtcodec.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    memFullErr = -108,
    paramErr = -50,
    ioErr = -36,
    invalidMovie = -2010,
};

#define MOVIE_FILE_REF 1
#define MAX_MOVIE_BYTES 0xf0000000u /* The file has 32-bit offsets */

typedef struct Sample {
    uint32_t size;
    uint32_t duration;
} Sample;

struct MediaType {
    ImageDescription description;
    Sample* samples;
    int count_samples;
    int capacity_samples;
    long time_scale;
    TimeValue duration;
};

struct TrackType {
    Fixed width;
    Fixed height;
    TimeValue duration;
    Media media;
};

struct MovieType {
    FILE* file;
    uint32_t size;
    Track track;
};

/* A handle is a pointer to the pointer in front of the block. */
typedef struct Block {
    Ptr data;
    long size;
} Block;

typedef struct Atom {
    unsigned char* data;
    size_t size;
    size_t capacity;
    OSErr err;
} Atom;

static OSErr gMovies_error;
static OSErr gMem_error;
static Movie gOpen_movie; /* The movie whose file is open */

/* ------------------------------------------------------------- memory --- */

OSErr C2_HOOK_CDECL MemError(void) {
    return gMem_error;
}

Handle C2_HOOK_CDECL NewHandle(long byteCount) {
    Block* block = calloc(1, sizeof(Block));

    gMem_error = memFullErr;
    if (block == NULL)
        return NULL;
    block->data = calloc(1, byteCount > 0 ? byteCount : 1);
    if (block->data == NULL) {
        free(block);
        return NULL;
    }
    block->size = byteCount;
    gMem_error = noErr;
    return &block->data;
}

void C2_HOOK_CDECL DisposeHandle(Handle h) {
    if (h != NULL) {
        free(*h);
        free(h);
    }
}

/* Blocks never move here. */
void C2_HOOK_CDECL HLock(Handle h) {
    (void)h;
}

void C2_HOOK_CDECL MoveHHi(Handle h) {
    (void)h;
}

static OSErr SetHandleSize(Handle h, long size) {
    Block* block = (Block*)h;
    Ptr data = realloc(block->data, size);

    if (data == NULL)
        return memFullErr;
    if (size > block->size)
        memset(data + block->size, 0, size - block->size);
    block->data = data;
    block->size = size;
    return noErr;
}

/* ------------------------------------------------------------- basics --- */

OSErr C2_HOOK_CDECL InitializeQTML(long flag) {
    (void)flag;
    return noErr;
}

OSErr C2_HOOK_CDECL EnterMovies(void) {
    return noErr;
}

OSErr C2_HOOK_CDECL GetMoviesError(void) {
    return gMovies_error;
}

Fixed C2_HOOK_CDECL FixRatio(short numer, short denom) {
    return denom != 0 ? (Fixed)((int64_t)numer * 0x10000 / denom) : 0x7fffffff;
}

StringPtr C2_HOOK_CDECL c2pstr(char* aStr) {
    size_t length = strlen(aStr);

    if (length > 255)
        length = 255;
    memmove(aStr + 1, aStr, length);
    aStr[0] = (char)length;
    return (StringPtr)aStr;
}

static void GetPath(const FSSpec* file, char* path) {
    size_t length = (unsigned char)file->name[0];

    memcpy(path, file->name + 1, length);
    path[length] = '\0';
}

/* -------------------------------------------------------------- movie --- */

OSErr C2_HOOK_CDECL CreateMovieFile(const FSSpec* fileSpec, OSType creator, ScriptCode scriptTag, long createMovieFileFlags, short* resRefNum, Movie* newmovie) {
    char path[256];
    Movie movie;

    (void)creator;
    (void)scriptTag;
    (void)createMovieFileFlags;
    *resRefNum = 0;
    *newmovie = NULL;
    if (gOpen_movie != NULL)
        return paramErr;
    movie = (Movie)NewHandle(sizeof(struct MovieType));
    if (movie == NULL)
        return memFullErr;
    GetPath(fileSpec, path);
    (*movie)->file = fopen(path, "wb+");
    if ((*movie)->file == NULL) {
        DisposeHandle((Handle)movie);
        return ioErr;
    }
    gOpen_movie = movie;
    *resRefNum = MOVIE_FILE_REF;
    *newmovie = movie;
    return noErr;
}

OSErr C2_HOOK_CDECL CloseMovieFile(short resRefNum) {
    /* The samples are still needed: DisposeMovie closes the file. */
    return resRefNum == MOVIE_FILE_REF ? noErr : paramErr;
}

void C2_HOOK_CDECL DisposeMovie(Movie theMovie) {
    Track track;

    if (theMovie == NULL)
        return;
    track = (*theMovie)->track;
    if (track != NULL) {
        Media media = (*track)->media;

        if (media != NULL) {
            free((*media)->samples);
            DisposeHandle((Handle)media);
        }
        DisposeHandle((Handle)track);
    }
    if ((*theMovie)->file != NULL)
        fclose((*theMovie)->file);
    if (gOpen_movie == theMovie)
        gOpen_movie = NULL;
    DisposeHandle((Handle)theMovie);
}

Track C2_HOOK_CDECL NewMovieTrack(Movie theMovie, Fixed width, Fixed height, short trackVolume) {
    Track track;

    (void)trackVolume;
    gMovies_error = invalidMovie;
    if (theMovie == NULL || (*theMovie)->track != NULL)
        return NULL;
    track = (Track)NewHandle(sizeof(struct TrackType));
    gMovies_error = MemError();
    if (track == NULL)
        return NULL;
    (*track)->width = width;
    (*track)->height = height;
    (*theMovie)->track = track;
    return track;
}

Media C2_HOOK_CDECL NewTrackMedia(Track theTrack, OSType mediaType, long timeScale, Handle dataRef, OSType dataRefType) {
    Media media;

    (void)dataRef;
    (void)dataRefType;
    gMovies_error = paramErr;
    if (theTrack == NULL || (*theTrack)->media != NULL || mediaType != VideoMediaType || timeScale <= 0)
        return NULL;
    media = (Media)NewHandle(sizeof(struct MediaType));
    gMovies_error = MemError();
    if (media == NULL)
        return NULL;
    (*media)->time_scale = timeScale;
    (*theTrack)->media = media;
    return media;
}

OSErr C2_HOOK_CDECL BeginMediaEdits(Media theMedia) {
    return theMedia != NULL ? noErr : paramErr;
}

OSErr C2_HOOK_CDECL EndMediaEdits(Media theMedia) {
    return theMedia != NULL ? noErr : paramErr;
}

TimeValue C2_HOOK_CDECL GetMediaDuration(Media theMedia) {
    return theMedia != NULL ? (*theMedia)->duration : 0;
}

OSErr C2_HOOK_CDECL AddMediaSample(Media theMedia, Handle dataIn, long inOffset, unsigned long size, TimeValue durationPerSample, ImageDescriptionHandle sampleDescriptionH, long numberOfSamples, short sampleFlags, TimeValue* sampleTime) {
    struct MediaType* media;
    struct MovieType* movie;

    (void)sampleFlags;
    if (theMedia == NULL || gOpen_movie == NULL || numberOfSamples != 1)
        return paramErr;
    media = *theMedia;
    movie = *gOpen_movie;
    if (movie->size > MAX_MOVIE_BYTES - size)
        return ioErr;
    if (media->count_samples == media->capacity_samples) {
        int capacity = media->capacity_samples ? 2 * media->capacity_samples : 256;
        Sample* samples = realloc(media->samples, capacity * sizeof(Sample));

        if (samples == NULL)
            return memFullErr;
        media->samples = samples;
        media->capacity_samples = capacity;
    }
    if (fwrite(*dataIn + inOffset, 1, size, movie->file) != size)
        return ioErr;
    if (sampleTime != NULL)
        *sampleTime = media->duration;
    media->description = **sampleDescriptionH;
    media->samples[media->count_samples].size = (uint32_t)size;
    media->samples[media->count_samples].duration = (uint32_t)durationPerSample;
    media->count_samples++;
    media->duration += durationPerSample;
    movie->size += (uint32_t)size;
    return noErr;
}

OSErr C2_HOOK_CDECL InsertMediaIntoTrack(Track theTrack, TimeValue trackStart, TimeValue mediaTime, TimeValue mediaDuration, Fixed mediaRate) {
    if (theTrack == NULL || trackStart != 0 || mediaTime != 0 || mediaRate != 0x10000)
        return paramErr;
    (*theTrack)->duration = mediaDuration;
    return noErr;
}

/* --------------------------------------------------------------- file --- */

static void PutBytes(Atom* atom, const void* bytes, size_t size) {
    if (atom->size + size > atom->capacity) {
        size_t capacity = 2 * (atom->size + size) + 1024;
        unsigned char* data = realloc(atom->data, capacity);

        if (data == NULL) {
            atom->err = memFullErr;
            return;
        }
        atom->data = data;
        atom->capacity = capacity;
    }
    if (bytes != NULL)
        memcpy(atom->data + atom->size, bytes, size);
    else
        memset(atom->data + atom->size, 0, size);
    atom->size += size;
}

static void Put32(Atom* atom, uint32_t value) {
    unsigned char bytes[4] = { value >> 24, (value >> 16) & 0xff, (value >> 8) & 0xff, value & 0xff };

    PutBytes(atom, bytes, 4);
}

static void Put16(Atom* atom, unsigned int value) {
    unsigned char bytes[2] = { (value >> 8) & 0xff, value & 0xff };

    PutBytes(atom, bytes, 2);
}

/* Starts an atom. The result goes to EndAtom. */
static size_t BeginAtom(Atom* atom, const char* type) {
    size_t start = atom->size;

    Put32(atom, 0);
    PutBytes(atom, type, 4);
    return start;
}

static void EndAtom(Atom* atom, size_t start) {
    uint32_t size = (uint32_t)(atom->size - start);
    unsigned char bytes[4] = { size >> 24, (size >> 16) & 0xff, (size >> 8) & 0xff, size & 0xff };

    if (atom->err == noErr)
        memcpy(atom->data + start, bytes, 4);
}

static void PutIdentityMatrix(Atom* atom) {
    int i;

    for (i = 0; i < 9; i++)
        Put32(atom, i == 8 ? 0x40000000 : i % 4 == 0 ? 0x10000 : 0);
}

static void PutHandlerAtom(Atom* atom, const char* type, const char* subtype) {
    size_t start = BeginAtom(atom, "hdlr");

    Put32(atom, 0); /* Version and flags */
    PutBytes(atom, type, 4);
    PutBytes(atom, subtype, 4);
    PutBytes(atom, NULL, 12);
    PutBytes(atom, NULL, 1); /* Name */
    EndAtom(atom, start);
}

static void PutSampleDescription(Atom* atom, const ImageDescription* description) {
    size_t start = BeginAtom(atom, "stsd");

    Put32(atom, 0); /* Version and flags */
    Put32(atom, 1); /* Number of descriptions */
    Put32(atom, sizeof(ImageDescription));
    Put32(atom, description->cType);
    PutBytes(atom, NULL, 6);
    Put16(atom, 1); /* Data reference */
    Put16(atom, description->version);
    Put16(atom, description->revisionLevel);
    Put32(atom, description->vendor);
    Put32(atom, description->temporalQuality);
    Put32(atom, description->spatialQuality);
    Put16(atom, description->width);
    Put16(atom, description->height);
    Put32(atom, description->hRes);
    Put32(atom, description->vRes);
    Put32(atom, 0); /* Data size, always 0 in a file */
    Put16(atom, description->frameCount);
    PutBytes(atom, description->name, sizeof(description->name));
    Put16(atom, description->depth);
    Put16(atom, description->clutID);
    EndAtom(atom, start);
}

/* The samples are one after the other, each of them is a chunk of its own. */
static void PutSampleTable(Atom* atom, const struct MediaType* media, uint32_t offset) {
    size_t table = BeginAtom(atom, "stbl");
    size_t start;
    size_t count_at;
    uint32_t count;
    int i;
    int j;

    PutSampleDescription(atom, &media->description);

    start = BeginAtom(atom, "stts"); /* Durations */
    Put32(atom, 0);
    count_at = atom->size;
    Put32(atom, 0);
    count = 0;
    for (i = 0; i < media->count_samples; i = j) {
        for (j = i; j < media->count_samples && media->samples[j].duration == media->samples[i].duration; j++) {
        }
        Put32(atom, j - i);
        Put32(atom, media->samples[i].duration);
        count++;
    }
    if (atom->err == noErr) {
        atom->data[count_at] = (unsigned char)(count >> 24);
        atom->data[count_at + 1] = (unsigned char)(count >> 16);
        atom->data[count_at + 2] = (unsigned char)(count >> 8);
        atom->data[count_at + 3] = (unsigned char)count;
    }
    EndAtom(atom, start);

    start = BeginAtom(atom, "stsc"); /* Samples in a chunk */
    Put32(atom, 0);
    Put32(atom, 1);
    Put32(atom, 1);
    Put32(atom, 1);
    Put32(atom, 1);
    EndAtom(atom, start);

    start = BeginAtom(atom, "stsz"); /* Sizes */
    Put32(atom, 0);
    Put32(atom, 0);
    Put32(atom, media->count_samples);
    for (i = 0; i < media->count_samples; i++)
        Put32(atom, media->samples[i].size);
    EndAtom(atom, start);

    start = BeginAtom(atom, "stco"); /* Offsets in the file */
    Put32(atom, 0);
    Put32(atom, media->count_samples);
    for (i = 0; i < media->count_samples; i++) {
        Put32(atom, offset);
        offset += media->samples[i].size;
    }
    EndAtom(atom, start);
    EndAtom(atom, table);
}

static void PutMediaAtom(Atom* atom, const struct MediaType* media, uint32_t offset) {
    size_t mdia = BeginAtom(atom, "mdia");
    size_t minf;
    size_t start;

    start = BeginAtom(atom, "mdhd");
    PutBytes(atom, NULL, 12); /* Version, flags and times */
    Put32(atom, media->time_scale);
    Put32(atom, media->duration);
    Put32(atom, 0); /* Language and quality */
    EndAtom(atom, start);
    PutHandlerAtom(atom, "mhlr", "vide");

    minf = BeginAtom(atom, "minf");
    start = BeginAtom(atom, "vmhd");
    Put32(atom, 1);
    Put16(atom, 0x40); /* Dither copy */
    Put16(atom, 0x8000);
    Put16(atom, 0x8000);
    Put16(atom, 0x8000);
    EndAtom(atom, start);
    PutHandlerAtom(atom, "dhlr", "alis");
    start = BeginAtom(atom, "dinf");
    {
        size_t dref = BeginAtom(atom, "dref");
        size_t alis;

        Put32(atom, 0);
        Put32(atom, 1);
        alis = BeginAtom(atom, "alis");
        Put32(atom, 1); /* The samples are in this file */
        EndAtom(atom, alis);
        EndAtom(atom, dref);
    }
    EndAtom(atom, start);
    PutSampleTable(atom, media, offset);
    EndAtom(atom, minf);
    EndAtom(atom, mdia);
}

static void PutTrackAtom(Atom* atom, const struct TrackType* track, uint32_t offset) {
    size_t trak = BeginAtom(atom, "trak");
    size_t start;

    start = BeginAtom(atom, "tkhd");
    Put32(atom, 0xf); /* Enabled, in the movie, in the preview and in the poster */
    PutBytes(atom, NULL, 8);
    Put32(atom, 1); /* Track */
    Put32(atom, 0);
    Put32(atom, track->duration);
    PutBytes(atom, NULL, 16);
    PutIdentityMatrix(atom);
    Put32(atom, track->width);
    Put32(atom, track->height);
    EndAtom(atom, start);

    start = BeginAtom(atom, "edts");
    {
        size_t elst = BeginAtom(atom, "elst");

        Put32(atom, 0);
        Put32(atom, 1);
        Put32(atom, track->duration);
        Put32(atom, 0);
        Put32(atom, 0x10000);
        EndAtom(atom, elst);
    }
    EndAtom(atom, start);
    PutMediaAtom(atom, *track->media, offset);
    EndAtom(atom, trak);
}

/* The time scale of the movie is the one of its only media. */
static void PutMovieAtom(Atom* atom, const struct TrackType* track, uint32_t offset) {
    size_t moov = BeginAtom(atom, "moov");
    size_t start = BeginAtom(atom, "mvhd");

    PutBytes(atom, NULL, 12); /* Version, flags and times */
    Put32(atom, (*track->media)->time_scale);
    Put32(atom, track->duration);
    Put32(atom, 0x10000); /* Rate */
    Put16(atom, 0x100); /* Volume */
    PutBytes(atom, NULL, 10);
    PutIdentityMatrix(atom);
    PutBytes(atom, NULL, 24); /* Preview, poster and selection */
    Put32(atom, 2); /* Next track */
    EndAtom(atom, start);
    PutTrackAtom(atom, track, offset);
    EndAtom(atom, moov);
}

static OSErr CopyBytes(FILE* dst, FILE* src, uint32_t size) {
    char buffer[0x4000];

    while (size != 0) {
        size_t part = size < sizeof(buffer) ? size : sizeof(buffer);

        if (fread(buffer, 1, part, src) != part || fwrite(buffer, 1, part, dst) != part)
            return ioErr;
        size -= (uint32_t)part;
    }
    return noErr;
}

Movie C2_HOOK_CDECL FlattenMovieData(Movie theMovie, long movieFlattenFlags, const FSSpec* theFile, OSType creator, ScriptCode scriptTag, long createMovieFileFlags) {
    char path[256];
    Atom atom = { 0 };
    struct MovieType* movie;
    size_t mdat;
    size_t header_size;
    FILE* f;

    (void)movieFlattenFlags;
    (void)creator;
    (void)scriptTag;
    (void)createMovieFileFlags;
    gMovies_error = invalidMovie;
    if (theMovie == NULL || (*theMovie)->track == NULL || (*(*theMovie)->track)->media == NULL)
        return NULL;
    movie = *theMovie;

    mdat = BeginAtom(&atom, "ftyp");
    PutBytes(&atom, "qt  ", 4);
    Put32(&atom, 0);
    PutBytes(&atom, "qt  ", 4);
    EndAtom(&atom, mdat);
    Put32(&atom, 8 + movie->size);
    PutBytes(&atom, "mdat", 4);
    header_size = atom.size;
    PutMovieAtom(&atom, *movie->track, (uint32_t)header_size);

    gMovies_error = atom.err;
    if (atom.err == noErr) {
        gMovies_error = ioErr;
        GetPath(theFile, path);
        f = fopen(path, "wb");
        if (f != NULL) {
            if (fseek(movie->file, 0, SEEK_SET) == 0
                && fwrite(atom.data, 1, header_size, f) == header_size
                && CopyBytes(f, movie->file, movie->size) == noErr
                && fwrite(atom.data + header_size, 1, atom.size - header_size, f) == atom.size - header_size) {
                gMovies_error = noErr;
            }
            fseek(movie->file, 0, SEEK_END);
            if (fclose(f) != 0)
                gMovies_error = ioErr;
        }
    }
    free(atom.data);
    return gMovies_error == noErr ? theMovie : NULL;
}

/* -------------------------------------------------------- compression --- */

/* There is only one sequence at a time. */
static struct {
    const QTCodec* codec;
    int width;
    int height;
} gSequence;

OSErr C2_HOOK_CDECL GetMaxCompressionSize(PixMapHandle src, const Rect* srcRect, short colorDepth, CodecQ quality, CodecType cType, CompressorComponent codec, long* size) {
    const QTCodec* found = QTFindCodec((uint32_t)cType);

    (void)src;
    (void)colorDepth;
    (void)quality;
    (void)codec;
    if (found == NULL)
        return noCodecErr;
    *size = found->max_size(srcRect->right - srcRect->left, srcRect->bottom - srcRect->top);
    return noErr;
}

OSErr C2_HOOK_CDECL CompressSequenceBegin(ImageSequence* seqID, PixMapHandle src, PixMapHandle prev, const Rect* srcRect, const Rect* prevRect, short colorDepth, CodecType cType, CompressorComponent codec, CodecQ spatialQuality, CodecQ temporalQuality, long keyFrameRate, CTabHandle ctable, CodecFlags flags, ImageDescriptionHandle desc) {
    const QTCodec* found = QTFindCodec((uint32_t)cType);
    ImageDescription* description;
    OSErr err;

    (void)src;
    (void)prev;
    (void)prevRect;
    (void)colorDepth;
    (void)codec;
    (void)keyFrameRate;
    (void)ctable;
    (void)flags;
    if (found == NULL)
        return noCodecErr;
    err = SetHandleSize((Handle)desc, sizeof(ImageDescription));
    if (err != noErr)
        return err;
    gSequence.codec = found;
    gSequence.width = srcRect->right - srcRect->left;
    gSequence.height = srcRect->bottom - srcRect->top;

    description = *desc;
    memset(description, 0, sizeof(*description));
    description->idSize = sizeof(*description);
    description->cType = (uint32_t)cType;
    description->version = 1;
    description->temporalQuality = (uint32_t)temporalQuality;
    description->spatialQuality = (uint32_t)spatialQuality;
    description->width = (short)gSequence.width;
    description->height = (short)gSequence.height;
    description->hRes = 72 << 16;
    description->vRes = 72 << 16;
    description->frameCount = 1;
    description->name[0] = (unsigned char)strlen(found->name);
    memcpy(description->name + 1, found->name, strlen(found->name));
    description->depth = found->depth;
    description->clutID = -1;
    *seqID = 1;
    return noErr;
}

/* Every frame is a key frame, so it does not depend on the one before. */
OSErr C2_HOOK_CDECL CompressSequenceFrame(ImageSequence seqID, PixMapHandle src, const Rect* srcRect, CodecFlags flags, Ptr data, long* dataSize, UInt8* similarity, ICMCompletionProcRecordPtr asyncCompletionProc) {
    (void)seqID;
    (void)srcRect;
    (void)flags;
    (void)asyncCompletionProc;
    if (gSequence.codec == NULL)
        return paramErr;
    *dataSize = gSequence.codec->compress((const unsigned char*)(*src)->baseAddr, (*src)->rowBytes & 0x3fff,
        gSequence.width, gSequence.height, (unsigned char*)data);
    *similarity = 0;
    return *dataSize > 0 ? noErr : codecErr;
}

OSErr C2_HOOK_CDECL CDSequenceEnd(ImageSequence seqID) {
    (void)seqID;
    gSequence.codec = NULL;
    return noErr;
}

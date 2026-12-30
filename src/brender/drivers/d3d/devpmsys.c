#include "devpmsys.h"

#include "core/fw/object.h"
#include "core/fw/resource.h"
#include "core/host/prot.h"
#include "core/pixelmap/pmgen.h"
#include "core/pixelmap/pmmem.h"
#include "core/pixelmap/pmnull.h"
#include "devpixmp.h"
#include "device.h"
#include "object.h"

/* The buffer type of a pixelmap in the memory of the program */
#define BT_SYSMEM 4

// FUNCTION: D3D 0x10001f80
static void C2_HOOK_CDECL _M_br_device_pixelmap_d3d_sysmem_free(br_device_pixelmap_d3d* self) {

    BrResFreeNoCallback(self);
}

// GLOBAL: D3D 0x10015590
static const pm_type_info typeInfo[] = {
    { 1, 1, 32, 1 },
    { 2, 1, 16, 1 },
    { 4, 1, 8, 1 },
    { 8, 1, 4, 1 },
    { 16, 2, 2, 2 },
    { 16, 2, 2, 2 },
    { 24, 3, 4, 2 },
    { 32, 4, 1, 2 },
    { 32, 4, 1, 10 },
    { 16, 1, 2, 16 },
    { 32, 1, 1, 16 },
    { 16, 2, 4, 4 },
    { 32, 4, 4, 4 },
    { 8, 1, 4, 8 },
    { 16, 2, 2, 9 },
};

// GLOBAL: D3D 0x10015608
static br_device_pixelmap_dispatch devicePixelmapD3DSysMemDispatch = {
    NULL,
    NULL,
    NULL,
    NULL,
    (void*)_M_br_device_pixelmap_d3d_sysmem_free,
    (void*)_M_br_object_d3d_identifier,
    (void*)_M_br_device_pixelmap_d3d_type,
    (void*)_M_br_device_pixelmap_d3d_isType,
    (void*)_M_br_object_d3d_device,
    (void*)_M_br_device_pixelmap_d3d_space,

    (void*)_M_br_device_pixelmap_d3d_queryTemplate,
    (void*)_M_br_object_query,
    (void*)_M_br_object_queryBuffer,
    _M_br_object_queryMany,
    _M_br_object_queryManySize,
    _M_br_object_queryAll,
    _M_br_object_queryAllSize,

    (void*)_M_br_device_pixelmap_mem_validSource,
    (void*)_M_br_device_pixelmap_null_resize,
    (void*)_M_br_device_pixelmap_mem_match,
    (void*)_M_br_device_pixelmap_mem_allocateSub,

    (void*)_M_br_device_pixelmap_gen_copyTo,
    (void*)_M_br_device_pixelmap_gen_copyTo,
    (void*)_M_br_device_pixelmap_gen_copyFrom,
    (void*)_M_br_device_pixelmap_mem_fill,
    (void*)_M_br_device_pixelmap_mem_doubleBuffer,

    (void*)_M_br_device_pixelmap_gen_copyDirty,
    (void*)_M_br_device_pixelmap_gen_copyToDirty,
    (void*)_M_br_device_pixelmap_gen_copyFromDirty,
    (void*)_M_br_device_pixelmap_gen_fillDirty,
    (void*)_M_br_device_pixelmap_gen_doubleBufferDirty,

    (void*)_M_br_device_pixelmap_gen_rectangle,
    (void*)_M_br_device_pixelmap_gen_rectangle2,
    (void*)_M_br_device_pixelmap_mem_rectangleCopyTo,
    (void*)_M_br_device_pixelmap_mem_rectangleCopyTo,
    (void*)_M_br_device_pixelmap_mem_rectangleCopyFrom,
    (void*)_M_br_device_pixelmap_d3d_rectangleStretchCopy,
    (void*)_M_br_device_pixelmap_mem_rectangleStretchCopyTo,
    (void*)_M_br_device_pixelmap_mem_rectangleStretchCopyFrom,
    (void*)_M_br_device_pixelmap_mem_rectangleFill,
    (void*)_M_br_device_pixelmap_mem_pixelSet,
    (void*)_M_br_device_pixelmap_gen_line,
    (void*)_M_br_device_pixelmap_gen_copyBits,

    (void*)_M_br_device_pixelmap_gen_text,
    (void*)_M_br_device_pixelmap_gen_textBounds,

    (void*)_M_br_device_pixelmap_mem_rowSize,
    (void*)_M_br_device_pixelmap_mem_rowQuery,
    (void*)_M_br_device_pixelmap_mem_rowSet,

    (void*)_M_br_device_pixelmap_mem_pixelQuery,
    (void*)_M_br_device_pixelmap_mem_pixelAddressQuery,

    (void*)_M_br_device_pixelmap_mem_pixelAddressSet,
    (void*)_M_br_device_pixelmap_mem_originSet,

    (void*)_M_br_device_pixelmap_mem_flush,
    (void*)_M_br_device_pixelmap_mem_synchronise,
    (void*)_M_br_device_pixelmap_mem_directLock,
    (void*)_M_br_device_pixelmap_mem_directUnlock,
};

// FUNCTION: D3D 0x10001ec0
br_error C2_HOOK_CDECL AllocateD3DSysMemPixelmap(br_device_pixelmap_d3d* self, br_device_pixelmap_d3d** newpm, int w, int h) {
    const pm_type_info* tip = &typeInfo[self->pm_type];
    br_device_pixelmap_d3d* pm;
    br_uint_16 qualifier;

    pm = BrResAllocate(DriverDeviceD3D.res, sizeof(*pm), BR_MEMORY_OBJECT);
    *pm = *self;
    pm->dispatch = &devicePixelmapD3DSysMemDispatch;
    pm->pm_width = (br_uint_16)w;
    pm->pm_height = (br_uint_16)h;
    pm->pm_row_bytes = (br_int_16)(tip->bits * tip->align * ((w + tip->align - 1) / tip->align) / 8);
    HostSelectorDS(&qualifier);
    pm->pm_pixels_qualifier = qualifier;
    pm->buffer_type = BT_SYSMEM;
    pm->pm_pixels = BrResAllocate(pm, pm->pm_row_bytes * pm->pm_height, BR_MEMORY_PIXELS);
    *newpm = pm;
    return 0;
}

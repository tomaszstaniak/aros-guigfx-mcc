# Design: zunekit and Guigfx.mcc

Shared graphics code lives in zunekit; Guigfx.mcc is the compatibility layer for programs written for the old class. zunekit does not know Guigfx.mcc.

| Need | Where | Why |
|---|---|---|
| Read a picture file into A,R,G,B, with its pixel aspect and transparent pen | zunekit `zk_picture_load_info()` | Any program showing pictures needs it; `zk_picture_load()` stays as it was for its users |
| A bitmap with a palette, an Intuition image, a grey ramp, a colour key, a mask plane, to A,R,G,B | zunekit `zk_picture_from_bitmap()`, `zk_picture_core.c` | General conversions; the core part has host tests |
| Scale part of a picture to any size, nearest or smooth, without floating point | zunekit `zk_resample_argb_rect()` | Next to the Lanczos icon scaler; fit for redraws during a resize |
| Attribute ids, structures, defaults, OM_NEW/SET/GET/DISPOSE, size negotiation, placement, drawing, guigfx.library pictures | Guigfx.mcc | The contract of the old class |
| Library start-up, MCC_Query | Guigfx.mcc `libinit.c` | Own code, no C runtime in a library |

Our programs show pictures with `zk_imageview` (zoom, pan) or draw from `zk_picture` + `zk_resample` themselves; they do not need Guigfx.mcc installed.

The class uses guigfx.library only when a program gives or asks for a guigfx.library picture; it declares the five calls it makes (`src/guigfx_lib.h`), so it builds with any SDK.

The library has no C runtime: zunekit's `malloc()`/`free()` are mapped to `AllocVec()`/`FreeVec()` and `src/support.c` provides `memset()` and its kin, compiled so that GCC does not turn their loops back into calls to themselves.

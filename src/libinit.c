/* SPDX-License-Identifier: MIT */
/* Guigfx.mcc as an AROS shared library: a resident tag, the standard
 * vectors and MCC_Query(), which hands Zune the class. The class is made
 * when the library is first loaded and freed at expunge. */
#include <exec/types.h>
#include <exec/resident.h>
#include <exec/libraries.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <aros/libcall.h>
#include <aros/asmcall.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/muimaster.h>
#include "guigfx_class.h"

#define STR2(x) #x
#define STR(x) STR2(x)
#define VSTRING "Guigfx.mcc " STR(GG_VERSION) "." STR(GG_REVISION) " (" GG_DATE ")"

struct ExecBase *SysBase;
struct IntuitionBase *IntuitionBase;
struct GfxBase *GfxBase;
struct UtilityBase *UtilityBase;
struct Library *CyberGfxBase;
struct Library *MUIMasterBase;

struct GGBase
{
    struct Library lib;
    BPTR seglist;
    struct MUI_CustomClass *mcc;
};

static const char libname[] = "Guigfx.mcc";
static const char idstring[] = VSTRING "\r\n";
static const char verstag[] __attribute__((used)) = "$VER: " VSTRING " zunekit";

/* Run from a Shell: nothing to do. */
LONG _start(void)
{
    return RETURN_FAIL;
}

BOOPSI_DISPATCHER(IPTR, gg_hook, cl, obj, msg)
{
    return gg_dispatcher(cl, obj, msg);
}
BOOPSI_DISPATCHER_END

static void close_libs(void)
{
    if (MUIMasterBase) CloseLibrary(MUIMasterBase);
    if (CyberGfxBase) CloseLibrary(CyberGfxBase);
    if (UtilityBase) CloseLibrary((struct Library *)UtilityBase);
    if (GfxBase) CloseLibrary((struct Library *)GfxBase);
    if (IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
    MUIMasterBase = CyberGfxBase = NULL;
    UtilityBase = NULL;
    GfxBase = NULL;
    IntuitionBase = NULL;
}

static BOOL open_libs(void)
{
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((CONST_STRPTR)"intuition.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary((CONST_STRPTR)"graphics.library", 39);
    UtilityBase = (struct UtilityBase *)OpenLibrary((CONST_STRPTR)"utility.library", 39);
    CyberGfxBase = OpenLibrary((CONST_STRPTR)"cybergraphics.library", 41);
    MUIMasterBase = OpenLibrary((CONST_STRPTR)"muimaster.library", 19);
    if (IntuitionBase && GfxBase && UtilityBase && CyberGfxBase && MUIMasterBase)
        return TRUE;
    close_libs();
    return FALSE;
}

static BPTR expunge(struct GGBase *base)
{
    BPTR seg;
    if (base->lib.lib_OpenCnt) {
        base->lib.lib_Flags |= LIBF_DELEXP;
        return BNULL;
    }
    if (base->mcc && !MUI_DeleteCustomClass(base->mcc)) {
        base->lib.lib_Flags |= LIBF_DELEXP;   /* objects of it still exist */
        return BNULL;
    }
    base->mcc = NULL;
    gg_class_cleanup();
    close_libs();
    seg = base->seglist;
    Remove((struct Node *)base);
    FreeMem((UBYTE *)base - base->lib.lib_NegSize, base->lib.lib_NegSize + base->lib.lib_PosSize);
    return seg;
}

AROS_UFH3(struct GGBase *, LibInit,
    AROS_UFHA(struct GGBase *, base, D0),
    AROS_UFHA(BPTR, seglist, A0),
    AROS_UFHA(struct ExecBase *, sysbase, A6))
{
    AROS_USERFUNC_INIT

    SysBase = sysbase;
    base->lib.lib_Node.ln_Type = NT_LIBRARY;
    base->lib.lib_Node.ln_Name = (char *)libname;
    base->lib.lib_Flags = LIBF_CHANGED | LIBF_SUMUSED;
    base->lib.lib_Version = GG_VERSION;
    base->lib.lib_Revision = GG_REVISION;
    base->lib.lib_IdString = (APTR)idstring;
    base->seglist = seglist;
    base->mcc = NULL;
    if (!open_libs())
        goto fail;
    base->mcc = MUI_CreateCustomClass((struct Library *)base, (ClassID)MUIC_Area, NULL,
                                      gg_data_size(), (APTR)gg_hook);
    if (!base->mcc) {
        close_libs();
        goto fail;
    }
    return base;
fail:
    FreeMem((UBYTE *)base - base->lib.lib_NegSize, base->lib.lib_NegSize + base->lib.lib_PosSize);
    return NULL;

    AROS_USERFUNC_EXIT
}

AROS_LH1(struct GGBase *, LibOpen,
    AROS_LHA(ULONG, version, D0),
    struct GGBase *, base, 1, GG)
{
    AROS_LIBFUNC_INIT
    (void)version;
    base->lib.lib_OpenCnt++;
    base->lib.lib_Flags &= ~LIBF_DELEXP;
    return base;
    AROS_LIBFUNC_EXIT
}

AROS_LH0(BPTR, LibClose,
    struct GGBase *, base, 2, GG)
{
    AROS_LIBFUNC_INIT
    if (--base->lib.lib_OpenCnt == 0 && (base->lib.lib_Flags & LIBF_DELEXP))
        return expunge(base);
    return BNULL;
    AROS_LIBFUNC_EXIT
}

AROS_LH1(BPTR, LibExpunge,
    AROS_LHA(struct GGBase *, lib, D0),
    struct GGBase *, base, 3, GG)
{
    AROS_LIBFUNC_INIT
    (void)lib;
    return expunge(base);
    AROS_LIBFUNC_EXIT
}

AROS_LH0(IPTR, LibNull,
    struct GGBase *, base, 4, GG)
{
    AROS_LIBFUNC_INIT
    (void)base;
    return 0;
    AROS_LIBFUNC_EXIT
}

/* 0: the class; 1: its preferences class (none); 2: preferences image. */
AROS_LH1(IPTR, MCC_Query,
    AROS_LHA(LONG, which, D0),
    struct GGBase *, base, 5, GG)
{
    AROS_LIBFUNC_INIT
    return which == 0 ? (IPTR)base->mcc : 0;
    AROS_LIBFUNC_EXIT
}

static const APTR functable[] =
{
    (APTR)AROS_SLIB_ENTRY(LibOpen, GG, 1),
    (APTR)AROS_SLIB_ENTRY(LibClose, GG, 2),
    (APTR)AROS_SLIB_ENTRY(LibExpunge, GG, 3),
    (APTR)AROS_SLIB_ENTRY(LibNull, GG, 4),
    (APTR)AROS_SLIB_ENTRY(MCC_Query, GG, 5),
    (APTR)-1
};

static const IPTR inittable[4] =
{
    sizeof(struct GGBase),
    (IPTR)functable,
    0,
    (IPTR)LibInit
};

const struct Resident gg_romtag __attribute__((used)) =
{
    RTC_MATCHWORD,
    (struct Resident *)&gg_romtag,
    (APTR)(&gg_romtag + 1),
    RTF_AUTOINIT | RTF_EXTENDED,
    GG_VERSION,
    NT_LIBRARY,
    0,
    (CONST_STRPTR)libname,
    (CONST_STRPTR)idstring,
    (APTR)inittable,
    GG_REVISION,
    NULL
};

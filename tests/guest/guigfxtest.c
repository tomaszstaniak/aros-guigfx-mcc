/* SPDX-License-Identifier: MIT */
/*
 * guigfxtest: checks of Guigfx.mcc that run inside AROS, against whichever
 * Guigfx.mcc is found (ours or the original, for comparison).
 *
 *   guigfxtest MODE [picture] [output file]
 *
 *   INFO              versions; an object without a picture is refused
 *   SCALE    quad.iff a 2:1 picture fitted into three window sizes
 *   ASPECT   quad.iff the same, also correcting for the screen's pixels
 *   RESIZE   quad.iff twelve window sizes in a row
 *   STRETCH  quad.iff SCALEFREE without KEEPASPECT fills the object
 *   NOSCALE  quad.iff no scaling: the object has the picture's size
 *   FORMAT   any      a picture of the four quarters in another format
 *   SETFILE  quad.iff another file set while the object is shown
 *   MISSING  quad.iff a missing file set on a live object
 *   BROKEN   dir      missing and broken files at creation are refused
 *   SHOWRECT quad.iff only the top-right quarter is shown
 *   KEY      quad.iff TransparentColor blue makes that quarter see-through
 *   MASK     file     the file's own mask or alpha (NITRF_MASK): the right
 *                     half (mask.iff, alpha.png) or the blue quarter
 *                     (key.iff) shows the background
 *   BITMAP            MUIA_Guigfx_BitmapInfo with an own palette
 *   GREY              MUIA_Guigfx_BitmapInfo with the grey palette
 *   IMAGE             MUIA_Guigfx_ImageInfo
 *   PICTURE           MUIA_Guigfx_Picture: a guigfx.library picture
 *   GETPIC   quad.iff OM_GET of MUIA_Guigfx_Picture of a file
 *   FIX      quad.iff MUIA_FixWidth and MUIA_FixHeight hold the object's size,
 *                     also after another file is set (as iGame does)
 *   MULTI    quad.iff four objects in one window
 *   CYCLE    quad.iff create, show and dispose 50 times
 *
 * One check per start, so a crash ends only that check. Every check
 * prints "PASS <mode>" or "FAIL <mode>" and returns 0 or 10. The output
 * file is for Run, which keeps a redirection for itself.
 */
#include <exec/memory.h>
#include <libraries/mui.h>
#include <graphics/gfx.h>
#include <intuition/intuition.h>
#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/cybergraphics.h>
#include <proto/muimaster.h>
#include <mui/Guigfx_mcc.h>
#include "../../src/guigfx_lib.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static Object *app, *win, *pic, *grp;
static int failures;

static void check(int ok, const char *what)
{
    printf("  %s: %s\n", ok ? "ok" : "WRONG", what);
    if (!ok) failures++;
}

static void pump(int ticks)
{
    while (ticks-- > 0) {
        ULONG sigs = 0;
        while (DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs) != 0)
            ;
        Delay(1);
    }
}

static int open_with(Object *contents, Object *image)
{
    pic = image;
    if (!image) { check(0, "Guigfx object created"); return 0; }
    check(1, "Guigfx object created");
    app = ApplicationObject,
        MUIA_Application_Title, (IPTR)"guigfxtest",
        MUIA_Application_Base, (IPTR)"GUIGFXTEST",
        SubWindow, (IPTR)(win = WindowObject,
            MUIA_Window_Title, (IPTR)"guigfxtest",
            MUIA_Window_LeftEdge, 40, MUIA_Window_TopEdge, 60,
            MUIA_Window_Width, 260, MUIA_Window_Height, 220,
            WindowContents, (IPTR)contents,
        End),
    End;
    if (!app) { check(0, "application created"); return 0; }
    set(win, MUIA_Window_Open, TRUE);
    IPTR isopen = 0;
    get(win, MUIA_Window_Open, &isopen);
    check(isopen != 0, "window opened");
    pump(25);
    return isopen != 0;
}

static int open_window(Object *image)
{
    return open_with(image ? (grp = VGroup, Child, (IPTR)image, End) : NULL, image);
}

static void close_window(void)
{
    if (app) { set(win, MUIA_Window_Open, FALSE); MUI_DisposeObject(app); }
    app = NULL;
}

static int near_colour(ULONG c, ULONG want)
{
    int i;
    for (i = 0; i < 24; i += 8)
        if (labs((long)((c >> i) & 255) - (long)((want >> i) & 255)) > 40) return 0;
    return 1;
}

static ULONG pixel_of(Object *o, LONG x, LONG y)
{
    return ReadRGBPixel(_rp(o), _mleft(o) + x, _mtop(o) + y) & 0xffffff;
}

/* Where a w:h picture lies in object o when fitted with its proportions. */
static void fitted(Object *o, int w, int h, int *px, int *py, int *pw, int *ph)
{
    int mw = _mwidth(o), mh = _mheight(o);
    *pw = mw; *ph = mw * h / w;
    if (*ph > mh) { *ph = mh; *pw = mh * w / h; }
    *px = (mw - *pw) / 2; *py = (mh - *ph) / 2;
}

/* want[i] = 0xff000000 | rgb means "not that colour" (see-through). */
static void check_quarters_in(Object *o, const char *when, int w, int h, const ULONG *want, int fit)
{
    int px, py, pw, ph, i;
    char text[200];
    if (fit) fitted(o, w, h, &px, &py, &pw, &ph);
    else { px = py = 0; pw = _mwidth(o); ph = _mheight(o); }
    printf("  %s: object %dx%d, picture expected %dx%d at %d,%d\n", when, (int)_mwidth(o), (int)_mheight(o), pw, ph, px, py);
    for (i = 0; i < 4; i++) {
        int x = px + pw * ((i & 1) ? 3 : 1) / 4, y = py + ph * ((i & 2) ? 3 : 1) / 4;
        ULONG c = pixel_of(o, x, y);
        int not = (want[i] & 0xff000000) != 0;
        snprintf(text, sizeof text, "%s quarter %d at %d,%d is %06lx (%s %06lx)", when, i, x, y,
                 (unsigned long)c, not ? "must not be" : "expected", (unsigned long)(want[i] & 0xffffff));
        check(not ? !near_colour(c, want[i]) : near_colour(c, want[i]), text);
    }
    if (fit && py > 8) {
        ULONG c = pixel_of(o, pw / 4 + px, py / 2);
        snprintf(text, sizeof text, "%s: no picture above it (%06lx)", when, (unsigned long)c);
        check(!near_colour(c, want[0]), text);
    }
}

static void check_quarters(const char *when, int w, int h, const ULONG *want)
{
    check_quarters_in(pic, when, w, h, want, 1);
}

static const ULONG quad[4] = { 0xff0000, 0x00ff00, 0x0000ff, 0xffffff };
static const ULONG swapped[4] = { 0xffffff, 0x0000ff, 0x00ff00, 0xff0000 };
#define SEE_THROUGH(c) (0xff000000 | (c))

static Object *file_object(const char *name, ULONG mode)
{
    return GuigfxObject,
        MUIA_Guigfx_FileName, (IPTR)name,
        MUIA_Guigfx_Quality, MUIV_Guigfx_Quality_Best,
        MUIA_Guigfx_ScaleMode, mode,
    End;
}

static void resize(int w, int h)
{
    IPTR v = 0;
    struct Window *iw;
    get(win, MUIA_Window_Window, &v);
    iw = (struct Window *)v;
    if (iw) ChangeWindowBox(iw, iw->LeftEdge, iw->TopEdge, w, h);
    pump(40);
}

static void lib(const char *name, ULONG version)
{
    struct Library *l = OpenLibrary((APTR)name, version);
    printf("  %s v%lu+: %s", name, (unsigned long)version, l ? "opened" : "cannot open\n");
    if (l) {
        printf(" %d.%d %s\n", l->lib_Version, l->lib_Revision, l->lib_IdString ? (char *)l->lib_IdString : "");
        CloseLibrary(l);
    }
}

static void t_info(void)
{
    struct Library *l = OpenLibrary((APTR)"Zune/Guigfx.mcc", 19);
    check(l != NULL, "Zune/Guigfx.mcc 19 or later opens");
    if (l) CloseLibrary(l);
    lib("Zune/Guigfx.mcc", 0);
    lib("muimaster.library", 19);
    lib("guigfx.library", 15);
    lib("render.library", 30);
    Object *o = GuigfxObject, End;
    check(o == NULL, "an object without a picture is refused");
    if (o) MUI_DisposeObject(o);
}

static void t_scale(const char *f, ULONG mode)
{
    if (open_window(file_object(f, mode))) {
        IPTR v = 0;
        get(pic, MUIA_Version, &v);
        printf("  MUIA_Version %lu\n", (unsigned long)v);
        check(v >= 19, "MUIA_Version is 19 or later");
        check_quarters("first size", 100, 50, quad);
        resize(520, 420);
        check_quarters("larger", 100, 50, quad);
        resize(160, 140);
        check_quarters("smaller", 100, 50, quad);
    }
    close_window();
}

static void t_resize(const char *f)
{
    static const int sizes[][2] = { {300,200},{120,300},{500,120},{180,180},{640,400},{90,90},
                                    {400,400},{260,100},{100,260},{700,500},{150,110},{333,222} };
    unsigned i;
    char when[40];
    if (open_window(file_object(f, NISMF_SCALEFREE | NISMF_KEEPASPECT_PICTURE)))
        for (i = 0; i < sizeof sizes / sizeof sizes[0]; i++) {
            resize(sizes[i][0], sizes[i][1]);
            snprintf(when, sizeof when, "size %dx%d", sizes[i][0], sizes[i][1]);
            check_quarters(when, 100, 50, quad);
        }
    close_window();
}

static void t_stretch(const char *f)
{
    if (open_window(file_object(f, NISMF_SCALEFREE))) {
        resize(300, 300);
        check_quarters_in(pic, "stretched", 100, 50, quad, 0);
        check(_mheight(pic) > _mwidth(pic) / 2 + 20, "the object is not held to 2:1");
    }
    close_window();
}

static void t_noscale(const char *f)
{
    if (open_window(file_object(f, NISMF_NONE))) {
        printf("  object %dx%d\n", (int)_mwidth(pic), (int)_mheight(pic));
        check(_mwidth(pic) == 100 && _mheight(pic) == 50, "the object has the picture's size");
        resize(500, 400);
        check(_mwidth(pic) == 100 && _mheight(pic) == 50, "and keeps it in a larger window");
        check_quarters_in(pic, "unscaled", 100, 50, quad, 0);
    }
    close_window();
}

static void t_setfile(const char *f)
{
    char other[256];
    strcpy(other, f);
    char *dot = strrchr(other, '.');
    if (dot) strcpy(dot, "2.iff");
    if (open_window(file_object(f, NISMF_SCALEFREE | NISMF_KEEPASPECT_PICTURE))) {
        check_quarters("first file", 100, 50, quad);
        printf("  setting %s\n", other); fflush(stdout);
        set(pic, MUIA_Guigfx_FileName, other);
        pump(40);
        check_quarters("second file", 60, 60, swapped);
        resize(420, 320);
        check_quarters("second file, larger", 60, 60, swapped);
    }
    close_window();
}

static void t_missing(const char *f)
{
    if (open_window(file_object(f, NISMF_SCALEFREE | NISMF_KEEPASPECT_PICTURE))) {
        printf("  setting a missing file\n"); fflush(stdout);
        set(pic, MUIA_Guigfx_FileName, "RAM:does-not-exist.iff");
        pump(40);
        check_quarters("missing file set: the old picture stays", 100, 50, quad);
        resize(420, 320);
        set(pic, MUIA_Guigfx_FileName, f);
        pump(40);
        check_quarters("file set again", 100, 50, quad);
    }
    close_window();
    check(1, "disposed");
}

static void t_broken(const char *dir)
{
    char p[256];
    Object *o;
    snprintf(p, sizeof p, "%s/does-not-exist.iff", dir);
    o = file_object(p, NISMF_SCALEFREE);
    check(o == NULL, "a missing file at creation is refused");
    if (o) MUI_DisposeObject(o);
    snprintf(p, sizeof p, "%s/broken.png", dir);
    o = file_object(p, NISMF_SCALEFREE);
    check(o == NULL, "a broken file at creation is refused");
    if (o) MUI_DisposeObject(o);
    snprintf(p, sizeof p, "%s/make_data.py", dir);
    o = file_object(p, NISMF_SCALEFREE);
    check(o == NULL, "a file that is no picture is refused");
    if (o) MUI_DisposeObject(o);
}

static void t_showrect(const char *f)
{
    static const ULONG green[4] = { 0x00ff00, 0x00ff00, 0x00ff00, 0x00ff00 };
    struct Rect32 r = { 50, 0, 100, 25 }, *got;
    IPTR gotv = 0;
    Object *o = GuigfxObject,
        MUIA_Guigfx_FileName, (IPTR)f,
        MUIA_Guigfx_ScaleMode, NISMF_SCALEFREE | NISMF_KEEPASPECT_PICTURE,
        MUIA_Guigfx_ShowRect, (IPTR)&r,
    End;
    if (open_window(o)) {
        check_quarters("top right quarter only", 50, 25, green);
        get(pic, MUIA_Guigfx_ShowRect, &gotv);
        got = (struct Rect32 *)gotv;
        check(got && got->MinX == 50 && got->MinY == 0 && got->MaxX == 100 && got->MaxY == 25,
              "MUIA_Guigfx_ShowRect reads back as set");
        r.MinX = 0; r.MinY = 25; r.MaxX = 50; r.MaxY = 50;
        set(pic, MUIA_Guigfx_ShowRect, &r);
        pump(40);
        static const ULONG blue[4] = { 0x0000ff, 0x0000ff, 0x0000ff, 0x0000ff };
        check_quarters("bottom left quarter only", 50, 25, blue);
    }
    close_window();
}

static void t_key(const char *f)
{
    static const ULONG want[4] = { 0xff0000, 0x00ff00, SEE_THROUGH(0x0000ff), 0xffffff };
    Object *o = GuigfxObject,
        MUIA_Guigfx_FileName, (IPTR)f,
        MUIA_Guigfx_ScaleMode, NISMF_SCALEFREE | NISMF_KEEPASPECT_PICTURE,
        MUIA_Guigfx_Transparency, NITRF_RGB,
        MUIA_Guigfx_TransparentColor, 0x0000ff,
    End;
    if (open_window(o)) {
        check_quarters("blue is transparent", 100, 50, want);
        set(pic, MUIA_Guigfx_Transparency, 0);
        pump(20);
        check_quarters("transparency off again", 100, 50, quad);
        IPTR v = 0;
        get(pic, MUIA_Guigfx_TransparentColor, &v);
        check(v == 0x0000ff, "TransparentColor reads back");
    }
    close_window();
}

static void t_mask(const char *f)
{
    static const ULONG right[4] = { 0xff0000, SEE_THROUGH(0x00ff00), 0x0000ff, SEE_THROUGH(0xffffff) };
    static const ULONG alpha[4] = { 0xff0000, SEE_THROUGH(0x00ff00), 0xff0000, SEE_THROUGH(0x00ff00) };
    static const ULONG key[4] = { 0xff0000, 0x00ff00, SEE_THROUGH(0x0000ff), 0xffffff };
    const ULONG *want = strstr(f, "alpha") ? alpha : strstr(f, "key") ? key : right;
    Object *o = GuigfxObject,
        MUIA_Guigfx_FileName, (IPTR)f,
        MUIA_Guigfx_ScaleMode, NISMF_SCALEFREE | NISMF_KEEPASPECT_PICTURE,
        MUIA_Guigfx_Transparency, NITRF_MASK,
    End;
    if (open_window(o)) {
        check_quarters("the file's transparency", 100, 50, want);
        resize(420, 320);
        check_quarters("larger", 100, 50, want);
    }
    close_window();
}

static void t_bitmap(int grey)
{
    static ULONG palette[12] = { 0xffffffff, 0, 0,  0, 0xffffffff, 0,  0, 0, 0xffffffff,
                                 0xffffffff, 0xffffffff, 0xffffffff };
    static const ULONG greys[4] = { 0x000000, 0x3f3f3f, 0x7f7f7f, 0xbfbfbf };
    struct MUIP_Guigfx_BitMapInfo info;
    struct BitMap *bm = AllocBitMap(96, 48, 2, BMF_CLEAR, NULL);
    struct RastPort rp;
    int i;
    if (!bm) { check(0, "bitmap allocated"); return; }
    InitRastPort(&rp);
    rp.BitMap = bm;
    for (i = 0; i < 4; i++) {
        SetAPen(&rp, i);
        RectFill(&rp, (i & 1) * 48, (i >> 1) * 24, (i & 1) * 48 + 47, (i >> 1) * 24 + 23);
    }
    memset(&info, 0, sizeof info);
    info.Version = NEWIMAGE_BITMAPINFO_VERSION;
    info.Bitmap = bm;
    info.ColorTable = grey ? (ULONG *)(IPTR)MUIV_Guigfx_GreyPalette : palette;
    if (open_window(GuigfxObject,
            MUIA_Guigfx_BitmapInfo, (IPTR)&info,
            MUIA_Guigfx_Quality, MUIV_Guigfx_Quality_Best,
            MUIA_Guigfx_ScaleMode, NISMF_SCALEFREE | NISMF_KEEPASPECT_PICTURE,
        End)) {
        check_quarters(grey ? "grey bitmap" : "bitmap", 96, 48, grey ? greys : quad);
        resize(420, 320);
        check_quarters("larger", 96, 48, grey ? greys : quad);
    }
    close_window();
    FreeBitMap(bm);
}

/* 32x16, depth 2: pens 0..3 in quarters, as Intuition image data */
static UWORD image_data[2 * 16 * 2];

static void t_image(void)
{
    static ULONG palette[12] = { 0xffffffff, 0, 0,  0, 0xffffffff, 0,  0, 0, 0xffffffff,
                                 0xffffffff, 0xffffffff, 0xffffffff };
    struct Image img;
    struct MUIP_Guigfx_ImageInfo info;
    int y;
    for (y = 0; y < 16; y++) {
        /* plane 0: right half; plane 1: bottom half */
        image_data[y * 2] = 0x0000; image_data[y * 2 + 1] = 0xffff;
        image_data[32 + y * 2] = image_data[32 + y * 2 + 1] = y >= 8 ? 0xffff : 0;
    }
    memset(&img, 0, sizeof img);
    img.Width = 32; img.Height = 16; img.Depth = 2;
    img.ImageData = image_data;
    img.PlanePick = 3;
    memset(&info, 0, sizeof info);
    info.Version = NEWIMAGE_IMAGEINFO_VERSION;
    info.Image = &img;
    info.ColorTable = palette;
    if (open_window(GuigfxObject,
            MUIA_Guigfx_ImageInfo, (IPTR)&info,
            MUIA_Guigfx_ScaleMode, NISMF_SCALEFREE | NISMF_KEEPASPECT_PICTURE,
        End))
        check_quarters("image", 32, 16, quad);
    close_window();
}

static struct Library *GuiGFXBase;

static APTR make_quad_picture(void)
{
    static ULONG argb[100 * 50];
    int x, y;
    for (y = 0; y < 50; y++)
        for (x = 0; x < 100; x++)
            argb[y * 100 + x] = quad[(x >= 50) + 2 * (y >= 25)];
    struct TagItem t[] = { { GG_GGFX_PixelFormat, GG_PIXFMT_0RGB_32 }, { GG_GGFX_Independent, TRUE }, { TAG_DONE, 0 } };
    return GG_MakePictureA(GuiGFXBase, argb, 100, 50, t);
}

static void t_picture(void)
{
    APTR gp;
    IPTR got = 0;
    if (!(GuiGFXBase = OpenLibrary((APTR)"guigfx.library", 15))) {
        printf("  guigfx.library is not installed: skipped\n");
        return;
    }
    gp = make_quad_picture();
    check(gp != NULL, "guigfx picture made");
    if (gp && open_window(GuigfxObject,
            MUIA_Guigfx_Picture, (IPTR)gp,
            MUIA_Guigfx_ScaleMode, NISMF_SCALEFREE | NISMF_KEEPASPECT_PICTURE,
        End)) {
        check_quarters("guigfx picture", 100, 50, quad);
        get(pic, MUIA_Guigfx_Picture, &got);
        check((APTR)got == gp, "MUIA_Guigfx_Picture reads back the program's picture");
    }
    close_window();
    if (gp) GG_DeletePicture(GuiGFXBase, gp);
    CloseLibrary(GuiGFXBase);
}

static void t_getpic(const char *f)
{
    IPTR got = 0;
    struct Library *g = OpenLibrary((APTR)"guigfx.library", 15);
    if (open_window(file_object(f, NISMF_SCALEFREE | NISMF_KEEPASPECT_PICTURE))) {
        get(pic, MUIA_Guigfx_Picture, &got);
        printf("  picture %p, guigfx.library %s\n", (APTR)got, g ? "installed" : "missing");
        check(g ? got != 0 : 1, "a picture from a file reads back as a guigfx picture");
        if (got && g) {
            IPTR w = 0, h = 0;
            struct TagItem t[] = { { GG_PICATTR_Width, (IPTR)&w }, { GG_PICATTR_Height, (IPTR)&h }, { TAG_DONE, 0 } };
            GG_GetPictureAttrsA(g, (APTR)got, t);
            check(w == 100 && h == 50, "and has the file's size");
        }
    }
    close_window();
    if (g) CloseLibrary(g);
}

static void t_fix(const char *f)
{
    Object *o = GuigfxObject,
        MUIA_Guigfx_FileName, (IPTR)f,
        MUIA_Guigfx_Quality, MUIV_Guigfx_Quality_Best,
        MUIA_Guigfx_ScaleMode, NISMF_SCALEFREE | NISMF_KEEPASPECT_PICTURE,
        MUIA_Frame, MUIV_Frame_ImageButton,
        MUIA_FixWidth, 120,
        MUIA_FixHeight, 80,
    End;
    char other[256];
    strcpy(other, f);
    char *dot = strrchr(other, '.');
    if (dot) strcpy(dot, "2.iff");
    if (open_with((grp = HGroup, Child, (IPTR)HSpace(0), Child, (IPTR)o, Child, (IPTR)HSpace(0), End), o)) {
        printf("  object %dx%d\n", (int)_mwidth(pic), (int)_mheight(pic));
        check(_mwidth(pic) == 120 && _mheight(pic) == 80, "fixed 120x80");
        resize(500, 400);
        printf("  larger window: object %dx%d\n", (int)_mwidth(pic), (int)_mheight(pic));
        check(_mwidth(pic) == 120 && _mheight(pic) == 80, "still 120x80 in a larger window");
        set(pic, MUIA_Guigfx_FileName, other);
        pump(30);
        printf("  other file: object %dx%d\n", (int)_mwidth(pic), (int)_mheight(pic));
        check(_mwidth(pic) == 120 && _mheight(pic) == 80, "still 120x80 with another file");
    }
    close_window();
}

static void t_multi(const char *f)
{
    Object *o[4];
    int i;
    for (i = 0; i < 4; i++)
        o[i] = file_object(f, NISMF_SCALEFREE | NISMF_KEEPASPECT_PICTURE);
    if (!o[0] || !o[1] || !o[2] || !o[3]) {
        check(0, "four objects");
        for (i = 0; i < 4; i++) if (o[i]) MUI_DisposeObject(o[i]);
        return;
    }
    set(o[3], MUIA_Guigfx_FileName, "");
    if (open_with(ColGroup(2), Child, (IPTR)o[0], Child, (IPTR)o[1], Child, (IPTR)o[2], Child, (IPTR)o[3], End, o[0])) {
        resize(500, 320);
        for (i = 0; i < 4; i++) {
            char when[20];
            snprintf(when, sizeof when, "object %d", i);
            check_quarters_in(o[i], when, 100, 50, quad, 1);
        }
    }
    close_window();
}

static void t_cycle(const char *f)
{
    int i;
    ULONG before = 0, after;
    for (i = 0; i < 50; i++) {
        pic = file_object(f, NISMF_SCALEFREE | NISMF_KEEPASPECT_PICTURE);
        if (!pic) break;
        app = ApplicationObject, MUIA_Application_Base, (IPTR)"GUIGFXTEST",
            SubWindow, (IPTR)(win = WindowObject, MUIA_Window_Title, (IPTR)"cycle",
                WindowContents, (IPTR)(VGroup, Child, (IPTR)pic, End), End), End;
        if (!app) break;
        set(win, MUIA_Window_Open, TRUE);
        pump(2);
        close_window();
        if (i == 9) before = AvailMem(MEMF_ANY);
    }
    after = AvailMem(MEMF_ANY);
    check(i == 50, "50 objects created, shown and disposed");
    printf("  free memory after 10: %lu, after 50: %lu, difference %ld\n",
           (unsigned long)before, (unsigned long)after, (long)before - (long)after);
}

int main(int argc, char **argv)
{
    const char *mode = argc > 1 ? argv[1] : "INFO", *f = argc > 2 ? argv[2] : "quad.iff";
    if (argc > 3 && !freopen(argv[3], "w", stdout)) return 20;
    setvbuf(stdout, NULL, _IOLBF, 0);
    printf("START %s %s\n", mode, argc > 2 ? f : "");
    if (!strcmp(mode, "INFO")) t_info();
    else if (!strcmp(mode, "SCALE")) t_scale(f, NISMF_SCALEFREE | NISMF_KEEPASPECT_PICTURE);
    else if (!strcmp(mode, "ASPECT")) t_scale(f, NISMF_SCALEFREE | NISMF_KEEPASPECT_PICTURE | NISMF_KEEPASPECT_SCREEN);
    else if (!strcmp(mode, "RESIZE")) t_resize(f);
    else if (!strcmp(mode, "STRETCH")) t_stretch(f);
    else if (!strcmp(mode, "NOSCALE")) t_noscale(f);
    else if (!strcmp(mode, "FORMAT")) t_scale(f, NISMF_SCALEFREE | NISMF_KEEPASPECT_PICTURE);
    else if (!strcmp(mode, "SETFILE")) t_setfile(f);
    else if (!strcmp(mode, "MISSING")) t_missing(f);
    else if (!strcmp(mode, "BROKEN")) t_broken(f);
    else if (!strcmp(mode, "SHOWRECT")) t_showrect(f);
    else if (!strcmp(mode, "KEY")) t_key(f);
    else if (!strcmp(mode, "MASK")) t_mask(f);
    else if (!strcmp(mode, "BITMAP")) t_bitmap(0);
    else if (!strcmp(mode, "GREY")) t_bitmap(1);
    else if (!strcmp(mode, "IMAGE")) t_image();
    else if (!strcmp(mode, "PICTURE")) t_picture();
    else if (!strcmp(mode, "GETPIC")) t_getpic(f);
    else if (!strcmp(mode, "FIX")) t_fix(f);
    else if (!strcmp(mode, "MULTI")) t_multi(f);
    else if (!strcmp(mode, "CYCLE")) t_cycle(f);
    else { printf("unknown check\n"); return 20; }
    printf("%s %s\n", failures ? "FAIL" : "PASS", mode);
    return failures ? 10 : 0;
}

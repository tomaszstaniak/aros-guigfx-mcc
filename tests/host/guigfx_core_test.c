/* guigfx_core: placement, sizes, aspect correction and show rectangles. */
#include "guigfx_core.h"
#include <assert.h>
#include <stdio.h>

static void place(void)
{
    struct gg_place p;
    gg_place(0, 100, 50, 300, 300, &p);
    assert(p.w == 100 && p.h == 50 && p.x == 0 && p.y == 0);
    gg_place(GG_SCALEUP | GG_SCALEDOWN, 100, 50, 300, 200, &p);
    assert(p.w == 300 && p.h == 200 && p.x == 0 && p.y == 0);
    gg_place(GG_SCALEUP | GG_SCALEDOWN | GG_KEEPASPECT_PICTURE, 100, 50, 300, 300, &p);
    assert(p.w == 300 && p.h == 150 && p.x == 0 && p.y == 75);
    gg_place(GG_SCALEUP | GG_SCALEDOWN | GG_KEEPASPECT_PICTURE, 100, 50, 60, 300, &p);
    assert(p.w == 60 && p.h == 30 && p.y == 135);
    gg_place(GG_SCALEUP | GG_SCALEDOWN | GG_KEEPASPECT_PICTURE, 100, 50, 401, 100, &p);
    assert(p.h == 100 && p.w == 200 && p.x == 100);
    gg_place(GG_SCALEDOWN | GG_KEEPASPECT_SCREEN, 60, 60, 2, 2, &p);
    assert(p.w == 2 && p.h == 2);
    gg_place(GG_SCALEUP | GG_KEEPASPECT_PICTURE, 3, 1000, 1, 1, &p);
    assert(p.w == 1 && p.h == 1);
    gg_place(GG_SCALEUP, 0, 0, 0, 0, &p);
    assert(p.w == 1 && p.h == 1);
}

static void minmax(void)
{
    long a, b, c, d, e, f;
    gg_minmax(0, 100, 50, 10000, &a, &b, &c, &d, &e, &f);
    assert(a == 100 && b == 50 && c == 100 && d == 50 && e == 100 && f == 50);
    gg_minmax(GG_SCALEUP | GG_SCALEDOWN, 100, 50, 10000, &a, &b, &c, &d, &e, &f);
    assert(a == 2 && b == 2 && c == 100 && d == 50 && e == 10000 && f == 10000);
    gg_minmax(GG_SCALEUP, 100, 50, 10000, &a, &b, &c, &d, &e, &f);
    assert(a == 100 && b == 50 && e == 10000);
}

static void correct(void)
{
    long w, h;
    gg_correct(320, 256, 1, 1, 44, 44, &w, &h);
    assert(w == 320 && h == 256);
    /* Lores PAL pixels (10:11) on square screen pixels: taller. */
    gg_correct(320, 256, 10, 11, 22, 22, &w, &h);
    assert(w == 320 && h == 282);
    /* Pixels twice as tall as wide (1:2) on square pixels: twice the rows. */
    gg_correct(640, 200, 1, 2, 1, 1, &w, &h);
    assert(w == 640 && h == 400);
    gg_correct(100, 100, 2, 1, 1, 1, &w, &h);
    assert(w == 200 && h == 100);
    /* Square picture pixels on a screen of wide pixels (2:1). */
    gg_correct(100, 100, 1, 1, 2, 1, &w, &h);
    assert(w == 100 && h == 200);
    gg_correct(100, 100, 0, 1, 1, 1, &w, &h);
    assert(w == 100 && h == 100);
}

static void clip(void)
{
    long a = 10, b = 5, c = 50, d = 40;
    gg_clip_rect(100, 30, &a, &b, &c, &d);
    assert(a == 10 && b == 5 && c == 50 && d == 30);
    a = -3; b = 0; c = 0; d = 0;
    gg_clip_rect(100, 30, &a, &b, &c, &d);
    assert(a == 0 && b == 0 && c == 100 && d == 30);
    a = 60; b = 0; c = 20; d = 10;
    gg_clip_rect(100, 30, &a, &b, &c, &d);
    assert(a == 0 && c == 100);
}

int main(void)
{
    place();
    minmax();
    correct();
    clip();
    puts("PASS guigfx core: placement, minmax, aspect correction, show rectangles");
    return 0;
}

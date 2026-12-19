/* SPDX-License-Identifier: MIT */
/*
 * Guigfx-Demo: a picture that follows the window's size.
 *
 *   Guigfx-Demo [FILE] picture [QUALITY 0-3] [STRETCH] [KEY 0xRRGGBB]
 *
 * Without STRETCH the picture keeps its proportions; KEY makes one colour
 * see-through. A file requester picks another picture.
 */
#include <libraries/mui.h>
#include <libraries/asl.h>
#include <dos/dos.h>
#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <mui/Guigfx_mcc.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    SIPTR args[4] = { 0, 0, 0, 0 };
    struct RDArgs *rd = ReadArgs((CONST_STRPTR)"FILE/A,QUALITY/N,STRETCH/S,KEY", args, NULL);
    Object *app, *win, *pic, *pop, *str;
    ULONG sigs = 0, key = 0;
    LONG quality = MUIV_Guigfx_Quality_Best;

    if (!rd) {
        PrintFault(IoErr(), (CONST_STRPTR)"Guigfx-Demo");
        return RETURN_FAIL;
    }
    if (args[1]) quality = *(LONG *)args[1];
    if (args[3]) key = strtoul((const char *)args[3], NULL, 0);
    pic = GuigfxObject,
        MUIA_Guigfx_FileName, args[0],
        MUIA_Guigfx_Quality, quality,
        MUIA_Guigfx_ScaleMode, args[2] ? NISMF_SCALEFREE : NISMF_SCALEFREE | NISMF_KEEPASPECT_PICTURE,
        MUIA_Guigfx_Transparency, args[3] ? NITRF_RGB | NITRF_MASK : NITRF_MASK,
        MUIA_Guigfx_TransparentColor, key,
    End;
    if (!pic) {
        printf("Guigfx-Demo: cannot show %s (is Guigfx.mcc installed?)\n", (char *)args[0]);
        FreeArgs(rd);
        return RETURN_FAIL;
    }
    app = ApplicationObject,
        MUIA_Application_Title, (IPTR)"Guigfx-Demo",
        MUIA_Application_Base, (IPTR)"GUIGFXDEMO",
        SubWindow, (IPTR)(win = WindowObject,
            MUIA_Window_Title, (IPTR)"Guigfx-Demo",
            MUIA_Window_ID, MAKE_ID('G','G','F','X'),
            WindowContents, (IPTR)(VGroup,
                Child, (IPTR)pic,
                Child, (IPTR)(pop = PopaslObject,
                    MUIA_Popstring_String, (IPTR)(str = StringObject, StringFrame,
                        MUIA_String_Contents, args[0], End),
                    MUIA_Popstring_Button, (IPTR)PopButton(MUII_PopFile),
                    ASLFR_TitleText, (IPTR)"Picture",
                End),
            End),
        End),
    End;
    if (!app) {
        MUI_DisposeObject(pic);
        FreeArgs(rd);
        return RETURN_FAIL;
    }
    DoMethod(win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (IPTR)app, 2,
             MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
    DoMethod(str, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime, (IPTR)pic, 3,
             MUIM_Set, MUIA_Guigfx_FileName, MUIV_TriggerValue);
    set(win, MUIA_Window_Open, TRUE);
    while (DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs) != (ULONG)MUIV_Application_ReturnID_Quit)
        if (sigs && ((sigs = Wait(sigs | SIGBREAKF_CTRL_C)) & SIGBREAKF_CTRL_C))
            break;
    MUI_DisposeObject(app);
    FreeArgs(rd);
    (void)pop;
    return RETURN_OK;
}

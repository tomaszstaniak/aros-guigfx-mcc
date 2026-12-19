/* SPDX-License-Identifier: MIT */
/* ggtool: what the Install and Uninstall scripts of Guigfx.mcc ask.
 *
 *   ggtool                 RC 0: the programs of this package run here
 *   ggtool SAME a b        RC 0 when both files exist and are equal, else 5
 *   ggtool OURS file       RC 0 when file is this Guigfx.mcc (its version
 *                          string names zunekit), else 5
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <string.h>

static LONG same(CONST_STRPTR a, CONST_STRPTR b)
{
    BPTR fa = Open(a, MODE_OLDFILE), fb = Open(b, MODE_OLDFILE);
    static UBYTE ba[4096], bb[4096];
    LONG na, nb, rc = RETURN_WARN;

    if (fa && fb) {
        for (;;) {
            na = Read(fa, ba, sizeof ba);
            nb = Read(fb, bb, sizeof bb);
            if (na < 0 || nb < 0 || na != nb || memcmp(ba, bb, na))
                break;
            if (na == 0) {
                rc = RETURN_OK;
                break;
            }
        }
    }
    if (fa) Close(fa);
    if (fb) Close(fb);
    return rc;
}

static LONG ours(CONST_STRPTR f)
{
    static const char mark[] = "Guigfx.mcc 20.";
    static const char kit[] = "zunekit";
    static UBYTE buf[65536];
    BPTR fh = Open(f, MODE_OLDFILE);
    LONG n, i, rc = RETURN_WARN, got_mark = 0, got_kit = 0;

    if (!fh)
        return RETURN_WARN;
    while ((n = Read(fh, buf, sizeof buf)) > 0) {
        for (i = 0; i + (LONG)sizeof kit <= n; i++) {
            if (!memcmp(buf + i, mark, sizeof mark - 1)) got_mark = 1;
            if (!memcmp(buf + i, kit, sizeof kit - 1)) got_kit = 1;
        }
    }
    Close(fh);
    if (got_mark && got_kit)
        rc = RETURN_OK;
    return rc;
}

int main(int argc, char **argv)
{
    if (argc == 1)
        return RETURN_OK;
    if (argc == 4 && !strcmp(argv[1], "SAME"))
        return same((CONST_STRPTR)argv[2], (CONST_STRPTR)argv[3]);
    if (argc == 3 && !strcmp(argv[1], "OURS"))
        return ours((CONST_STRPTR)argv[2]);
    PutStr((CONST_STRPTR)"ggtool [SAME a b | OURS file]\n");
    return RETURN_ERROR;
}

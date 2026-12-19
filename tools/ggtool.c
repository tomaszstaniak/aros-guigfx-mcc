/* SPDX-License-Identifier: MIT */
#include <exec/types.h>
#include <dos/dos.h>
#include <proto/dos.h>
#include <string.h>
#include "payload.h"

#define CLASS "SYS:Classes/Zune/Guigfx.mcc"
#define SOURCE "Classes/Zune/Guigfx.mcc"
#define STATE "SYS:Classes/Zune/Guigfx-20.0-r2"
#define SAVED STATE "/original"
#define RECORD STATE "/original.check"
#define FRESH STATE "/fresh"
#define TEMP STATE "/pending"

static LONG error(const char *message)
{
    PutStr((CONST_STRPTR)message);
    PutStr((CONST_STRPTR)"\n");
    return RETURN_FAIL;
}

/* Only a definite absence allows a new file to take a name. */
static int exists(const char *path)
{
    BPTR lock = Lock((CONST_STRPTR)path, SHARED_LOCK);
    if (!lock) return IoErr() == ERROR_OBJECT_NOT_FOUND ? 0 : -1;
    UnLock(lock);
    return 1;
}

static int exact(const char *path)
{
    static unsigned char buf[4096];
    BPTR f = Open((CONST_STRPTR)path, MODE_OLDFILE);
    size_t pos = 0;
    LONG n;
    if (!f) return 0;
    while ((n = Read(f, buf, sizeof buf)) > 0) {
        if ((size_t)n > sizeof payload - pos || memcmp(buf, payload + pos, n))
            break;
        pos += n;
    }
    Close(f);
    return n == 0 && pos == sizeof payload;
}

static int copy_new(const char *from, const char *to)
{
    static unsigned char buf[4096];
    BPTR in, out;
    LONG n;
    if (exists(to) != 0) return 0;
    in = Open((CONST_STRPTR)from, MODE_OLDFILE);
    if (!in) return 0;
    out = Open((CONST_STRPTR)to, MODE_NEWFILE);
    if (!out) { Close(in); return 0; }
    while ((n = Read(in, buf, sizeof buf)) > 0)
        if (Write(out, buf, n) != n) break;
    Close(in);
    return Close(out) && n == 0;
}

static LONG same(const char *a, const char *b)
{
    BPTR fa =  Open((CONST_STRPTR)a, MODE_OLDFILE), fb = Open((CONST_STRPTR)b, MODE_OLDFILE);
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


static int valid_state(void)
{
    int saved = exists(SAVED);
    if (exists(TEMP) != 0 || saved < 0) return 0;
    if (saved)
        return exists(FRESH) == 0 && same(SAVED, RECORD) == RETURN_OK;
    return exists(RECORD) == 0 && exact(FRESH);
}

static int move_new(const char *from, const char *to)
{
    return exists(to) == 0 && Rename((CONST_STRPTR)from, (CONST_STRPTR)to);
}

static LONG install(void)
{
    int prior = exists(CLASS);
    BPTR lock;
    if (prior < 0) return error("Cannot check installed class.");
    if (exists(STATE) != 0) {
        if (exact(CLASS) && valid_state()) {
            PutStr((CONST_STRPTR)"Already installed.\n");
            return RETURN_OK;
        }
        return error("Existing r2 records or changed class. Check " STATE ".");
    }
    lock = CreateDir((CONST_STRPTR)STATE);
    if (!lock) return error("Cannot reserve " STATE ".");
    UnLock(lock);
    if (!copy_new(SOURCE, TEMP) || !exact(TEMP))
        return error("Staging failed. Check " STATE ".");
    if (prior) {
        if (!copy_new(CLASS, RECORD) || same(CLASS, RECORD) != RETURN_OK ||
            !move_new(CLASS, SAVED))
            return error("Cannot save class. Check " STATE ".");
    } else if (!copy_new(SOURCE, FRESH) || !exact(FRESH))
        return error("Cannot write installation record. Check " STATE ".");

    if (!move_new(TEMP, CLASS)) {
        if (prior && (!move_new(SAVED, CLASS) || same(CLASS, RECORD) != RETURN_OK))
            return error("Restore failed. Original retained in " STATE ".");
        return error("Install failed. Check " STATE ".");
    }
    if (!exact(CLASS)) return error("Verification failed. Keep " STATE " for recovery.");
    PutStr((CONST_STRPTR)"Guigfx.mcc installed. Restart applications or AROS.\n");
    return RETURN_OK;
}

static LONG uninstall(void)
{
    int prior;
    if (!exact(CLASS) || !valid_state())
        return error("Class or r2 records missing or changed. Nothing removed.");
    prior = exists(SAVED);
    if (prior < 0 || !move_new(CLASS, TEMP))
        return error("Cannot move installed class. Close applications and retry.");
    if (prior && !move_new(SAVED, CLASS)) {
        if (!move_new(TEMP, CLASS) || !exact(CLASS))
            return error("Recovery failed. Keep " STATE " for manual recovery.");
        return error("Restore failed. Installed class put back.");
    }
    if ((prior ? same(CLASS, RECORD) != RETURN_OK : exists(CLASS) != 0) ||
        !exact(TEMP) || !DeleteFile((CONST_STRPTR)TEMP) ||
        !DeleteFile((CONST_STRPTR)(prior ? RECORD : FRESH)) ||
        !DeleteFile((CONST_STRPTR)STATE))
        return error("Removal incomplete. Check " CLASS " and " STATE ".");
    PutStr((CONST_STRPTR)(prior ? "Previous class restored.\n" : "Class removed.\n"));
    return RETURN_OK;
}

int main(int argc, char **argv)
{
    if (argc == 4 && !strcmp(argv[1], "SAME"))
        return same(argv[2], argv[3]);
    if (argc != 2 || !exact(SOURCE)) return error("Missing or altered package class.");
    if (!strcmp(argv[1], "INSTALL")) return install();
    if (!strcmp(argv[1], "UNINSTALL")) return uninstall();
    return RETURN_FAIL;
}

"""Exercise the real installer with a small DOS file API shim and injected I/O errors."""
from pathlib import Path
import subprocess
import tempfile
import os

root = Path(__file__).resolve().parents[2]
shim = r"""
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <string.h>
typedef FILE *BPTR;
typedef long LONG;
typedef const char *CONST_STRPTR;
typedef unsigned char UBYTE;
#define RETURN_OK 0
#define RETURN_WARN 5
#define RETURN_FAIL 20
#define MODE_OLDFILE "rb"
#define MODE_NEWFILE "wb"
#define SHARED_LOCK 0
#define ERROR_OBJECT_NOT_FOUND ENOENT
#define IoErr() errno
#define PutStr(s) fputs(s, stdout)
#define UnLock(f) ((void)(f))
#define Open fopen
#define Close(f) (!fclose(f))
#define Lock(p,m) (stat(p,&(struct stat){0}) ? NULL : stdout)
#define CreateDir(p) (mkdir(p,0700) ? NULL : stdout)
static const unsigned char payload[] = "fixture";
static int fault(const char *p) {
    return getenv("FAULT") && !strcmp(getenv("FAULT"),p);
}
static LONG Read(BPTR f, void *b, size_t n) {
    LONG r=fread(b,1,n,f);
    return ferror(f) ? -1 : r;
}
#define Write(f,b,n) (fault("write") ? -1L : (LONG)fwrite(b,1,n,f))
#define Rename(a,b) (!fault(a) && !rename(a,b))
#define DeleteFile(p) (!fault("delete") && !remove(p))
"""
with tempfile.TemporaryDirectory() as tmp:
    base = Path(tmp)
    src = base / 'installer.c'
    src.write_text(shim + '\n'.join(line for line in (root/'tools/ggtool.c').read_text().splitlines()
                                    if not line.startswith('#include')))
    exe = base / 'test'
    subprocess.run(['cc','-Wall','-Wextra','-Werror','-fsanitize=address,undefined',
                    str(src),'-o',str(exe)],check=True)
    for case in ('normal','write','swap','delete','restore','collision','tamper','package'):
        cwd = base / case
        target = cwd / 'SYS:Classes/Zune/Guigfx.mcc'
        state = target.parent / 'Guigfx-20.0-r2'
        source = cwd / 'Classes/Zune/Guigfx.mcc'
        for f, data in [(target,b'original'),(source,b'fixture\0')]:
            f.parent.mkdir(parents=True)
            f.write_bytes(data)
        def run(action, expected=0, fault=''):
            rc = subprocess.run([exe,action],cwd=cwd,env={**os.environ,'FAULT':fault}).returncode
            assert rc == expected, (case,action,rc)
        if case in ('write','swap','collision','package'):
            if case == 'collision':
                state.mkdir()
            if case == 'package':
                source.write_bytes(b'changed')
            run('INSTALL',20,{'swap':'SYS:Classes/Zune/Guigfx-20.0-r2/pending',
                              'write':'write'}.get(case,''))
            assert target.read_bytes() == b'original'
            continue
        run('INSTALL')
        run('INSTALL')
        if case == 'restore':
            run('UNINSTALL',20,'SYS:Classes/Zune/Guigfx-20.0-r2/original')
            assert target.read_bytes() == source.read_bytes()
        if case == 'tamper':
            (state/'original').write_bytes(b'foreign')
            run('UNINSTALL',20)
            assert target.read_bytes() == source.read_bytes()
            continue
        if case == 'delete':
            run('UNINSTALL',20,'delete')
        else:
            run('UNINSTALL')
            assert not state.exists()
        assert target.read_bytes() == b'original'
print('PASS installer')

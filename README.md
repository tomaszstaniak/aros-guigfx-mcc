# Guigfx.mcc for AROS

A Zune (MUI) class that shows a picture and scales it to the space its object gets. It is a new, MIT-licensed implementation of the interface of Guigfx.mcc 19 by Matthias Bethke (1999-2000): programs built against `Guigfx_mcc.h` use it without being rebuilt. Pictures are read through the system's datatypes and scaled by the class itself, with [zunekit](https://github.com/tomaszstaniak/zunekit), so neither guigfx.library nor render.library is needed.

Targets: AROS x86_64 ABIv1 (mainline) and AROS x86_64 ABIv11.

## Installing

Download the archive for your system, unpack it, and in a Shell:

    CD <unpacked drawer>
    Execute Install

Close applications using the class before running the installer. Keep the unpacked package and the installation record in `SYS:Classes/Zune/Guigfx-20.0-r2`. Run `Execute Uninstall` from the r2 package to restore the previous class or remove a fresh install. A changed class or inconsistent backup stops removal.

Installing over r1 preserves r1 as the previous class. The class binaries are identical. Use only the r2 scripts while r2 is installed. Old `.old` and `.previous` files stay untouched. See the [package instructions](packaging/ReadMe.in) for recovery.

`Demo/Guigfx-Demo FILE <picture>` shows a picture in a window that can be resized.

## For programmers

- [API](docs/api.md): attributes, values, structures and what each does.
- [Design](docs/design.md): what lives in zunekit and what in the class.
- The header is `include/mui/Guigfx_mcc.h`; the attribute values and structure layouts are those of the original header.

Programs of our own that only need a scaled picture can use zunekit directly (`zk_picture`, `zk_resample`, `zk_imageview`) and need no external class.

## Building

Python 3, cross compilers for x86_64 AROS and an SDK for each ABI are needed. Copy `local.env.example` to `local.env` and set the paths, then:

    scripts/build.sh v1        # build/v1: Guigfx.mcc, Guigfx-Demo, guigfxtest, ggtool
    scripts/build.sh v11
    scripts/package.sh v1      # dist/v1/Guigfx-mcc-<version>-r<N>-aros-x86_64-abiv1-pc.zip
    scripts/package.sh v11
    scripts/package.sh source  # in a Git checkout only

The same sources give the same binaries. Host tests of the size arithmetic:

    mkdir -p build/host
    python3 tests/host/installer.py
    cc -std=gnu99 -Wall -Wextra -Werror -Isrc -o build/host/gg-test tests/host/guigfx_core_test.c src/guigfx_core.c && build/host/gg-test

`tests/guest/guigfxtest` runs inside AROS against whichever Guigfx.mcc is installed; see the comment at its top for the checks and `tests/data` for the pictures.

## Licence

MIT, see [LICENSE](LICENSE). `third_party/zunekit` is zunekit (MIT), pinned in `third_party/zunekit/PIN`. The interface is that of Guigfx.mcc by Matthias Bethke; no code of the original class is included.

# Guigfx.mcc 20.0 r2

This revision updates the installer for AROS x86_64 ABIv1 and ABIv11. The class is unchanged from r1. The installer checks the package and keeps a separate recovery drawer. Uninstall checks the exact class and backup before making changes. Existing .old and .previous files stay untouched.

## What it does

- Shows a picture from a file (any format the system's datatypes read), a bitmap, an Intuition image or a guigfx.library picture, and scales it to its object, with or without its proportions.
- Transparency from the picture's alpha channel, an ILBM transparent pen or a chosen colour, drawn smoothly over the window's background.
- Needs neither guigfx.library nor render.library, and so shows palette pictures correctly also where guigfx.library 20.1 does not.

## Installation

Close applications using the class. Unpack the archive for your system and run `Execute Install` in its drawer. The class that was installed before is kept and `Execute Uninstall` puts it back. Keep the unpacked package and SYS:Classes/Zune/Guigfx-20.0-r2. If you install over r1, uninstalling r2 restores r1. Use only the r2 scripts while r2 is installed. Restart running programs, or AROS, to use the new class everywhere.

## Known limits

- ILBM pictures with a mask plane show without the mask (as with the original class): AROS' ilbm.datatype does not pass the plane on.
- No dithering on screens of up to 256 colours.
- Some programs, iGame among them, use the class only when guigfx.library and render.library are installed, because they check for them themselves.

Licence: MIT. Source: Guigfx-mcc-20.0-r2-source.zip.

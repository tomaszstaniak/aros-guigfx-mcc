# Guigfx.mcc 20.0 r1

A new implementation of Guigfx.mcc for AROS x86_64 ABIv1 (mainline) and ABIv11. Programs written for Guigfx.mcc 19 by Matthias Bethke use it without being rebuilt.

## What it does

- Shows a picture from a file (any format the system's datatypes read), a bitmap, an Intuition image or a guigfx.library picture, and scales it to its object, with or without its proportions.
- Transparency from the picture's alpha channel, an ILBM transparent pen or a chosen colour, drawn smoothly over the window's background.
- Needs neither guigfx.library nor render.library, and so shows palette pictures correctly also where guigfx.library 20.1 does not.

## Installation

Unpack the archive for your system and run `Execute Install` in its drawer. The class that was installed before is kept and `Execute Uninstall` puts it back. Restart running programs, or AROS, to use the new class everywhere.

## Known limits

- ILBM pictures with a mask plane show without the mask (as with the original class): AROS' ilbm.datatype does not pass the plane on.
- No dithering on screens of up to 256 colours.
- Some programs, iGame among them, use the class only when guigfx.library and render.library are installed, because they check for them themselves.

Licence: MIT. Source: Guigfx-mcc-20.0-r1-source.zip.

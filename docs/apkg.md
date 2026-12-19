# apkg integration

The class is a system extension: it belongs in `SYS:Classes/Zune/Guigfx.mcc`, may replace a class that is already there, and is used by programs that are running. apkg 0.8 installs applications into their own drawer and has no way to put a file into `SYS:Classes`, to keep the replaced file or to put it back on removal. Support for such packages in apkg 0.9 is being worked on separately; until then the package ships with `Install` and `Uninstall` scripts.

What the package needs from apkg:

1. Install one file to `SYS:Classes/Zune/Guigfx.mcc`, refusing the wrong ABI before writing anything (the kit checks `posixc.library` for ABIv1 and `crt.library` for ABIv11, then runs one of its programs).
2. Keep a file it replaces, and put it back when the package is removed or downgraded (r2 uses a dedicated recovery drawer and checks the backup before restoring it).
3. Leave a class that is not the package's own alone on removal (byte comparison with the embedded payload).
4. Tell the user that running programs keep the old class until they quit or AROS restarts.
5. Optional developer files: `Developer/include/mui/Guigfx_mcc.h`.

The archive is laid out for that: `Classes/Zune/Guigfx.mcc`, `Developer/include/mui/Guigfx_mcc.h`, `Demo/`, `Tools/ggtool`, `Install`, `Uninstall`, `ReadMe`, `LICENSE`, `Licences/`, `SHA256SUMS`.

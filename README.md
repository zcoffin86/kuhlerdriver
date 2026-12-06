# Antec Kühler H2O 920 Linux Driver (`kuhlerdriver`)

This repository contains the Linux userspace daemon (`kuhlerd`) and control utility (`kuhler_ctl`) for the Antec Kühler H2O 920 (`2433:b111` Asetek 690LC) with fixes for building on modern GCC / Ubuntu 26.

## Original Project & Attribution
Based on **kuhlerdriver** originally published on SourceForge (`https://sourceforge.net/projects/kuhlerdriver/`) by the original author(s) (including `kuhler_920.c` / Alpha Geek and `libusb-1.0` contributors), licensed under the GNU General Public License (GPL v3). Check `CHANGELOG`, `INSTALL`, `USAGE`, and the source file headers for original project details and license terms.

## Build & Run
```bash
make
sudo ./kuhlerd
sudo ./kuhler_ctl -m1 -s 35 -f 55

```



# Floppies for Amiga MINIX 1.5.10.2

The complete set of 720 KB floppies for the 1.5.10.2 update, in the same
format and with the same names as `emu/images/1.5.10.1/floppies/`. The boot
disk is not here; it is built from `../boot.lzh` with `utils/lha2adf.sh`
(main README, section 5a).

The floppies were made from the 1.5.10.1 set inside MINIX itself, in
FS-UAE (December 2026), following `INSTALL` from `../src.tar.Z`: the
sources were patched in MINIX 1.5.10.1, the library, `ps` and `login` were
compiled in MINIX 1.5.10.2. The run was automated (the commands were typed
into the emulated Amiga by a script); section (4) describes the same steps
for doing it by hand, in a slightly tidier order. The dates of the changed
files are the dates of that run.

| Image | Contents | Origin |
|---|---|---|
| `disk02` | root file system | 1.5.10.1, new files in `/etc`, new device files (1), new `/bin/login` (3) |
| `disk03` | system binaries #1 (`/usr`) | 1.5.10.1, unchanged |
| `disk04` | system binaries #2 | 1.5.10.1, unchanged |
| `disk05` | system binaries #3 | 1.5.10.1, new `bin/ps` (3) |
| `disk06` | C compiler | 1.5.10.1, patched include files (2), new `lib/libc.a` (3) |
| `disk07` | operating system sources | 1.5.10.1, sources patched (2) |
| `disk08` | command sources #1 | 1.5.10.1, new `login.c` and `ps.c` (2) |
| `disk09` | command sources #2 | 1.5.10.1, unchanged |

"Unchanged" means the same files; disk03 differs from the 1.5.10.1 image
only in the order of its blocks, because `/etc/rc` writes a login record
(`adm/wtmp`) there at every boot, which was removed again.

## What 1.5.10.2 brings

1.5.10.2 is the second Amiga MINIX update, by Michael Brouwer. The files
in `..` are the official release that he posted on 31 December 1991; it
differs from a first version he had put on his FTP server on 18 December
(new `rs232.c`, `ps.c`, `login.c`, `README.VDU` and `/etc` files, see (5)).
According to `../src.README`: virtual consoles (four, switched with
ALT + F1 … F4), scrolling with the copper (about ten times faster), a
blinking cursor, a screen blanker (after three minutes), black text on a
white screen, more VT100 escape sequences, a new serial driver, faster
string and division routines in the C library, a `login` that starts the
shell as `-sh`, and the `ps` of MINIX 1.6. The new kernel is on the boot
disk `../boot.lzh` and does not have to be compiled.

## (1) Files for the root disk

From `src.tar.Z` to disk02, as `INSTALL` asks:

| From `src.tar.Z` | To |
|---|---|
| `etc/gettydefs`, `issue`, `motd`, `psdatabase`, `ttys`, `ttytype` | `/etc` |
| `etc/termcap.ntsc` | `/etc/termcap` |
| `Makedev` | `/dev/Makedev`, then run in `/dev` |
| – | `/etc/getty`, a copy of `/usr/bin/getty` from disk04 (see below) |

`termcap.ntsc` is the right one because the kernel on the boot disk shows
25 lines (`PAL_SCREEN` is not defined; `termcap.pal` is for 32 lines).

`Makedev` creates the devices of the virtual consoles (`tty2`, `tty3`;
`tty4` is now the serial port) and the hard disk devices under their new
names (`xt0…`, `s0l0…`, `s6l0…`). Before running it the old hard disk
devices (`hd*`, `rhd*`) are removed, as in `../../1.5.10.1/HOWTOINSTALL`;
otherwise the root disk runs out of i-nodes. For the devices that already
exist `Makedev` reports "mknod: File exists".

**`/etc/getty`** is the only addition that `INSTALL` does not mention. The
new `/etc/ttys` starts `/etc/getty` on all consoles and the serial line
(first digit `2`), but the Amiga floppies have `getty` only in `/usr/bin` on
disk04, which is not mounted at boot. Without `/etc/getty` the new `init`
prints "init: couldn't exec login" and nobody can log in. With it, every
console shows the contents of `/etc/issue` and "Console login please:".

That `/etc/getty` must exist is no invention of ours: `init.c` itself says
"If any of the /etc/tty entries start with a 2, the file /etc/getty must
exist", and in 1992 several users ran into the same problem and solved it
the same way (see (5)). The other solution of that time was to start
`login` directly, as in 1.5.10.1: first digit `1` instead of `2` in
`/etc/ttys` (Michael Hitch used `100`, `1f1`, `1f2`, `1f3`, `0f4`, with the
serial line switched off). This set keeps the `ttys` of the update.

## (2) The source part of the update

`src.tar.Z` holds patches, new files and a CRC list for every directory.
As in 1.5.10.1 the sources on disk07 and disk08 are `ar` archives
compressed with `compress` (`SRC*.a.Z`); each one is unpacked, patched,
checked against the CRC list of the update and packed again:

| From `src.tar.Z` | To |
|---|---|
| `src/kernel/kernel.patch` (14 files), new `con.c`, `kbd.c`, `proto.h`, `rs232.c`, `tty.c`, `tty.h`, `vdu.c`, `Makefile` | disk07 `/src/kernel/SRC1.a.Z`, `SRC2.a.Z` |
| `src/fs/fs.patch` (`main.c`, `open.c`, `proto.h`), `Makefile` | disk07 `/src/fs/SRC.a.Z` |
| `src/mm/Makefile` | disk07 `/src/mm/SRC.a.Z` |
| `src/tools/tools.patch` (`init.c`), `Makefile` | disk07 `/src/tools/SRC.a.Z` |
| `src/lib/Makefile`, `LIBORDER.ASS`, `LIBORDER.C` (replace `LIBORDER`) | disk07 `/src/lib/SRC.a.Z` |
| `src/lib/M68000/Makefile`, `_dvi.s`, `_dvu.s` | disk07 `/src/lib/M68000/SRC.a.Z` |
| `src/lib/ansi/Makefile`, new `vfprintf.c` | disk07 `/src/lib/ansi/SRC.a.Z` |
| `src/lib/other/Makefile`, `src/lib/posix/Makefile` | disk07 `/src/lib/other/`, `posix/SRC.a.Z` |
| `src/lib/string.68k/` (new: `Makefile`, 22 `.s` files) | disk07 `/src/lib/string.68k/SRC.a.Z` (new) |
| `src/Makefile` (new, builds kernel, mm, fs and tools) | disk07 `/src/Makefile` |
| `src/commands/commands.patch` (`login.c`) | disk08 `/src/commands/SRCkl.a.Z` |
| `src/commands/ps.c` | disk08 `/src/commands/SRCop.a.Z` |
| `include/minix/minix.patch` (`com.h`, `config.h`), `include/sys/sys.patch` (`wait.h`) | disk06 `/include/minix/`, `/include/sys/` |

All hunks apply without fuzz or rejects, and `crc` gives exactly the
values of the update's CRC lists. Two expected exceptions: `kernel.crc`
does not list `stwini.c` (a kernel file the update does not touch), and in
`include.crc` the value for `mathconst.h` differs (the update does not
touch that file either; it is the same as in 1.5.10 and 1.5.10.1).

`ar rl` replaces the members in place, so the order in the archives stays
as it was. `kernel.patch` holds all the kernel changes, so both kernel
archives are unpacked into one directory.

## (3) Library, `ps` and `login`

`INSTALL` asks for a new C library and a new `ps` and `login`, built with
it. The kernel, `mm`, `fs` and `init` are on the boot disk and are not
compiled (`INSTALL`: "Type `make` in the /usr/src directory" is only
needed for your own kernel).

- **`libc.a`** – all 230 or so files of `ansi`, `posix`, `other` and
  `M68000` compiled with the MINIX C compiler, then `libc.a` assembled by
  the library `Makefile`. The `Makefile` lets you choose between the C
  string functions (`LIBORDER.C`) and the new machine-language ones
  (`string.68k`, `LIBORDER.ASS`, the default). **This set uses the C string
  functions**, for two reasons:
  - The machine-language `memcpy` and `memmove` read the length as a word
    into `d7` but then add the whole long register to the pointers
    (`move.w 16(a6),d7` … `add.l d7,a5` in `memcpy.s`): if the upper half of
    `d7` is not zero, overlapping copies go to wrong addresses.
  - Others ran into the same problem: a kernel built with `string.68k`
    crashes at boot (English Amiga Board, thread "Minix", 2019).

  `string.68k` is nevertheless compiled (all `.s` files assemble without
  errors) and its sources are on disk07, so you can build the other
  variant with `make libc.a`. `head.o`, `crtso.o` and `end.o` came out
  identical to the old ones.
- **`ps`** (MINIX 1.6 `ps`, needs `../kernel`, `../mm`, `../fs` headers)
  and **`login`** – compiled with `cc -O -D_MINIX -D_POSIX_SOURCE`, as the
  commands `Makefile` does it, and stripped (like all programs on the
  floppies). They replace `/bin/ps` on disk05 and `/bin/login` on disk02;
  owner and mode (set-uid `login`, set-gid `ps`) stay as they were. They
  get the compiler's default of 64 KB memory (`chmem` is not needed: the
  1.5.10.1 `chmem +8192` was for programs built before 1.5.10.1).

**Known problem: the new `ps` does not run on a 68000.** On the emulated
A500 `ps` stops the system ("exception 3 caused signal 10 to pid 0"); with
a 68020 it ends with "Illegal instruction – core dumped". The old `ps`
(1.5.10.1) runs, but shows wrong values, because the kernel tables have
changed. `/etc/psdatabase` from the update matches the kernel on the boot
disk (checked: `_tasktab` at 0xBEF4 holds TTY, IDLE, PRINTR …), so the
cause is still open. It is not the library: `ps` crashes the same way
with the machine-language and with the C string functions. Nor is it
`getty`: with `login` started directly the crash is the same. The `ps` bug
reported by Michael Hitch in December 1991 (`get_args` returned the address
of a local array) is fixed in this `ps.c`, and Michael Brouwer wrote that
`ps` "works properly now"; probably he used a 68020 or 68030 machine. A
similar lock-up ("exception nn caused signal mm to process 0", A3000,
September 1992) was reported but never answered (see (5)). Do not call
`ps` on an A500 for now.

## (4) How to do it

Everything is done inside MINIX with its own `tar`, `compress`, `ar`,
`patch`, `crc`, `make` and `cc`, as it was meant in 1991. On the host only
`gzip` and `truncate` are needed, to put the update on a floppy. MINIX
reads and writes the floppies at the speed of a real floppy drive, and the
emulated 68000 compiles one C file in one to two minutes. Count on about
three hours for steps C–E and about six hours for step F.

### A. Prepare the floppies (host)

Four drives are used, as for 1.5.10.1: DF0: (boot disk, then the `/usr`
disk), DF1: (the root disk, then the disk to be changed), DF2: an *update
floppy* mounted on `/tmp`, and DF3: a *work floppy* mounted on `/user`.

```bash
mkdir -p emu/work/upd2
cp emu/images/1.5.10.1/floppies/disk0? emu/work/upd2/
cd emu/work/upd2
for f in disk0?; do mv $f $f.img; done
gzip -dc ../../images/1.5.10.2/src.tar.Z > srctar.img
truncate -s 737280 srctar.img
truncate -s 737280 disk10.img disk11.img
cat > install.fs-uae <<'EOF'
[fs-uae]
amiga_model = A500
chip_memory = 512
slow_memory = 0
fast_memory = 8192
uae_cpu_speed = max
kickstart_file = amiga-os-130.rom
floppy_drive_count = 4
floppy_drive_0 = ../1.5.10.2/minix-boot.adf
floppy_drive_1 = disk02.img
floppy_drive_2 = disk10.img
floppy_drive_3 = disk11.img
floppy_image_0 = ../1.5.10.2/minix-boot.adf
floppy_image_1 = disk02.img
floppy_image_2 = disk03.img
floppy_image_3 = disk04.img
floppy_image_4 = disk05.img
floppy_image_5 = disk06.img
floppy_image_6 = disk07.img
floppy_image_7 = disk08.img
floppy_image_8 = srctar.img
writable_floppy_images = 1
EOF
cd ../../..
```

The boot disk is the 1.5.10.2 one for Kickstart 1.3 from the main README
(section 5a); its kernel also runs the 1.5.10.1 root disk. For the AROS ROM
use `minix-boot-aros.adf` and `kickstart_file = internal`.

### B. Start MINIX

```bash
fs-uae emu/work/upd2/install.fs-uae
```

Type `2,9` for the root disk. At "Please insert /usr diskette in drive 0"
press F12, put `disk03.img` into DF0:, press RETURN. Log in as `root`
(`Geheim`). Then:

```
mkdir /mnt
mkfs /dev/dd2 720
/etc/mount /dev/dd2 /tmp
mkdir /tmp/tools /tmp/upd /tmp/log
echo boot > /tmp/proto
echo 720 640 >> /tmp/proto
echo d--777 2 2 >> /tmp/proto
echo '$' >> /tmp/proto
mkfs /dev/dd3 /tmp/proto
/etc/mount /dev/dd3 /user
cp /usr/bin/make /usr/bin/ar /usr/bin/size /tmp/tools
PATH=/tmp/tools:/bin:/usr/bin; export PATH
```

The work floppy gets 640 i-nodes instead of the default 248 (`/tmp/proto`
gives the size and the number of i-nodes): the library alone has more
than 230 source files. Below, "put X into DF1:" means: press F12, select
drive DF1:, choose image X, close the menu.

**Tools.** Put `disk04.img` into DF1: (`compress`, `crc`, `getty`), then
`disk05.img` (`patch`, `strip`):

```
/etc/mount /dev/dd1 /mnt
cp /mnt/bin/compress /mnt/bin/crc /mnt/bin/getty /tmp/tools    # disk04
/etc/umount /dev/dd1
```

```
/etc/mount /dev/dd1 /mnt
cp /mnt/bin/patch /mnt/bin/strip /tmp/tools                     # disk05
/etc/umount /dev/dd1
```

**The update.** Put `srctar.img` into DF1: and unpack it:

```
cd /tmp/upd
tar xvf /dev/dd1
cd /
U=/tmp/upd/1.5.10.2
```

### C. disk07, the sources

Put `disk07.img` into DF1: and mount it: `/etc/mount /dev/dd1 /mnt`.
Every archive is done the same way as for 1.5.10.1: unpack it into a
directory on the work floppy, copy the new files and patch, check with
`crc`, then replace the changed files in a fresh copy of the archive and
compress it back. `diff` must print nothing (except the two cases in (2)).

```
mkdir /user/kernel
cd /user/kernel
compress -d < /mnt/src/kernel/SRC1.a.Z > /tmp/t.a
ar x /tmp/t.a
compress -d < /mnt/src/kernel/SRC2.a.Z > /tmp/t.a
ar x /tmp/t.a
rm /tmp/t.a
cp $U/src/kernel/Makefile $U/src/kernel/con.c $U/src/kernel/kbd.c $U/src/kernel/proto.h .
cp $U/src/kernel/rs232.c $U/src/kernel/tty.c $U/src/kernel/tty.h $U/src/kernel/vdu.c .
patch -p0 < $U/src/kernel/kernel.patch
rm *~
crc M* *.[chs] > /tmp/log/kernel.here
diff /tmp/log/kernel.here $U/src/kernel/kernel.crc
compress -d < /mnt/src/kernel/SRC1.a.Z > /tmp/t.a
ar rl /tmp/t.a clock.c con.c dmp.c kbd.c main.c memory.c copy68k.s mpx.s amhardware.h const.h glo.h kernel.h proto.h tty.h Makefile
compress < /tmp/t.a > /mnt/src/kernel/SRC1.a.Z
compress -d < /mnt/src/kernel/SRC2.a.Z > /tmp/t.a
ar rl /tmp/t.a print.c proc.c rs232.c system.c table.c tty.c vdu.c
compress < /tmp/t.a > /mnt/src/kernel/SRC2.a.Z
rm /tmp/t.a
cd /user
rm kernel/*
rmdir kernel
```

`patch` on the kernel takes about 20 minutes. Keep `/tmp` free while it
runs ("can't write temp file" means `/tmp` is full).

The other archives follow the same pattern. With `D` for the directory
on the work floppy, `A` for the archive below `/mnt/src` and `S` for the
directory in the update:

```
mkdir /user/D
cd /user/D
compress -d < /mnt/src/A > /tmp/t.a
ar x /tmp/t.a
rm /tmp/t.a
  ... copy and patch, see the table ...
crc M* *.[chs] > /tmp/log/D.here
diff /tmp/log/D.here $U/S/D.crc
compress -d < /mnt/src/A > /tmp/t.a
ar rl /tmp/t.a  ... changed files ...
compress < /tmp/t.a > /mnt/src/A
rm /tmp/t.a
cd /user
rm D/*
rmdir D
```

| `D` | `A` | copy and patch | changed files for `ar rl` |
|---|---|---|---|
| `fs` | `fs/SRC.a.Z` | `cp $U/src/fs/Makefile .`, `patch -p0 < $U/src/fs/fs.patch`, `rm *~` | `Makefile main.c open.c proto.h` |
| `mm` | `mm/SRC.a.Z` | `cp $U/src/mm/Makefile .` | `Makefile` |
| `tools` | `tools/SRC.a.Z` | `cp $U/src/tools/Makefile .`, `patch -p0 < $U/src/tools/tools.patch`, `rm *~` | `Makefile init.c` |
| `lib` | `lib/SRC.a.Z` | `rm LIBORDER`, `cp $U/src/lib/Makefile $U/src/lib/LIBORDER.ASS $U/src/lib/LIBORDER.C .` | first `ar dl /tmp/t.a LIBORDER`, then `Makefile LIBORDER.ASS LIBORDER.C` |
| `M68000` | `lib/M68000/SRC.a.Z` | `cp $U/src/lib/M68000/Makefile $U/src/lib/M68000/_dvi.s $U/src/lib/M68000/_dvu.s .` | `Makefile _dvi.s _dvu.s` |
| `ansi` | `lib/ansi/SRC.a.Z` | `cp $U/src/lib/ansi/Makefile $U/src/lib/ansi/vfprintf.c .` | `Makefile vfprintf.c` |
| `other` | `lib/other/SRC.a.Z` | `cp $U/src/lib/other/Makefile .` | `Makefile` |
| `posix` | `lib/posix/SRC.a.Z` | `cp $U/src/lib/posix/Makefile .` | `Makefile` |

`S` is `src/D`, for the library parts `src/lib/D`; for `lib` the CRC list
covers `L* M*` instead of `M* *.[chs]`.

The new directory `string.68k` gets a new archive:

```
mkdir /user/s68
cd /user/s68
cp $U/src/lib/string.68k/M* $U/src/lib/string.68k/*.s .
crc M* *.[chs] > /tmp/log/s68.here
diff /tmp/log/s68.here $U/src/lib/string.68k/string.68k.crc
mkdir /mnt/src/lib/string.68k
ar rl /tmp/t.a Makefile *.s
compress < /tmp/t.a > /mnt/src/lib/string.68k/SRC.a.Z
rm /tmp/t.a
cd /user
rm s68/*
rmdir s68
cp $U/src/Makefile /mnt/src/Makefile
cd /
/etc/umount /dev/dd1
```

### D. disk08, disk06 and disk02

**disk08** – put `disk08.img` into DF1:

```
/etc/mount /dev/dd1 /mnt
mkdir /user/kl
cd /user/kl
compress -d < /mnt/src/commands/SRCkl.a.Z > /tmp/t.a
ar x /tmp/t.a
rm /tmp/t.a
patch -p0 < $U/src/commands/commands.patch
rm *~
crc login.c
compress -d < /mnt/src/commands/SRCkl.a.Z > /tmp/t.a
ar rl /tmp/t.a login.c
compress < /tmp/t.a > /mnt/src/commands/SRCkl.a.Z
rm /tmp/t.a
cd /user
rm kl/*
rmdir kl
mkdir /user/op
cd /user/op
compress -d < /mnt/src/commands/SRCop.a.Z > /tmp/t.a
ar x /tmp/t.a
rm /tmp/t.a
cp $U/src/commands/ps.c .
crc ps.c
compress -d < /mnt/src/commands/SRCop.a.Z > /tmp/t.a
ar rl /tmp/t.a ps.c
compress < /tmp/t.a > /mnt/src/commands/SRCop.a.Z
rm /tmp/t.a
cd /user
rm op/*
rmdir op
cd /
/etc/umount /dev/dd1
```

`crc` must print the values of `$U/src/commands/commands.crc`. disk08 then has only 2 blocks left.

**disk06** – put `disk06.img` into DF1:

```
/etc/mount /dev/dd1 /mnt
cd /mnt/include/minix
patch -p0 < $U/include/minix/minix.patch
rm *~
crc *.h > /tmp/log/minix.here
diff /tmp/log/minix.here $U/include/minix/minix.crc
cd /mnt/include/sys
patch -p0 < $U/include/sys/sys.patch
rm *~
crc *.h > /tmp/log/sys.here
diff /tmp/log/sys.here $U/include/sys/sys.crc
cd /mnt/include
crc *.h > /tmp/log/include.here
diff /tmp/log/include.here $U/include/include.crc
cd /
/etc/umount /dev/dd1
```

The last `diff` shows only `mathconst.h` (see (2)).

**disk02** – put `disk02.img` into DF1:

```
/etc/mount /dev/dd1 /mnt
cd /mnt/etc
cp $U/etc/gettydefs $U/etc/issue $U/etc/motd $U/etc/psdatabase .
cp $U/etc/ttys $U/etc/ttytype .
cp $U/etc/termcap.ntsc termcap
cp /tmp/tools/getty getty
cd /mnt/dev
rm *hd*
cp $U/Makedev Makedev
sh Makedev
cd /
/etc/umount /dev/dd1
rm /usr/adm/wtmp
```

Then `sync` and close FS-UAE normally (close its window; see below).

### E. Start again with the new root disk

From now on the root disk needs the 1.5.10.2 kernel (the new `/etc/ttys`
does not work with the 1.5.10.1 `init`). Start FS-UAE as in B, type `2,9`,
put `disk03.img` into DF0:, and log in at "Console login please:". Then:

```
mkdir /mnt
/etc/mount /dev/dd2 /tmp
/etc/mount /dev/dd3 /user
PATH=/tmp/tools:/bin:/usr/bin; export PATH
U=/tmp/upd/1.5.10.2
rm /usr/adm/wtmp
```

### F. Library, `ps` and `login`

The sources go onto the work floppy. Put `disk07.img` into DF1:

```
/etc/mount /dev/dd1 /mnt
mkdir /user/lib
cd /user/lib
compress -d < /mnt/src/lib/SRC.a.Z > /tmp/t.a
ar x /tmp/t.a
rm /tmp/t.a
```

and for each of `ansi`, `posix`, `other`, `M68000` and `string.68k`:

```
mkdir /user/lib/ansi
cd /user/lib/ansi
compress -d < /mnt/src/lib/ansi/SRC.a.Z > /tmp/t.a
ar x /tmp/t.a
rm /tmp/t.a
```

`ps` needs some header files of the kernel, `mm` and `fs` next to its own
directory:

```
mkdir /user/kernel /user/mm /user/fs /user/commands
cd /user/kernel
compress -d < /mnt/src/kernel/SRC1.a.Z > /tmp/t.a
ar x /tmp/t.a const.h type.h proc.h
cd /user/mm
compress -d < /mnt/src/mm/SRC.a.Z > /tmp/t.a
ar x /tmp/t.a mproc.h
cd /user/fs
compress -d < /mnt/src/fs/SRC.a.Z > /tmp/t.a
ar x /tmp/t.a fproc.h const.h
rm /tmp/t.a
cd /
/etc/umount /dev/dd1
```

Put `disk08.img` into DF1: for `login.c` and `ps.c`:

```
/etc/mount /dev/dd1 /mnt
cd /user/commands
compress -d < /mnt/src/commands/SRCkl.a.Z > /tmp/t.a
ar x /tmp/t.a login.c
compress -d < /mnt/src/commands/SRCop.a.Z > /tmp/t.a
ar x /tmp/t.a ps.c
rm /tmp/t.a
cd /
/etc/umount /dev/dd1
```

The C compiler is on disk06 and expects it on `/usr`. Swap it for disk03:

```
/etc/umount /dev/dd0
```

press F12, put `disk06.img` into **DF0:**, then

```
/etc/mount /dev/dd0 /usr
```

Compile each part of the library (`make all` runs `cc -c *.c`, or the
assembler for `M68000` and `string.68k`) and delete the C sources after
each part, so that the work floppy does not fill up:

```
cd /user/lib/ansi;  make all;  rm *.c
cd /user/lib/posix; make all;  rm *.c
cd /user/lib/other; make all;  rm *.c
cd /user/lib/M68000;     make all
cd /user/lib/string.68k; make all
cd /user/lib
make head.o crtso.o end.o
make ORDER=LIBORDER.C STRING= libc.a
cp libc.a head.o crtso.o end.o /usr/lib
```

This takes most of the time: `ansi`, `posix` and `other` about 1½ hours
each, `M68000` and `string.68k` about 20 minutes each, building `libc.a`
about 45 minutes. `make libc.a` without the two settings builds the
variant with the machine-language string functions (see (3)). The only
messages are warnings ("dummy float-constant(s)", "incompatible
pointers", "conversion of pointer to int loses accuracy").

```
cd /user/commands
cc -O -D_MINIX -D_POSIX_SOURCE ps.c -o ps
cc -O -D_MINIX -D_POSIX_SOURCE login.c -o login
strip ps login
cd /
/etc/umount /dev/dd0
```

Put `disk03.img` back into DF0: (`/etc/mount /dev/dd0 /usr`). Install
`ps` on disk05 and `login` on disk02, each in DF1::

```
/etc/mount /dev/dd1 /mnt
cp /user/commands/ps /mnt/bin/ps          # disk05; with disk02: login to /mnt/bin/login
/etc/umount /dev/dd1
```

Finish with:

```
rm /usr/adm/wtmp
/etc/umount /dev/dd3
/etc/umount /dev/dd2
sync
```

Then close FS-UAE normally (close its window). FS-UAE writes the track
under the head of each drive back to the image file only when the head
moves or the emulator ends; killing it can lose the last writes.

### G. Check the result (host)

Unpack the floppies with `minix1-unwrap` (main README, section 6) and
compare them with `disk/1.5.10.2`:

```bash
U="/tmp/minix1-unwrap/venv/bin/python /tmp/minix1-unwrap/unpack_disk.py"
W=emu/work/upd2
$U -o /tmp/check $W/disk02.img
$U -o /tmp/check/usr $W/disk03.img $W/disk04.img $W/disk05.img $W/disk06.img \
     $W/disk07.img $W/disk08.img $W/disk09.img
find /tmp/check -type d -empty -exec touch {}/.gitkeep \;
diff -r /tmp/check disk/1.5.10.2
```

The sources, include files and files in `/etc` must be the same.
`libc.a` differs, because an `ar` archive stores the date of each member;
`ps` and `login` may differ for the same reason if they were built from a
different library.

## (5) Reports from 1991–1993

What users of that time wrote about 1.5.10.2 in the newsgroup
comp.os.minix. The articles can be found by their Message-ID, for example
in the Google Groups archive of comp.os.minix or in the mbox archive of
the newsgroup.

**The update itself**

| Date, author | Message-ID | Contents |
|---|---|---|
| 1991-12-20, Michael L. Hitch | `<1991Dec20.180552.4469@coe.montana.edu>` | "Bug in ps on Amiga Minix": `get_args` returns the address of a local array; fix: make it `static`. Included in the official `ps.c`. |
| 1991-12-24, Robert A. Schense | `<BGxCBy.7q7@world.std.com>` | Directory listing of the first version on gem.stack.urc.tue.nl (18 Dec 1991, `src.tar.Z` 124,958 bytes; the official one in `..` has 138,185). |
| 1991-12-31, Michael Brouwer | `<288@gem.stack.urc.tue.nl>` | "AmigaMINIX 1.5.10.2 offical release (1/5)": differs from the version on gem; `rs232.c` (hardware handshake), `ps.c`, `login.c`, `README.VDU` and `/etc` changed; "Also `ps' works properly now." Parts 2–5 are not in the archive. |
| 1992-03-17, Michael Brouwer | – | Announces the mailing list amiga-minix@stack.urc.tue.nl for a next release as a team effort. No later Amiga release followed; Mark Newton's plan to port 1.6.23 (November 1992) was given up in March 1993. |

**`/etc/ttys` and `getty`** (see (1))

| Date, author | Message-ID | Contents |
|---|---|---|
| 1992-06-12, Rich Carreiro | `<1992Jun12.193558.22516@athena.mit.edu>` | With the `ttys` of 1.5.10.2: "init: cannot exec login" five times, no login prompt on any console. |
| 1992-06-13, Michael L. Hitch | `<1992Jun13.021942.12703@coe.montana.edu>` | Uses `100 1f1 1f2 1f3 0f4` (login directly); does not know why the update uses getty. |
| 1992-06-15, Mark Newton | `<1992Jun15.032035.3767@frodo.cc.flinders.edu.au>` | "… and getty must be in /etc for the setup to work." Has run it like that for months. |
| 1992-08-27, Alan Bair | `<ABAIR.92Aug26235544@parsons.sps.mot.com>` | After asking Michael Brouwer: getty had to go to `/etc` (or `/bin`), and `ttys` needed a change. |
| 1992-09-01, Steven Reiz | `<Btx307.ELF@cs.vu.nl>` | For 1.5.10.2 the new boot disk is enough; for the virtual consoles `/etc/ttys` has to be changed. |

**Installing and recompiling**

| Date, author | Message-ID | Contents |
|---|---|---|
| 1992-09-02, Mark Newton | `<8418@sirius.ucs.adelaide.edu.au>` | The 1.5.10.2 patches fix "countless bugs" in the C library; recompile kernel and library. |
| 1992-09-03, Steve Gerakines | `<92090423939@genesis.nred.ma.us>` | Kernel, mm, fs and init need not be compiled (boot disk). Install `Makedev`, the new `ps` etc. Because of the 4 KB click size all commands need more memory, at least 8 KB. |

**Problems that were reported and not solved**

| Date, author | Message-ID | Contents |
|---|---|---|
| 1991-06-25, Stuart Millington | `<1991Jun25.213421.25788@dircon.co.uk>` | 1.5.10.1: after compiling a program, every compile ends with "exception 8 caused signal 4 … at pc 0x400" (compare the `ps` crash on a 68020 in (3)). |
| 1992-01-20, John Guineau | `<32675@nntpd.lkg.dec.com>` | A2500/30: `cem` dies with "exception 11 caused signal 8" on C syntax errors. |
| 1992-03-23, Patrik Strömstedt | `<PST.92Mar23172218@elixir.elixir.lne.kth.se>` | A2090 controller is taken for an A2091, the disk hangs. Michael Hitch (1992-08-28, `<1992Aug28.172019.1924@coe.montana.edu>`; 1993-03-16, `<1993Mar16.165408.25783@coe.montana.edu>`): the A2090 does not work with the driver. |
| 1992-05-13, S. Rossow | `<1992May14.040651.1@cc.curtin.edu.au>` | With more than one floppy drive, the motor-off interrupt disturbs transfers to the other drive. |
| 1992-09-18, Alan L. Batongbacal | `<3492@creatures.cs.vt.edu>` | A3000: now and then an endless cascade of "exception nn caused signal mm to process 0", the system locks up. |
| 1992-11-03, Mark Newton | `<9211039530@monty.apana.org.au>` | "that damnable tty_reply deadlock bug" in the Amiga `mpx.s`. |
| 1993-11-18/20, Roy Nicholl | `<1993Nov18.043029.19878@jupiter.sun.csd.unb.ca>`, `<1993Nov20.035632.3400@jupiter.sun.csd.unb.ca>` | Serial port (`/dev/tty4`) unusable with the 1.5.10.2 `rs232.c`; `stterm` causes "a level 1 interrupt and several level four interrupts". The message "Unexpected level 1 interrupt!" also appeared on the console while this set was made. |

## SHA-1 checksums

```
fc559ee521705afc5a466bdccaaeb5f0cfb005db  disk02
e12eb293c47c185a1baa658e4b38dd06a1f2950e  disk03
656aac47993fc23b6006e1a286bd8a57eaee86d0  disk04
891bda459a6829032b179df15da3f9041fcc188f  disk05
0e91d7955d38279190c5b200ff011f98111bf104  disk06
70ae5f49845d3682411b6c3c1f4422d782787354  disk07
0e21d2af582a27533dce6053b0040ea81d988830  disk08
55d2629a5e9e14d47845361db2f80f5df1e00c48  disk09
```

disk04 and disk09 are identical to `emu/images/1.5.10.1/floppies/`.

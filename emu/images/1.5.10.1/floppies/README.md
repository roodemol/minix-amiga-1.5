# Floppies for Amiga MINIX 1.5.10.1

The complete set of 720 KB floppies for the 1.5.10.1 update, in the same
format and with the same names as `emu/images/1.5.10/`. The boot disk is
not here; it is built from `../boot.lzh` with `utils/lha2adf.sh`.

The floppies were made from those of 1.5.10 inside MINIX 1.5.10.1 itself,
exactly as described in section (3), in FS-UAE (December 2026). The
dates of the changed files are the dates of that run.

| Image | Contents | Origin |
|---|---|---|
| `disk02` | root file system | 1.5.10, programs adapted (1), new `/dev/Makedev` (2) |
| `disk03` | system binaries #1 (`/usr`) | 1.5.10, programs adapted (1), new `bin/format` (2) |
| `disk04` | system binaries #2 | 1.5.10, programs adapted (1) |
| `disk05` | system binaries #3 | 1.5.10, programs adapted (1) |
| `disk06` | C compiler | 1.5.10, new `include/minix/const.h` and `amtransfer.h` (2) |
| `disk07` | operating system sources | 1.5.10, sources patched (2) |
| `disk08` | command sources #1 | 1.5.10, unchanged |
| `disk09` | command sources #2 | 1.5.10, unchanged |

## (1) Programs adapted with chmem

The 1.5.10.1 kernel and library need more stack and malloc space, so
`../HOWTOINSTALL` (steps 5 and 7) asks for `chmem +8192` on every program
on floppies 2 to 5. This was done inside MINIX 1.5.10.1 itself, as in
section (3), step C. Every program in `bin/` grew by exactly 8192 bytes of
stack+malloc area (disk02: 10, disk03: 65, disk04: 44, disk05: 47
programs); the shell scripts `true` (disk03) and `spell`, `svclog`,
`whereis` (disk05) are not programs and were left alone.

Without this, programs such as `ls -l` stop with "Not enough core" under
the 1.5.10.1 kernel.

## (2) The source part of the update

`../src.tar.Z` holds patches and new files. Its `READ_ME` and `../src.README`
say where they belong:

| From `src.tar.Z` | To |
|---|---|
| `src/kernel/kernel.patch` (20 files), `amwini.c`, `amwini.h` (new) | disk07 `/src/kernel/SRC1.a.Z`, `SRC2.a.Z` |
| `src/fs/fs.patch` (cache.c, main.c, read.c) | disk07 `/src/fs/SRC.a.Z` |
| `src/mm/mm.patch` (main.c) | disk07 `/src/mm/SRC.a.Z` |
| `src/tools/build.c.patch` | disk07 `/src/tools/SRC.a.Z` |
| `src/commands/format.c` | disk07 `/src/commands/amiga/SRC.a.Z` |
| `include/minix/const.h`, `amtransfer.h` | disk06 `/include/minix/` |
| `bin/format` | disk03 `/bin/format` |
| `Makedev` | disk02 `/dev/Makedev` |

The sources on disk07 are not single files but `ar` archives compressed
with `compress` (`SRC*.a.Z`): they are uncompressed and unpacked, patched,
packed again in the original order and compressed. `amwini.c` and
`amwini.h` are new and go at the end of `SRC2.a.Z`. All hunks of the
patches apply without fuzz or rejects. Section (3) shows every command.

The patches are only applied to the sources; nothing was compiled. The
programs and the kernel on the floppies are the ones of the update.

## (3) How to do it

Both steps are done inside MINIX 1.5.10.1, with its own `chmem`, `tar`,
`compress`, `ar` and `patch`, as it was meant in 1991. On the host only
`gzip` and `truncate` are needed, to put the update on a floppy. The
result has the same contents as the floppies here (only dates and the
order of blocks on the floppies differ); the check at the end shows that.

It takes a while: MINIX reads and writes the floppies at the speed of a
real floppy drive. Count on about two hours; `patch` on the kernel alone
takes about 20 minutes.

### A. Prepare the floppies (host)

Four drives are used: DF0: (boot disk, then the `/usr` disk03), DF1: (the
root disk, then the disk to be changed), DF2: an *update floppy* that holds
the update and the tools, mounted on `/tmp`, and DF3: a *work floppy* for
the unpacked sources, mounted on `/user`.

```bash
mkdir -p emu/work/upd
cp emu/images/1.5.10/floppies/disk0? emu/work/upd/
cd emu/work/upd
for f in disk0?; do mv $f $f.img; done
# the update as a raw tar archive on a floppy (MINIX's tar reads the device)
gzip -dc ../../images/1.5.10.1/src.tar.Z > srctar.img
truncate -s 737280 srctar.img
# two empty floppies: the update floppy and the work floppy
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
floppy_drive_0 = ../1.5.10.1/minix-boot.adf
floppy_drive_1 = disk02.img
floppy_drive_2 = disk10.img
floppy_drive_3 = disk11.img
floppy_image_0 = ../1.5.10.1/minix-boot.adf
floppy_image_1 = disk02.img
floppy_image_2 = disk03.img
floppy_image_3 = disk04.img
floppy_image_4 = disk05.img
floppy_image_5 = disk06.img
floppy_image_6 = disk07.img
floppy_image_7 = srctar.img
writable_floppy_images = 1
EOF
cd ../../..
```

The boot disk `emu/work/1.5.10.1/minix-boot.adf` is the one for Kickstart
1.3 from the main README (section 4a), and Kickstart 1.3 is expected in
FS-UAE's Kickstarts directory (main README, section 0). For the AROS ROM use
`minix-boot-aros.adf` and `kickstart_file = internal` instead. `uae_cpu_speed = max` lets the emulated CPU run as fast
as possible; that shortens `compress` and `patch`, not the floppy access.

### B. Start MINIX

```bash
fs-uae emu/work/upd/install.fs-uae
```

Type `2,9` for the root disk. At "Please insert /usr diskette in drive 0"
press F12, put `disk03.img` into DF0:, press RETURN. Log in as `root`
(`Geheim`). Then:

```
mkdir /mnt
mkfs /dev/dd2 720
mkfs /dev/dd3 720
/etc/mount /dev/dd2 /tmp
/etc/mount /dev/dd3 /user
mkdir /tmp/tools /tmp/upd
PATH=/tmp/tools:/bin:/usr/bin; export PATH
```

`/tmp` is now on the update floppy instead of the small RAM disk: `patch`
and `ar` keep their temporary files in `/tmp`, and they would not fit into
the RAM disk (the problem `src.README` warns about).

Below, "put X into DF1:" means: press F12, select drive DF1:, choose image
X, close the menu.

### C. Step (1): chmem on floppies 2 to 5

disk03 is mounted on `/usr`:

```
cp /usr/bin/chmem /bin
cd /usr/bin
for i in *; do chmem +8192 $i; done
cd /
```

The other floppies, one after the other in DF1: (disk02 is already there,
then put `disk04.img`, then `disk05.img` into DF1:):

```
/etc/mount /dev/dd1 /mnt
cd /mnt/bin
for i in *; do chmem +8192 $i; done
cd /
/etc/umount /dev/dd1
```

`chmem` prints a line for every program; for the shell scripts (`true`,
`spell`, `svclog`, `whereis`) it reports that they are not programs.

### D. Step (2): the source part of the update

**Tools.** Put `disk04.img` into DF1: and copy `compress`, then
`disk05.img` and copy `patch` (both are needed after the `chmem` above):

```
/etc/mount /dev/dd1 /mnt
cp /mnt/bin/compress /tmp/tools        # disk04; with disk05: /mnt/bin/patch
/etc/umount /dev/dd1
```

**The update.** Put `srctar.img` into DF1: and unpack it (a few minutes):

```
cd /tmp/upd
tar xvf /dev/dd1
cd /
```

**disk07, the sources.** Put `disk07.img` into DF1: and mount it:

```
/etc/mount /dev/dd1 /mnt
```

Every archive is done the same way: unpack it into a directory on the
work floppy, patch the files there, then unpack the original archive once
more into `/tmp/t.a`, replace the changed files in it with `ar rl` and
compress it back onto disk07. The kernel has two archives; the patch
covers both, so both are unpacked into one directory (the patch takes
the longest):

```
mkdir /user/kernel
cd /user/kernel
compress -d < /mnt/src/kernel/SRC1.a.Z > /tmp/t.a
ar x /tmp/t.a
compress -d < /mnt/src/kernel/SRC2.a.Z > /tmp/t.a
ar x /tmp/t.a
rm /tmp/t.a
patch -p0 < /tmp/upd/src/kernel/kernel.patch
rm *~
cp /tmp/upd/src/kernel/amwini.c /tmp/upd/src/kernel/amwini.h .
compress -d < /mnt/src/kernel/SRC1.a.Z > /tmp/t.a
ar rl /tmp/t.a clock.c dmp.c floppy.c kbd.c main.c misc.c copy68k.s floppy_conv.s mpx.s amhardware.h glo.h kernel.h proto.h Makefile
compress < /tmp/t.a > /mnt/src/kernel/SRC1.a.Z
compress -d < /mnt/src/kernel/SRC2.a.Z > /tmp/t.a
ar rl /tmp/t.a proc.c rs232.c shadow.c system.c table.c vdu.c amwini.c amwini.h
compress < /tmp/t.a > /mnt/src/kernel/SRC2.a.Z
rm /tmp/t.a
cd /user
rm kernel/*
rmdir kernel
```

- `patch` reports every hunk ("Hunk #1 succeeded at …"); none may fail.
  It keeps the old files as `name~`; `rm *~` removes them.
- Keep `/tmp` free while `patch` runs: it needs room there for its
  temporary files (“can't write temp file” means `/tmp` is full).
- `ar rl` replaces the files in place, so the order in the archive stays
  as it was; `amwini.c` and `amwini.h` are new and go at the end of
  `SRC2.a.Z`. `l` puts the temporary file of `ar` into the current
  directory (the work floppy) instead of `/tmp`.

File system, memory manager, tools and the Amiga commands, one archive
each:

```
mkdir /user/fs
cd /user/fs
compress -d < /mnt/src/fs/SRC.a.Z > /tmp/t.a
ar x /tmp/t.a
rm /tmp/t.a
patch -p0 < /tmp/upd/src/fs/fs.patch
rm *~
compress -d < /mnt/src/fs/SRC.a.Z > /tmp/t.a
ar rl /tmp/t.a cache.c main.c read.c
compress < /tmp/t.a > /mnt/src/fs/SRC.a.Z
rm /tmp/t.a
cd /user
rm fs/*
rmdir fs

mkdir /user/mm
cd /user/mm
compress -d < /mnt/src/mm/SRC.a.Z > /tmp/t.a
ar x /tmp/t.a
rm /tmp/t.a
patch -p0 < /tmp/upd/src/mm/mm.patch
rm *~
compress -d < /mnt/src/mm/SRC.a.Z > /tmp/t.a
ar rl /tmp/t.a main.c
compress < /tmp/t.a > /mnt/src/mm/SRC.a.Z
rm /tmp/t.a
cd /user
rm mm/*
rmdir mm

mkdir /user/tools
cd /user/tools
compress -d < /mnt/src/tools/SRC.a.Z > /tmp/t.a
ar x /tmp/t.a
rm /tmp/t.a
patch build.c < /tmp/upd/src/tools/build.c.patch
rm *~
compress -d < /mnt/src/tools/SRC.a.Z > /tmp/t.a
ar rl /tmp/t.a build.c
compress < /tmp/t.a > /mnt/src/tools/SRC.a.Z
rm /tmp/t.a
cd /user
rm tools/*
rmdir tools

mkdir /user/amiga
cd /user/amiga
compress -d < /mnt/src/commands/amiga/SRC.a.Z > /tmp/t.a
ar x /tmp/t.a
rm /tmp/t.a
cp /tmp/upd/src/commands/format.c .
compress -d < /mnt/src/commands/amiga/SRC.a.Z > /tmp/t.a
ar rl /tmp/t.a format.c
compress < /tmp/t.a > /mnt/src/commands/amiga/SRC.a.Z
rm /tmp/t.a
cd /user
rm amiga/*
rmdir amiga

cd /
/etc/umount /dev/dd1
```

`build.c.patch` names no file, so `patch` gets the file name `build.c`.

**disk06, the include files.** Put `disk06.img` into DF1:

```
/etc/mount /dev/dd1 /mnt
cp /tmp/upd/include/minix/const.h /tmp/upd/include/minix/amtransfer.h /mnt/include/minix
/etc/umount /dev/dd1
```

**disk03, `format`.** disk03 is mounted on `/usr`:

```
cp /tmp/upd/bin/format /usr/bin/format
rm /usr/adm/wtmp
```

`/etc/rc` created `adm/wtmp` (the login record) on disk03 at boot; it is
not part of the distribution.

**disk02, `Makedev`.** Put `disk02.img` into DF1:

```
/etc/mount /dev/dd1 /mnt
cp /tmp/upd/Makedev /mnt/dev/Makedev
/etc/umount /dev/dd1
```

Finish with:

```
/etc/umount /dev/dd3
/etc/umount /dev/dd2
sync
```

Then close FS-UAE normally (close its window). FS-UAE writes the track
under the head of each drive back to the image file only when the head
moves or the emulator ends; killing it can lose the last writes.

### E. Check the result (host)

Unpack the changed floppies with `minix1-unwrap` (see section 5 of the main
README for setting it up) and compare them with `disk/1.5.10.1`:

```bash
U="/tmp/minix1-unwrap/venv/bin/python /tmp/minix1-unwrap/unpack_disk.py"
W=emu/work/upd
$U -o /tmp/check $W/disk02.img
$U -o /tmp/check/usr $W/disk03.img $W/disk04.img $W/disk05.img $W/disk06.img \
     $W/disk07.img emu/images/1.5.10/floppies/disk08 emu/images/1.5.10/floppies/disk09
find /tmp/check -type d -empty -exec touch {}/.gitkeep \;
diff -r /tmp/check disk/1.5.10.1 && echo "same as disk/1.5.10.1"
```

`diff -r` compares the contents, not the dates, so there must be no
output except the last line. The images themselves differ from the ones
here in dates and in the order of blocks on the floppy.

## SHA-1 checksums

```
102fb2a178ab66157c244c2fc2f62911587acf81  disk02
7d927e703e48d09188eb756d5fca85ab9d1500e2  disk03
656aac47993fc23b6006e1a286bd8a57eaee86d0  disk04
413dd75ae285adb842e433c8b3b53012240b3598  disk05
f2d6dfa3da04650c1ac208b11381875ca1e023c2  disk06
b4a74090125363e6adcf0b520335332528c353c4  disk07
769b109bef04d8c87e2a1a30846c88201c947ca0  disk08
55d2629a5e9e14d47845361db2f80f5df1e00c48  disk09
```

disk08 and disk09 are identical to `emu/images/1.5.10/`.

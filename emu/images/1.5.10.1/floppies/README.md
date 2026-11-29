# Floppies for Amiga MINIX 1.5.10.1

The complete set of 720 KB floppies for the 1.5.10.1 update, in the same
format and with the same names as `emu/images/1.5.10/`. The boot disk is
not here; it is built from `../boot.lzh` with `utils/lha2adf.sh`.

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
on floppies 2 to 5. This was done inside MINIX 1.5.10.1 itself (FS-UAE,
boot disk from `../boot.lzh`), with the original 1.5.10 floppies:

```
/etc/mount /dev/dd0 /usr            # disk03
cp /usr/bin/chmem /bin              # step 7a
cd /usr/bin
for i in *; do chmem +8192 $i; done
cd /
/etc/mount /dev/dd1 /user           # disk02, then disk04 and disk05
cd /user/bin
for i in *; do chmem +8192 $i; done
cd /
/etc/umount /dev/dd1
...
sync
```

Every a.out program in `bin/` grew by exactly 8192 bytes of stack+malloc
area (disk02: 10, disk03: 65, disk04: 44, disk05: 47 programs). The shell
scripts `true` (disk03) and `spell`, `svclog`, `whereis` (disk05) are not
programs and were left alone.

Without this, programs such as `ls -l` stop with "Not enough core" under
the 1.5.10.1 kernel.

## (2) The source part of the update

`../src.tar.Z` holds patches and new files. Its `READ_ME` and `../src.README`
say where they belong; they were installed on the host (Linux) with GNU
`patch` and a small Python tool that reads and writes MINIX V1 file
systems in 68000 byte order:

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

The sources on disk07 are not single files but ACK `ar` archives
compressed with `compress -b13` (`SRC*.a.Z`). They were uncompressed and
unpacked, patched (all hunks apply without fuzz or rejects), packed in the
original member order and compressed again with 13 bits, so that MINIX's
own `compress` and `ar` can read them. `amwini.c` and `amwini.h` were added
at the end of `SRC2.a.Z`. Changed and new members carry the date of the
patch or file from `src.tar.Z` (June 1991); owner and mode are unchanged.

Checks: all 133 source files in the archives on disk07 are identical to an
independently patched copy of the sources; the file systems of all eight
images are consistent (zone and inode bitmaps); in MINIX 1.5.10.1,
`compress -d` and `ar t` read the new archives without errors.

The patches are only applied to the sources; nothing was compiled. The
programs and the kernel on the floppies are the ones of the update.

## SHA-1 checksums

```
5309c9fb5827377c3bf1a7071d76865c21db5cad  disk02
5b9ada68ce4e97bf13508fb407ee108368de6eb0  disk03
6c3b27e2e064b509d2fe17c77f9a6b7a92dc7c7a  disk04
2b97c716d0e1669e354fcdf9a22650d304053afc  disk05
5c876b4fe3f953aa3c8eca92367431c4c3270aac  disk06
863a72cb2f69a7ded9aa83c8a19abb84e7ad6c74  disk07
769b109bef04d8c87e2a1a30846c88201c947ca0  disk08
55d2629a5e9e14d47845361db2f80f5df1e00c48  disk09
```

disk08 and disk09 are identical to `emu/images/1.5.10/`.

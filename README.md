# minix-amiga-1.5

Amiga MINIX 1.5 – the original 1991 Prentice Hall release for the Commodore
Amiga – ready to run in the FS-UAE emulator, either with the original
Kickstart 1.3 ROM (as in 1991) or, if you have no Kickstart ROM, with
FS-UAE's built-in AROS replacement ROM. There is one FS-UAE configuration
for each; section 0 explains what differs.

Three versions are included:

- **1.5.10**, the original release, on an Amiga 500 with 1 MB of memory
  (section 3).
- **1.5.10.1**, the first update (Steven Reiz, 1991), on an Amiga 500 with
  an 8 MB memory expansion (section 4).
- **1.5.10.2**, the second and last update (Michael Brouwer, 1991) with
  virtual consoles and a faster screen, on the same Amiga 500 (section 5).

Both updates come from Aminet. Running them with a hard disk does not
work yet; `HARDDISK.md` describes the tests and the probable cause.

The repository holds the original images and archives unchanged, the
floppy sets with the updates installed (made inside MINIX itself), the
unpacked file trees for reading, the FS-UAE configurations and a few
scripts; section 2 lists everything.

## License

MINIX was relicensed by Prentice Hall under a BSD license in April 2000
(announcement by Andrew S. Tanenbaum in comp.os.minix, 7 April 2000);
the license applies retroactively to all earlier versions, including
Amiga MINIX 1.5. See `LICENSE`.

The 1.5.10.2 update is “Copyright (c) 1991 Michael L.H. Brouwer” and
freely distributable as long as it is stated that he wrote it (`COPYING`
in `emu/images/1.5.10.2/src.tar.Z`); some of its patches were collected
from the net by Frans Meulenbroeks.

## Quick start

```bash
sudo apt install fs-uae lhasa python3-venv git
git clone https://github.com/roodemol/minix-amiga-1.5
cd minix-amiga-1.5
# for Kickstart 1.3: amiga-os-130.rom in ~/Documents/FS-UAE/Kickstarts (section 0)
```

**1.5.10:**

```bash
utils/lha2adf.sh emu/images/1.5.10/amboot.lha emu/work/1.5.10/minix-boot.adf \
                 'BOOT:Minix -s 0 -e 512'
utils/copydisks.sh emu/images/1.5.10/floppies emu/work/1.5.10

# Kickstart 1.3
fs-uae emu/config/minix-1.5.10.fs-uae

# or: AROS ROM
fs-uae emu/config/minix-1.5.10-aros.fs-uae
```

**1.5.10.1:**

```bash
utils/copydisks.sh emu/images/1.5.10.1/floppies emu/work/1.5.10.1

# Kickstart 1.3:
utils/lha2adf.sh emu/images/1.5.10.1/boot.lzh emu/work/1.5.10.1/minix-boot.adf \
                 'boot:minix -kmapr boot:minix_keymap -k boot:minix.img'
fs-uae emu/config/minix-1.5.10.1.fs-uae

# or AROS ROM:
utils/lha2adf.sh emu/images/1.5.10.1/boot.lzh emu/work/1.5.10.1/minix-boot-aros.adf \
                 'echo >RAM:memory "0 80000 1 200000 800000 2"
boot:minix -m RAM:memory -kmapr boot:minix_keymap -k boot:minix.img'
fs-uae emu/config/minix-1.5.10.1-aros.fs-uae
```

**1.5.10.2:**

```bash
utils/copydisks.sh emu/images/1.5.10.2/floppies emu/work/1.5.10.2

# Kickstart 1.3:
utils/lha2adf.sh emu/images/1.5.10.2/boot.lzh emu/work/1.5.10.2/minix-boot.adf \
                 'boot:minix -kmapr boot:minix_keymap -k boot:minix.img'
fs-uae emu/config/minix-1.5.10.2.fs-uae

# or AROS ROM:
utils/lha2adf.sh emu/images/1.5.10.2/boot.lzh emu/work/1.5.10.2/minix-boot-aros.adf \
                 'echo >RAM:memory "0 80000 1 200000 800000 2"
boot:minix -m RAM:memory -kmapr boot:minix_keymap -k boot:minix.img'
fs-uae emu/config/minix-1.5.10.2-aros.fs-uae
```

FS-UAE boots from the working copies in `emu/work/<version>/`, created by
the two scripts: the boot disk `minix-boot.adf` (with AROS for 1.5.10.1
and 1.5.10.2: `minix-boot-aros.adf`) in drive DF0: and the root
disk `disk02.img` in DF1:. The images in `emu/images/` stay unchanged.

1. At “Insert ROOT diskette and hit RETURN (or specify bootdev)” type `2,9`
   and press RETURN. This tells MINIX to read the root disk from drive DF1:
   (device 2,9); it selects a drive, it does not swap disks.
2. At “Please insert /usr diskette in drive 0. Then hit RETURN.” press
   **F12**, choose drive DF0: and the image `disk03.img`, close the menu and
   press RETURN. Disks are only ever swapped this way, in FS-UAE's F12 menu.
3. Log in as `root` with the password `Geheim` (in 1.5.10.2 at
   “Console login please:”).

Details are in sections 3d, 4d and 5d.

---

## 0. Overview: how does Amiga MINIX boot?

| Part | Format | Read by |
|---|---|---|
| `amboot.lha` / `boot.lzh` → **boot disk** | 880 KB AmigaDOS (OFS), volume name `BOOT` | the ROM (boot block, `startup-sequence`) and the MINIX loader (`BOOT:Minix`, in 1.5.10.1 `boot:minix`), which loads `minix.img` |
| `disk02` … `disk09` | 720 KB **PC format** (9 sectors per track), MINIX file system | the MINIX kernel itself (`kernel/floppy.c` reads IBM MFM directly through the Paula hardware) |

This means:

- The ROM is **only needed for starting**: it runs the `startup-sequence`,
  which calls the loader; the loader loads the kernel, and the kernel takes
  over the hardware. Kickstart 1.3 and the AROS ROM built into FS-UAE are
  both sufficient for that (see below).
- The floppies 02–09 are **not** ADF files. FS-UAE recognises 737,280-byte
  images with the extension `.img` as PC floppies.
- The root disk is `disk02`, the `/usr` disk `disk03`.
- The unpacked file trees in `disk/` are for reading and are **not
  bootable**. Booting uses the images in `emu/images/`.

### Which Kickstart ROM?

Each version has two FS-UAE configurations:

| Configuration | ROM | Set by |
|---|---|---|
| `minix-<version>.fs-uae` | **Kickstart 1.3** (`amiga-os-130.rom`, CRC `C4F0F55F`) | `kickstart_file = amiga-os-130.rom` |
| `minix-<version>-aros.fs-uae` | FS-UAE's built-in **AROS** ROM (CRCs `A63586E4`/`3AD2601F`) | `kickstart_file = internal` |

Kickstart 1.3 is what Amiga MINIX 1.5 was made for. It is copyrighted and
not part of this repository. With only a file name, FS-UAE looks for it in
the directory of the configuration and then in its Kickstarts directory
(`~/Documents/FS-UAE/Kickstarts`); put your ROMs there, e.g. from Amiga
Forever (encrypted ROMs together with `rom.key`). If
the file is missing, FS-UAE warns (“Failed to open 'amiga-os-130.rom'”)
and starts with the AROS ROM instead.

The AROS ROM needs no file but two small workarounds: decimal numbers in
the loader call (section 3a) and, for 1.5.10.1 and 1.5.10.2, a memory
map in the start-up sequence, which is why these versions have a separate
boot disk for it (section 4a). `kickstart_file = internal` makes FS-UAE use the AROS ROM
even if Kickstart ROMs are installed.

Which ROM was used is in the FS-UAE log:

```bash
grep "Kickstart ROM (" ~/Documents/FS-UAE/Cache/Logs/fs-uae.log.txt
```

## 1. Required packages

```bash
sudo apt update
sudo apt install fs-uae lhasa python3-venv git
```

`utils/lha2adf.sh` checks that `lha` (package `lhasa`) and `python3-venv` are
installed.

## 2. Repository layout

```
minix-amiga-1.5/
├── .gitattributes                      # marks the images and archives as binary
├── .gitignore                          # excludes emu/work/
├── HARDDISK.md                         # hard disk tests and their results
├── LICENSE                             # MINIX BSD licence (Prentice Hall, April 2000)
├── README.md                           # this guide
├── archives/
│   └── aminet/                         # original Aminet archives, unchanged
│       ├── Minix_Amiga.tgz             # base distribution 1.5.10
│       ├── Minix_Amiga_Docs.zip        # documentation (PDF, FAQs)
│       ├── Minix_Amiga_Upd92.tgz       # updates 1.5.10.1 and 1.5.10.2
│       └── *.readme                    # Aminet descriptions
├── disk/
│   ├── 1.5.10/                         # unpacked file tree of the 1.5.10 floppies
│   ├── 1.5.10.1/                       # the same for the 1.5.10.1 floppy set
│   └── 1.5.10.2/                       # the same for the 1.5.10.2 floppy set
├── emu/
│   ├── config/
│   │   ├── minix-1.5.10.fs-uae         # 1.5.10, Kickstart 1.3
│   │   ├── minix-1.5.10-aros.fs-uae    # 1.5.10, AROS ROM
│   │   ├── minix-1.5.10.1.fs-uae       # 1.5.10.1, Kickstart 1.3
│   │   ├── minix-1.5.10.1-aros.fs-uae  # 1.5.10.1, AROS ROM
│   │   ├── minix-1.5.10.2.fs-uae       # 1.5.10.2, Kickstart 1.3
│   │   └── minix-1.5.10.2-aros.fs-uae  # 1.5.10.2, AROS ROM
│   ├── images/
│   │   ├── 1.5.10/                     # original images, unchanged
│   │   │   ├── README, index.html
│   │   │   ├── amboot.lha              # boot disk (packed)
│   │   │   └── floppies/
│   │   │       └── disk02 … disk09     # 720 KB PC floppies
│   │   ├── 1.5.10.1/                   # files of the 1.5.10.1 update, unchanged
│   │   │   ├── HOWTOINSTALL
│   │   │   ├── *.README, *.CONTENTS
│   │   │   ├── boot.lzh                # boot disk (packed)
│   │   │   ├── src.tar.Z               # changed sources and patches
│   │   │   └── floppies/               # 1.5.10.1 floppy set (update installed)
│   │   │       ├── README.md           # what was changed and how
│   │   │       └── disk02 … disk09
│   │   └── 1.5.10.2/                   # files of the 1.5.10.2 update, unchanged
│   │       ├── *.README, *.CONTENTS
│   │       ├── boot.lzh                # boot disk (packed)
│   │       ├── src.tar.Z               # patches, sources, INSTALL, COPYING
│   │       └── floppies/               # 1.5.10.2 floppy set (update installed)
│   │           ├── README.md           # what was changed and how
│   │           └── disk02 … disk09
│   └── work/                           # working copies, not in the repository
│       ├── 1.5.10/
│       ├── 1.5.10.1/
│       └── 1.5.10.2/
└── utils/                              # scripts, see section 6
    ├── copydisks.sh                    # working copies of the 720 KB floppies
    └── lha2adf.sh                      # bootable ADF from an LHA archive
```

| Path | Contents |
|---|---|
| `archives/aminet/` | The original Aminet archives, unchanged, each with its Aminet `.readme`: the base distribution 1.5.10 (`Minix_Amiga.tgz`), the documentation (`Minix_Amiga_Docs.zip`: the Amiga installation chapter, the user and recompiling chapters, manual pages and FAQs as PDF and text) and the two updates 1.5.10.1 and 1.5.10.2 (`Minix_Amiga_Upd92.tgz`, directories `aminix/upd1` and `aminix/upd2`). |
| `disk/1.5.10/` | The unpacked contents of the 1.5.10 floppies, extracted with Christian Vogelgsang's [`minix1-unwrap`](https://github.com/cnvogelg/minix1-unwrap/tree/main), so that the sources and files can be read without an emulator. `disk02` is the top of the tree, the other floppies are below `usr/`. |
| `disk/1.5.10.1/` | The same for the 1.5.10.1 floppy set, also made with `minix1-unwrap` and in the same layout: `diff -r disk/1.5.10 disk/1.5.10.1` shows everything the update changed. Section 6 shows how. |
| `disk/1.5.10.2/` | The same for the 1.5.10.2 floppy set: `diff -r disk/1.5.10.1 disk/1.5.10.2` shows everything the second update changed. |
| `emu/config/` | The FS-UAE configurations, two per version: Kickstart 1.3 and AROS ROM. |
| `emu/images/1.5.10/` | The original images, unchanged, from http://download.minix3.org/previous-versions/Amiga/: the boot disk archive `amboot.lha` and, in `floppies/`, the disks 02–09. The floppies were moved into `floppies/` so that both versions have the same layout; the links in `index.html` still refer to the original layout of the download directory. |
| `emu/images/1.5.10.1/` | The files of the 1.5.10.1 update from `Minix_Amiga_Upd92.tgz`, unchanged (boot disk `boot.lzh`, sources `src.tar.Z`, `HOWTOINSTALL`), and in `floppies/` the complete 1.5.10.1 floppy set: the disks 02–09 of 1.5.10 with the update installed as `HOWTOINSTALL` and `src.tar.Z` describe it (programs adapted with `chmem`, sources patched, new include files, `Makedev` and `format`). `floppies/README.md` says what was changed and how. |
| `emu/images/1.5.10.2/` | The files of the 1.5.10.2 update from `Minix_Amiga_Upd92.tgz` (`aminix/upd2`), unchanged (boot disk `boot.lzh`, patches and sources `src.tar.Z` with `INSTALL`), and in `floppies/` the complete 1.5.10.2 floppy set: the 1.5.10.1 floppies with the update installed as `INSTALL` describes it (sources and include files patched, new files in `/etc` and `/dev`, C library, `ps` and `login` compiled in MINIX). `floppies/README.md` says what was changed and how. |
| `emu/work/` | The working copies that FS-UAE uses and writes to, created by the scripts in `utils/`. Not part of the repository. |
| `utils/` | Scripts that turn the images into working copies for the emulator (section 6). |

The images in `emu/images/` are never changed. Everything FS-UAE uses and
writes to is in `emu/work/`. All commands in this guide are run from the
top directory of the repository.

## 3. Amiga MINIX 1.5.10

### 3a. The boot disk

```bash
utils/lha2adf.sh emu/images/1.5.10/amboot.lha emu/work/1.5.10/minix-boot.adf \
                 'BOOT:Minix -s 0 -e 512'
```

The script unpacks the archive, replaces `s/startup-sequence` with the line
given as third argument, and writes everything to a new ADF with the OFS file
system, the volume name `BOOT` and the standard AmigaDOS boot block. It ends
with `used: 666` of 1760 blocks.

**Parameters:**

- **`emu/work/1.5.10/minix-boot.adf`** – working copies go to `emu/work/`,
  which is not part of the repository; the configuration expects the boot
  disk there.
- **`BOOT`** (fixed in the script) – the loader is called as `BOOT:Minix` and
  finds `BOOT:minix.img` through the volume name.
- **The third argument replaces the start-up sequence.** In the archive,
  `s/startup-sequence` only runs `BOOT:c/nag`, which displays “you will have
  to install it”. The original installation script `scripts/minstall1.3`
  would copy Workbench commands (`Copy`, `Assign`, `SetMap`, `Ram-Handler` …)
  to the disk – these are copyrighted and not needed here – and would install
  `s/REAL-startup-sequence`:

  ```
  BOOT:c/assign devs: BOOT:devs
  BOOT:c/setmap m_usa1
  BOOT:Minix -s 0 -e $200
  ```

  Only the last line is needed: it calls the MINIX loader. The first two lines
  would need Workbench commands and only set the keyboard layout.
- **`-s 0`** – *kernel destination address* (default `$000200`): the loader
  copies `minix.img` to address 0. The image starts with a complete 68000
  vector table and is linked for address 0, so the vector table ends up
  where the CPU expects it and MINIX takes over the machine.
- **`-e 512`** – *kernel execute address*: after copying, the loader jumps to
  0x200. The image holds zero words from 0x200 to 0x3FF, which the 68000
  executes as harmless `ori.b #0,d0`, up to the start-up code at 0x400, the
  address the reset vector points to.
- **`512` instead of `$200`** – the loader reads numbers with `$` as
  hexadecimal and all others as decimal (`strval()` in `src/minix/loader.c`),
  so both mean the same. The AROS shell, however, takes `$200` for an
  environment variable and asks for the volume `ENV:`; the Workbench 1.3 shell
  did not have such variables.

### 3b. The 720 KB floppies

```bash
utils/copydisks.sh emu/images/1.5.10/floppies emu/work/1.5.10
```

The script copies every file of exactly 737,280 bytes (80 tracks × 2 sides ×
9 sectors × 512 bytes) from the original directory to the working directory
and adds the extension `.img`: `disk02` → `disk02.img` … `disk09` →
`disk09.img`. Other files are skipped.

**Parameters:**

- **Source `emu/images/1.5.10/floppies`** – the originals stay unchanged.
- **Target `emu/work/1.5.10`** – FS-UAE writes into these copies
  (`writable_floppy_images = 1`), so everything you change in MINIX ends up
  there.
- **Existing copies are kept** (message `kept: …`) so that your changes are
  not lost by running the script again. To start over with the originals,
  use `-f`:

  ```bash
  utils/copydisks.sh -f emu/images/1.5.10/floppies emu/work/1.5.10
  ```

### 3c. FS-UAE configuration

The configurations are `emu/config/minix-1.5.10.fs-uae` (Kickstart 1.3)
and `emu/config/minix-1.5.10-aros.fs-uae` (AROS ROM); they differ only in
`kickstart_file`. The essential settings:

| Setting | Value | Why |
|---|---|---|
| `amiga_model` | `A500` | Amiga MINIX 1.5.10 is made for the 68000 |
| `chip_memory`, `slow_memory` | `512` each | 512 KB chip RAM + 512 KB slow RAM, like an A500 with memory expansion |
| `floppy_drive_count` | `2` | boot disk and root disk at the same time |
| `floppy_drive_0` | `minix-boot.adf` | DF0: – the Amiga boots from it |
| `floppy_drive_1` | `disk02.img` | DF1: – the root disk (`2,9` at the prompt) |
| `floppy_image_0` … `_8` | all nine images | list for swapping disks in the F12 menu |
| `writable_floppy_images` | `1` | write changes directly into the working copies instead of overlay files |
| `kickstart_file` | `amiga-os-130.rom` or `internal` | Kickstart 1.3 from FS-UAE's Kickstarts directory, or its built-in AROS ROM (section 0) |

All paths are relative to the configuration file (FS-UAE resolves them
against its directory, not against the current directory), so it works
wherever the repository is cloned.

### 3d. Starting and using MINIX

```bash
fs-uae emu/config/minix-1.5.10.fs-uae        # Kickstart 1.3
fs-uae emu/config/minix-1.5.10-aros.fs-uae   # or: AROS ROM
```

1. The Amiga (Kickstart 1.3 or AROS) boots from `DF0:`, the boot disk `emu/work/1.5.10/minix-boot.adf` that
   `utils/lha2adf.sh` created from `amboot.lha` (section 3a). It runs the
   start-up sequence, which calls the MINIX loader, and the loader loads the
   kernel. After a little less than a minute (emulated floppy speed):

   ```
   Booting MINIX 1.5.  Copyright 1991 Prentice-Hall, Inc.
   Insert ROOT diskette and hit RETURN (or specify bootdev)
   ```

2. Load the root disk from `DF1:`: **Type `2,9` and press RETURN.** This is
   device major 2 (floppy), minor 9 (`dd1`, drive `DF1:`), where `disk02.img`
   is inserted. Pressing RETURN alone would read `DF0:` (`dd0`, 2,8), which
   still holds the boot disk.

   MINIX loads the root disk into the RAM disk:

   ```
   Memory size = 1479K  MINIX = 153K  RAM disk = 160K  Available = 1166K
   RAM disk loaded.    Please remove root diskette.
   Please insert /usr diskette in drive 0.  Then hit RETURN.
   ```

3. **Mount the `/usr` disk (`disk03.img`) in `DF0:`:**
   1. Press **F12** to open the FS-UAE menu.
   2. Select drive **DF0:** and replace `minix-boot.adf` with `disk03.img`
      (the boot disk is no longer needed once the kernel is running).
   3. Close the menu with **F12** or **ESC**, then press **RETURN** at the
      MINIX prompt.

   `/etc/rc` automatically mounts `/dev/dd0` (`DF0:`) on `/usr`, making the
   system binaries in `/usr/bin` available. (If you press RETURN without
   swapping `disk03.img` into `DF0:`, `/etc/rc` reports “/dev/dd0 is not a
   valid file system” and skips `/usr`.)

4. Log in:

   | User | Password |
   |---|---|
   | `root` | `Geheim` |
   | `ast` | `Wachtwoord` |

5. To quit: `sync`, then close FS-UAE. The changes are in the working copies
   in `emu/work/1.5.10/`; the originals remain unchanged.

The keyboard has the US layout (the start-up sequence does not run
`SetMap`).

### 3e. What is on which floppy

From `emu/images/1.5.10/README`, checked against the root directories of the
images:

| Image | Contents | Main directories |
|---|---|---|
| `amboot.lha` | the contents of the boot disk as an LHA archive: loader `Minix`, boot image `minix.img`, keymaps, transfer tool, loader sources. `utils/lha2adf.sh` turned it into the boot disk `emu/work/1.5.10/minix-boot.adf` (section 3a), with the start-up sequence that calls the loader | – |
| `disk02` | root file system | `/bin` (cat, cp, login, ls, sh …), `/dev`, `/etc` (rc, passwd, mount …), empty `/usr` and `/user` as mount points |
| `disk03` | system binaries #1 – the `/usr` disk | `bin/` (66 commands), `adm/`, `ast/` (home of user ast) |
| `disk04` | system binaries #2 | `bin/` (44 commands: cal, cdiff, backup …) |
| `disk05` | system binaries #3 | `bin/` (50 commands: mdb, nroff, patch …), `lib/` (fortune data, more help, tmac) |
| `disk06` | C compiler | `bin/` (`cc`, `as`), `lib/` (`cpp`, `cem`, `cg`, `ld` …), `include/` |
| `disk07` | operating system sources | `src/` (kernel, fs, mm, lib, test, tools, commands) |
| `disk08` | command sources #1 | `src/commands/` |
| `disk09` | command sources #2 | `src/commands/`, `lib/dictionary.Z` |

`/etc/rc` mounts only the `/usr` disk (`disk03`) in drive 0. The other disks
can be mounted by hand, for example in DF1: (free after the root disk has
been loaded into the RAM disk) on the empty directory `/user`:

```
/etc/mount /dev/dd1 /user
ls /user/bin
/etc/umount /dev/dd1
```

## 4. Amiga MINIX 1.5.10.1

1.5.10.1 is the first update of Amiga MINIX, published on Aminet in 1991
(`archives/aminet/Minix_Amiga_Upd92.tgz`). It brings a new kernel and loader
on a new boot disk (`boot.lzh`), a hard disk driver for the Commodore
controllers (A590, A2090, A2091, A3000) and changed sources (`src.tar.Z`).
The floppies 02–09 are those of 1.5.10 with the update installed, see
`emu/images/1.5.10.1/floppies/README.md`. Starting works as for 1.5.10;
this section describes the differences.

### 4a. The boot disk

The start-up sequence depends on the ROM (section 0, “Which Kickstart
ROM?”).

**With Kickstart 1.3:**

```bash
utils/lha2adf.sh emu/images/1.5.10.1/boot.lzh emu/work/1.5.10.1/minix-boot.adf \
                 'boot:minix -kmapr boot:minix_keymap -k boot:minix.img'
```

This is the line of the start-up sequence in `boot.lzh`, which needs no
Workbench commands:

```
boot:c/cat boot:s/message
boot:minix -kmapr boot:minix_keymap -k boot:minix.img
```

- **`-kmapr boot:minix_keymap`** – read the MINIX keymap from the boot disk.
- **`-k boot:minix.img`** – the kernel image. `-s` and `-e` are not needed:
  the 1.5.10.1 loader copies the kernel to address 0 and starts it at
  0x200 by default.

`boot:c/cat boot:s/message` only showed a welcome text and is left out.

**With the AROS ROM:**

```bash
utils/lha2adf.sh emu/images/1.5.10.1/boot.lzh emu/work/1.5.10.1/minix-boot-aros.adf \
                 'echo >RAM:memory "0 80000 1 200000 800000 2"
boot:minix -m RAM:memory -kmapr boot:minix_keymap -k boot:minix.img'
```

The boot disk gets its own name, `minix-boot-aros.adf`, so that both boot
disks can exist side by side; `minix-1.5.10.1-aros.fs-uae` uses it. The
third argument is two lines (the line break inside the quotes is part of
it). The loader asks AmigaOS where memory is (`TypeOfMem()`), and the
AROS ROM also reports its own ROM areas (0xE00000, 0xF80000) as memory.
MINIX then puts data there, and the screen shows white bars instead of
text. The loader option `-m` gives it the real memory map instead:

- **`echo >RAM:memory "…"`** – writes the memory map to a file in the RAM
  disk. Each chunk is three hexadecimal numbers: start, size, type
  (1 = chip, 2 = fast). `0 80000 1` is 512 KB chip RAM at address 0,
  `200000 800000 2` 8 MB fast RAM at 0x200000, as in the configuration.
  If you change the memory in the configuration, change this line too.
- **`-m RAM:memory`** – read the memory map from that file.

This line does not work with Kickstart 1.3: there `echo` is not built
into the shell but a command in `C:`, which the boot disk does not have
(“Unknown command echo”).

Either way the script ends with `used: 771` of 1760 blocks.

### 4b. The 720 KB floppies

```bash
utils/copydisks.sh emu/images/1.5.10.1/floppies emu/work/1.5.10.1
```

As in section 3b, from the 1.5.10.1 floppy set; `README.md` in that
directory is skipped.

### 4c. FS-UAE configuration

The configurations are `emu/config/minix-1.5.10.1.fs-uae` (Kickstart 1.3,
boot disk `minix-boot.adf`) and `emu/config/minix-1.5.10.1-aros.fs-uae`
(AROS ROM, boot disk `minix-boot-aros.adf`). They differ from 1.5.10 in
the memory and the paths:

| Setting | Value | Why |
|---|---|---|
| `amiga_model` | `A500` | 68000, as for 1.5.10 |
| `chip_memory` | `512` | 512 KB chip RAM |
| `slow_memory` | `0` | no slow RAM |
| `fast_memory` | `8192` | 8 MB memory expansion (Zorro II fast RAM at 0x200000) |
| `floppy_drive_0`, `floppy_drive_1`, `floppy_image_0` … `_8` | `../work/1.5.10.1/…` | the 1.5.10.1 working copies |

With the AROS ROM, the memory must match the memory map in the start-up
sequence (section 4a).

### 4d. Starting and using MINIX

```bash
fs-uae emu/config/minix-1.5.10.1.fs-uae        # Kickstart 1.3
fs-uae emu/config/minix-1.5.10.1-aros.fs-uae   # or: AROS ROM
```

The steps are those of section 3d: type `2,9` for the root disk, swap
`disk03.img` into DF0: with F12, log in as `root` with `Geheim`. With 8 MB
MINIX reports:

```
Memory size = 8636K  MINIX = 176K  RAM disk = 160K  Available = 8300K
```

The keyboard uses the keymap `minix_keymap` from the boot disk.

## 5. Amiga MINIX 1.5.10.2

1.5.10.2 is the second and last update of Amiga MINIX, written by Michael
Brouwer in December 1991 (`aminix/upd2` in
`archives/aminet/Minix_Amiga_Upd92.tgz`). It brings a new kernel on a new
boot disk (`boot.lzh`) with four virtual consoles, scrolling with the
copper (about ten times faster), a blinking cursor, a screen blanker, a
new serial driver and more VT100 escape sequences, and in `src.tar.Z`
patches for the sources, new files for `/etc` and `/dev`, faster library
routines, the `ps` of MINIX 1.6 and a new `login`. The floppies 02–09 are
those of 1.5.10.1 with the update installed, see
`emu/images/1.5.10.2/floppies/README.md`. Starting works as for 1.5.10.1;
this section describes the differences.

### 5a. The boot disk

The loader and its call are the same as in 1.5.10.1 (section 4a), only the
kernel `minix.img` is new:

```bash
# Kickstart 1.3:
utils/lha2adf.sh emu/images/1.5.10.2/boot.lzh emu/work/1.5.10.2/minix-boot.adf \
                 'boot:minix -kmapr boot:minix_keymap -k boot:minix.img'

# or AROS ROM:
utils/lha2adf.sh emu/images/1.5.10.2/boot.lzh emu/work/1.5.10.2/minix-boot-aros.adf \
                 'echo >RAM:memory "0 80000 1 200000 800000 2"
boot:minix -m RAM:memory -kmapr boot:minix_keymap -k boot:minix.img'
```

The start-up sequence in `boot.lzh` also shows `s/message` and has a
commented-out `setclock` line; neither is needed. Either way the script
ends with `used: 788` of 1760 blocks.

The 1.5.10.2 floppies need this boot disk: the new `/etc/ttys` does not
work with the `init` of 1.5.10.1 (“init: couldn't exec login”).

### 5b. The 720 KB floppies

```bash
utils/copydisks.sh emu/images/1.5.10.2/floppies emu/work/1.5.10.2
```

As in section 3b, from the 1.5.10.2 floppy set.

### 5c. FS-UAE configuration

The configurations are `emu/config/minix-1.5.10.2.fs-uae` (Kickstart 1.3,
boot disk `minix-boot.adf`) and `emu/config/minix-1.5.10.2-aros.fs-uae`
(AROS ROM, boot disk `minix-boot-aros.adf`). They are those of 1.5.10.1
(section 4c) with the paths `../work/1.5.10.2/…`.

### 5d. Starting and using MINIX

```bash
fs-uae emu/config/minix-1.5.10.2.fs-uae        # Kickstart 1.3
fs-uae emu/config/minix-1.5.10.2-aros.fs-uae   # or: AROS ROM
```

The steps are those of section 3d: type `2,9` for the root disk, swap
`disk03.img` into DF0: with F12. MINIX now starts with black text on a
white screen and reports:

```
Booting MINIX 1.5.10.2  Copyright 1991 Prentice-Hall, Inc.
Memory size = 8588K     MINIX = 184K     RAM disk =  160K     Available = 8244K
```

`/etc/issue` greets with “AmigaMINIX version 1.5.10.2” and asks
“Console login please:”; log in as `root` with `Geheim`.

- **Virtual consoles:** according to `src.README`, hold ALT and press
  F1 … F4 for consoles 0–3; each console has its own login (`/etc/ttys`).
  Kernel messages always go to console 0. The serial port is now
  `/dev/tty4`. In FS-UAE on Linux, Alt is the emulator's modifier key and
  does not reach the Amiga: press Alt+K first to turn on full keyboard
  emulation, then ALT+F1 … F4 switch consoles. F12 turns keyboard
  emulation off again. Tested with the AROS ROM and Kickstart 1.3:
  root logs in on all four consoles.
- **Screen:** 25 lines of 80 characters (`/etc/termcap` is `termcap.ntsc`
  of the update). After three minutes without output or key presses the
  screen goes black; any key brings it back.
- **`ps`:** the new `ps` (on disk05) stops the system on a 68000 – do not
  use it on the A500 for now; see (3) in
  `emu/images/1.5.10.2/floppies/README.md`.

## 6. Scripts in `utils/`

| Script | Purpose |
|---|---|
| `copydisks.sh` | copies the 720 KB floppies as working copies with the extension `.img` (sections 3b, 4b, 5b) |
| `lha2adf.sh` | makes a bootable ADF from an LHA archive, with a new start-up sequence (sections 3a, 4a, 5a) |

Each script prints its usage when called without arguments.

How the 1.5.10.1 and 1.5.10.2 floppy sets were made, and how to do it
yourself inside MINIX, is described in `emu/images/1.5.10.1/floppies/README.md`
and `emu/images/1.5.10.2/floppies/README.md`.

### Unpacking the floppies into `disk/`

The trees in `disk/` were made with Christian Vogelgsang's
[`minix1-unwrap`](https://github.com/cnvogelg/minix1-unwrap), which reads
MINIX floppy images and unpacks the compressed source archives
(`SRC*.a.Z`). disk02 becomes the top of the tree, the other floppies go
below `usr/`, and empty directories get a `.gitkeep` so that git keeps
them. For 1.5.10.1:

```bash
git clone https://github.com/cnvogelg/minix1-unwrap /tmp/minix1-unwrap
python3 -m venv /tmp/minix1-unwrap/venv
/tmp/minix1-unwrap/venv/bin/pip install unlzw3
U="/tmp/minix1-unwrap/venv/bin/python /tmp/minix1-unwrap/unpack_disk.py"
F=emu/images/1.5.10.1/floppies
$U -o disk/1.5.10.1 $F/disk02
$U -o disk/1.5.10.1/usr $F/disk03 $F/disk04 $F/disk05 $F/disk06 $F/disk07 $F/disk08 $F/disk09
find disk/1.5.10.1 -type d -empty -exec touch {}/.gitkeep \;
```

With `emu/images/1.5.10/floppies` and `disk/1.5.10`, or
`emu/images/1.5.10.2/floppies` and `disk/1.5.10.2`, the same commands give
those trees exactly.

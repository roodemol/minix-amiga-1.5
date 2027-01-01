# Amiga MINIX 1.5.10.1 with a hard disk – test report

Status: **not working yet.** The SCSI hard disk driver of MINIX 1.5.10.1
(`usr/src/kernel/amwini.c`) finds the controller and reads the partition
table, but data transfers are unreliable in every emulator and on every
controller tested. The most likely cause: the driver starts the SCSI
command before it programs the DMA controller (section 5). This is backed
by strong evidence but not yet confirmed by a fixed driver. A fix needs a
change to the 1992 kernel; it is not part of this repository yet.

This file records what was tested between December 2026 and January 2027,
with which settings, and why each attempt failed, so the tests can be
repeated once the driver is fixed.

Contents:

1. Hardware the driver supports
2. The test hard disk (HDF)
3. Boot disk and loader options
4. Emulator settings
5. Probable cause: DMA started too late
6. Test results
7. Other findings
8. Earlier reports
9. Next steps

## 1. Hardware the driver supports

`amwini.c` of 1.5.10.1 knows four SCSI controllers. The Zorro II cards are
found through their autoconfig entry (manufacturer 0x202, Commodore); the
A3000 mainboard controller only if the loader found an `scsi.device` in the
Kickstart's device list:

| Controller | Detected by (`amwini.c`, lines 120–144) | Notes |
|---|---|---|
| A590 | `er_Type == 0xd1`, product 2 | uses the transfer counter (TCE/WTC) |
| A2091 | `er_Type == 0xd1`, product 3 | |
| A2090 | `er_Type == 0xc1`, product 1 | |
| A3000 mainboard SCSI | no board found **and** `scsi.device` present | buffer in 32-bit memory (`M_FAST32`) |

The loader option `-hdc <address>` (written as `0xe90000`; without `0x` it
is not read) sets the board address and skips detection. All controller
flags then stay 0, which is the A2091 code path.

Device names come from the new `/dev/Makedev`, which is on disk02 (not
`/usr/Makedev` on disk07 as `HOWTOINSTALL` says): minor =
`(SCSI-ID << 5) | (LUN << 3) | partition`, so partition 1 of SCSI ID 0 is
`/dev/s0l0p1` = major 3, minor 1. The root floppy's old `/dev/hd0` …
`/dev/hd7` are the same minors for ID 0 and can be used for quick tests
without running Makedev.

## 2. The test hard disk (HDF)

100 MB, Rigid Disk Block, 1 head × 32 sectors (16 KB per cylinder,
cylinders 0–6399), three partitions with DosType `MNX\0` and automount off:

| Partition | Cylinders | Size | KB for `mkfs` | MINIX device |
|---|---|---|---|---|
| MINIX | 1–2176 | 34 MB | 34816 | `/dev/s0l0p1` = `/dev/hd1` |
| MROOT | 2177–2368 | 3 MB | 3072 | `/dev/s0l0p2` = `/dev/hd2` |
| HOME | 2369–6399 | 63 MB | 64496 | `/dev/s0l0p3` = `/dev/hd3` |

A MINIX 1.5 (V1) file system counts 1 KB blocks with 16 bits, so one
partition can hold at most 65535 KB (4095 cylinders here).

Created with `rdbtool` from amitools (`python3 -m venv /tmp/at &&
/tmp/at/bin/pip install amitools`):

```
R=/tmp/at/bin/rdbtool
$R -f hd.hdf create size=100Mi + init rdb_cyls=1
$R hd.hdf add start=1    size=2176 name=MINIX dostype=0x4d4e5800 automount=0
$R hd.hdf add start=2177 size=192  name=MROOT dostype=0x4d4e5800 automount=0
$R hd.hdf add start=2369           name=HOME  dostype=0x4d4e5800 automount=0
$R hd.hdf info
```

- `rdb_cyls=1` keeps the RDB in cylinder 0. Without it `rdbtool` reserves
  32 cylinders and partition MINIX no longer starts at byte 16384.
- `add` takes cylinders; sizes like `size=63Mi` are refused with
  "invalid partition range".
- The early tests used a 32 MB HDF (MINIX 22 MB, MROOT 3 MB); the results
  did not depend on the size.

## 3. Boot disk and loader options

The boot disk is built with `utils/lha2adf.sh` from
`emu/images/1.5.10.1/boot.lzh`; the third argument becomes
`s/startup-sequence`.

**A3000 with Kickstart 3.1** – memory map file for 2 MB chip RAM (type 1)
and 8 MB 32-bit RAM (type 3) at `0x07800000`, where FS-UAE and WinUAE put
the A3000's motherboard RAM:

```
utils/lha2adf.sh emu/images/1.5.10.1/boot.lzh emu/work/a3000/minix-boot.adf 'echo >RAM:memory "0 200000 1 7800000 800000 3"
boot:minix -d 0xffffffff -m RAM:memory -kmapr boot:minix_keymap -k boot:minix.img'
```

**A2000 with Kickstart 1.3** – no memory map (under 1.3 the loader reads
exec's memory list itself; 1.3 also has no built-in `echo`), no `-hdc`:

```
utils/lha2adf.sh emu/images/1.5.10.1/boot.lzh emu/work/a2000/minix-boot.adf 'boot:minix -d 0xffffffff -kmapr boot:minix_keymap -k boot:minix.img'
```

`-d 0xffffffff` makes the loader print its diagnostics (CPU, MMU,
`scsi.device present`, RAM chunks, autoconfig boards) and wait for Return.

## 4. Emulator settings

ROMs are not part of the repository; the tests used the ROMs from the
Amiga Forever DVD (`amiga-os-310-a3000.rom`, `amiga-os-130.rom`,
`amiga-boot-a590.rom`, with `rom.key`) and the emulators' built-in AROS.

### FS-UAE 3.1.66

A3000 (the keyboard lines for floppy swapping are left out):

```
amiga_model = A3000
kickstart_file = amiga-os-310-a3000.rom
chip_memory = 2048
fast_memory = 8192
hard_drive_0 = ../work/a3000/hd.hdf
hard_drive_0_controller = scsi
uae_cpu_speed = max
```

- `kickstart_file` with a bare file name is looked up in
  `~/Documents/FS-UAE/Kickstarts/`.
- `hard_drive_0_controller = scsi` attaches the HDF to the A3000
  mainboard controller at SCSI ID 0. `scsi_a3000` is not a valid value.
- On the A3000 model `fast_memory` becomes 32-bit RAMSEY memory at
  `0x07800000`; there is no RAM at `0x200000`.

A2000 with an A590/A2091 card:

```
amiga_model = A2000
kickstart_file = amiga-os-130.rom
chip_memory = 1024
slow_memory = 512
fast_memory = 0
hard_drive_0 = ../work/a2000/hd.hdf
hard_drive_0_controller = scsi_a2091
uae_a2091_rom_file = amiga-boot-a590.rom
```

- `uae_a2091_rom_file` takes a bare file name, which is found in
  `~/Documents/FS-UAE/Kickstarts/`, or an absolute path (`~` and `$BASE`
  are not expanded in `uae_*` options). `:ENABLED` instead of a file
  enables the card without a boot ROM.
- **No Zorro II fast RAM** – see section 7.1.
- `uae_a2091_rom_options = subtype=dmac01` (A590, product 2) or
  `dmac02` (A2091, product 3) selects the card type; `subtype=A2091` is
  ignored.

### WinUAE 6.1.1 (Unix port)

WinUAE itself runs only on Windows. The tests used a Unix port built from
the fork at https://github.com/reinauer/WinUAE, branch `back-to-the-roots`
(build instructions in its `README_unix.md`), version 6.1.1, Git
`4ff266eb`.

Configuration keys checked against `cfgfile.cpp` of the WinUAE sources.
A3000:

```
chipset=ecs
chipset_compatible=A3000
scsi_a3000=true
cpu_model=68030
fpu_model=68882
cpu_24bit_addressing=false
chipmem_size=4
a3000mem_size=8
hardfile2=rw,DH0:/path/to/hd.hdf,0,0,0,512,0,,scsi0_a3000
```

A2000 with A590:

```
chipset=ecs_agnus
chipset_compatible=A2000
cpu_model=68000
chipmem_size=2
bogomem_size=2
fastmem_size=0
a2091_rom_file=/path/to/amiga-boot-a590.rom
a2091_rom_options=subtype=dmac01
hardfile2=rw,DH0:/path/to/hd.hdf,0,0,0,512,0,,scsi0_a2091
```

`chipmem_size` counts 512 KB units, `bogomem_size` 256 KB units,
`a3000mem_size` MB.

### The data test

The same test was used everywhere: write floppy disk08 raw to partition
MINIX, read it back, and compare on the host.

```
cp /usr/bin/dd /usr/bin/sum /bin
/etc/umount /dev/dd0
# insert disk08 in DF0
dd if=/dev/dd0 of=/dev/hd1 bs=1024 count=720
sync
dd if=/dev/dd0 bs=1024 count=720 | sum      # 09879 1440
dd if=/dev/hd1 bs=1024 count=720 | sum
dd if=/dev/hd1 bs=1024 count=720 | sum
```

On the host (partition MINIX starts at block 32 = 16 KB):

```
dd if=hd.hdf bs=1024 skip=16 count=720 2>/dev/null | cmp - disk08.img && echo IDENTICAL
```

At the root prompt ("Insert ROOT diskette and hit RETURN (or specify
bootdev)") a device can be typed as `major,minor`: `2,1` loads the root
file system from DF1, which saves a floppy swap.

## 5. Probable cause: DMA started too late

All controllers share `HDrdwr()` in `amwini.c`. It does, in this order:

| Line | Action |
|---|---|
| 475 | DMAC control register: direction, interrupt enable, TCE on the A590 |
| 478 → 393 | `HDrdwr1SCSI()`: WD33C93 command `WD_CMD_SELXFER` (select and transfer) – the transfer starts here |
| 485 | A590 only: transfer count (`WTC`) |
| 486 | DMA address (`SAC`) |
| 488 | start DMA (`ST_DMA`) |
| 491 | wait for the interrupt |

The SCSI chip is started before the DMA controller knows where to put the
data. On real hardware of 1991 the selection of a SCSI disk takes long
enough for the CPU to set `SAC` and `ST_DMA` first. In an emulator the
disk answers at once, and the data goes to whatever address the DMA
controller still holds.

This is a diagnosis, not yet a proven fact: it will be confirmed only
when a driver with the order changed passes the data test (section 8).
The evidence so far:

Strongest evidence (WinUAE 6.1.1, A3000, AROS): the kernel halts with
`Exception 3 (0) at 2 -> 7`. The exception 3 vector (address `0x0C`)
contains 7 – the host ID that `rdbtool` writes at offset `0x0C` of the
Rigid Disk Block. The first block the driver read was DMA'd to physical
address 0 and overwrote the exception vectors. Under AROS the address
register is 0 after reset; under Kickstart 3.1 it still points to the last
buffer of `scsi.device`, so the data lands there, MINIX's own buffer keeps
its old contents, and no error is reported.

The diagnosis fits all results below:

- FS-UAE's older DMAC emulation usually waits, so most transfers work and
  single blocks fail now and then (A3000 with Kickstart 3.1).
- WinUAE 6.1 emulates the DMAC more closely ("A590/A2091 and A3000 DMAC
  word/long transfer size limits emulated" in its change log); there the
  race is lost almost every time.
- The A3000 path copies through its own buffer and never notices; the A590
  path checks the transfer count and reports "Unrecoverable write error".
- This also fits the report on a1k.org (December 2026) of 1.5.10.1 running
  on an emulated A3000 with FS-UAE but not with Amiberry, whose emulation
  core is newer.

## 6. Test results

"Data test" is the test of section 4. CPU speed `max` is
`uae_cpu_speed = max` / `cpu_speed=max`.

| No | Emulator | Machine | Kickstart | Controller / loader | CPU | Result | Observation | Cause |
|---|---|---|---|---|---|---|---|---|
| 1 | FS-UAE 3.1.66 | A3000 | AROS | mainboard SCSI | max | not detected | `scsi.device present 0`, "Couldn't find harddisk controller!" | AROS has no `scsi.device`; the driver only enables the A3000 path when it is present |
| 2 | FS-UAE 3.1.66 | A3000 | AROS + test loader¹ | mainboard SCSI | max | error | partition table shown; 59 of 3000 blocks wrong without error message; `setup_usr`: "cpdir: can't create"; later every access fails | DMA race (section 5); controller not set up by a ROM |
| 3 | FS-UAE 3.1.66 | A3000 | AROS + test loader¹ | mainboard SCSI | real / compatible / cycle exact | hangs | hangs during disk initialisation | waits for the interrupt after the SCSI reset |
| 4 | FS-UAE 3.1.66 | A3000 | 3.1 (40.68) | mainboard SCSI | max | OK | data test IDENTICAL twice (28 Dec 2026) | could not be reproduced later with the same settings (tests 5 and 6): the race was won by chance |
| 5 | FS-UAE 3.1.66 | A3000 | 3.1 (40.68) | mainboard SCSI | max | error | reads stable `40892` instead of `09879` | DMA race |
| 6 | FS-UAE 3.1.66 | A3000 | 3.1 (40.68) | mainboard SCSI | real | error | 1 of 720 blocks wrong (block 576: old data of block 1, zeros, rest shifted by one byte) | DMA race; real speed does not help |
| 7 | FS-UAE 3.1.66 | A2000 | AROS | A2091 without ROM, `-hdc 0xe90000`, fast RAM 8 MB | max | error | second PART block stale: "corrupt PART list" | stale DMA data |
| 8 | FS-UAE 3.1.66 | A2000 | AROS | as 7 | real | hangs | hangs at kernel start | as 3 |
| 9 | FS-UAE 3.1.66 | A2000 | 1.3 (34.5) | as 7 | max | error | partition table shown; `cmp` differs from byte 1; write error block 107; reading: exception 3 in FS | card seen as `typ d9` (section 7.1); with `-hdc` the A2091 path runs on an A590 without TCE; DMA race |
| 10 | FS-UAE 3.1.66 | A2000 | 1.3 (34.5) | A590 ROM, no `-hdc`, fast RAM 8 MB | max | hangs | `scsi.device present 1`, `typ d9`; "AllocMem: using 16-bit …", then hangs | card not detected, so `scsi.device` makes the driver assume an A3000 and access `0xDD0000` |
| 11 | FS-UAE 3.1.66 | A2000 | 1.3 (34.5) | A590 ROM, `-hdc 0xe90000`, fast RAM 8 MB | max | error | partition table shown; reading: exception 3 in FS, pc `0x1D4C6` | as 9; the ROM alone does not help |
| 12 | FS-UAE 3.1.66 | A2000 | AROS | `subtype=A2091` | max | not detected | still product 2, `typ d9` | wrong subtype name (`dmac01`/`dmac02`) |
| 13 | WinUAE 6.1.1 | A3000 | 3.1 (40.68) | `scsi0_a3000` | max | error | `scsi.device present 1`, MMU type 3; no partition table, no error; MINIX boots without disk | DMA race: the RDB block went to the old `scsi.device` buffer |
| 15 | WinUAE 6.1.1 | A2000 | 1.3 (34.5) | A590 ROM, `dmac01`, no fast RAM, no `-hdc` | real | error | `prod 2, typ d1`, detected as A590; partition table correct; many "Unrecoverable write error" (blocks 70, 159, 195 …) | DMA race; the A590 path detects it |
| 16 | FS-UAE 3.1.66 | A2000 | 1.3 (34.5) | A590 ROM, no fast RAM, no `-hdc` | max | error | `prod 2, typ d1`; partition table correct; 14 × "Unrecoverable write error" (blocks 24 … 184), then `dd` stops | DMA race, also with FS-UAE's older DMAC emulation |
| 17 | WinUAE 6.1.1 | A3000 (68020) | AROS + test loader¹ | `scsi0_a3000` | max | error | kernel starts, then `Exception 3 (0) at 2 -> 7`, CPU halted | strongest evidence for the DMA race (section 5) |
| 18 | WinUAE 6.1.1 | A2000 | AROS | A2091 without ROM, `dmac01`, no fast RAM | max | hangs | `prod 2, typ d1`; partition table correct; then hangs after "RAM disk loaded" | detection confirmed; the hang also happens without a hard disk (AROS + 68000 under WinUAE) |
| 19 | WinUAE 6.1.1 | A3000 (68030) | AROS + test loader¹ | `scsi0_a3000` | real, cycle exact | error | same as 17: `Exception 3 (c) at 10 -> 7`, CPU halted | exact CPU timing does not help; the RDB block again went to address 0 |
| 14 | WinUAE 6.1.1 | A3000 | 3.1 (40.68) | `scsi0_a3000` | real, cycle exact | error | Kickstart 3.1 starts, `scsi.device present 1`; no partition table after Return | as 13: exact timing does not help with the original ROM either (see also 19) |

¹ A copy of the loader patched to report `scsi.device present 1` under
AROS (one `bne` replaced by `nop` at offset `0x133e`), so the A3000 path
could be tested without a Kickstart ROM. It is not part of the repository
and is not needed with a real Kickstart 3.1.

## 7. Other findings

### 7.1 Why the A590/A2091 was reported as `typ d9`

The emulators set bit 3 (`0x08`) of the card's `er_Type` when the next
autoconfig board is fast RAM (WinUAE `a2091.cpp`:
`0xc0 | 0x01 | 0x10 | (expansion_is_next_board_fastram() ? 0x08 : 0x00)`).
With 8 MB Zorro II fast RAM the card reads `0xd9`, and the driver, which
compares with exactly `0xd1`, does not find it. Without Zorro II fast RAM
(chip + slow RAM only) it reads `0xd1` and is detected as an A590. A real
A2091 with RAM on the card may show the same problem.

### 7.2 `mkfs` needs a `sync` before `mount`

MINIX 1.5 writes the new file system through the buffer cache, but `mount`
reads the superblock directly from the device. Without `sync` in between,
`mount` reports "not a valid file system".

### 7.3 Root file system and RAM disk

MINIX 1.5 copies the whole root device into the RAM disk at boot. Using a
large partition as root gives an equally large RAM disk; the small MROOT
partition is meant for that.

### 7.4 WinUAE Unix port

- Built from the fork https://github.com/reinauer/WinUAE (branch
  `back-to-the-roots`, Git `4ff266eb`) and run on the Linux desktop of
  the tester. The resulting package needs newer
  libraries (Qt 6.8, SDL3, FFmpeg 7.1); for the cross-checks on an
  Ubuntu 24.04 system it was run in an Ubuntu 25.10 chroot.
- `kickstart_rom_file=:AROS` gives the built-in AROS.
- There are no default keys for the disk swapper; media are changed from
  the status bar (release the mouse with Esc or Ctrl+G, then click DF0) or
  with End+F1 … F4.
- On the tester's desktop Caps Lock could not be switched off again and
  blocked F12 and later the whole keyboard; `setxkbmap -option caps:none`
  before starting avoids it.

## 8. Earlier reports

The problem has been seen before. The first thread and Karl Jeacle's
article below were read for this report; the other sources come from a
collected overview and were not checked in detail.

- **English Amiga Board, "MINIX HDF image trouble with SCSI and XT drives"**
  (rabindranath72, Toni Wilen and others, July 2015 – June 2016,
  https://eab.abime.net/showthread.php?t=79230). With WinUAE, an A590
  with v7 ROMs and the A3000 controller, the MINIX SCSI driver sees the
  HDF and `mkfs` runs without visible errors, but "any intensive disk
  operation results in writing errors" (May 2016). Toni Wilen asked for a
  SCSI log (`-scsiemulog`); the thread ends without a solution. This is
  the same behaviour as tests 9, 15 and 16.
- The same overview names a second EAB thread, "Minix"
  (https://eab.abime.net/showthread.php?t=79233, 2015–2020), where
  rabindranath72 is said to have run 1.5.10.2 on an emulated A1200 with a
  polling IDE driver of his own, and Toni Wilen is said to have pointed out
  that the A2090 does not use an RDB and that emulated controllers need the
  matching controller ROM. Not checked.
- Steve Gerakines, comp.os.minix, "Re: Misc. AmigaMINIX questions",
  3 September 1992: 1.5.10 does not start on an A3000; the 1.5.10.2 boot
  disk does
  (https://discmaster.textfiles.com/view/30666/NN_1992_19.iso/spool/comp/os/minix/4380).
  Not checked for this report.
- Karl Jeacle, "Amiga Minix", CUGI Newsletter (Commodore Users Group of
  Ireland), October 1992
  (https://archive.org/download/cugi-newsletters-part-2/CUGI-Newsletter-1992-Oct.pdf;
  also listed at http://www.jeacle.ie/pub/). He ran 1.5.10 with the
  1.5.10.2 update and a Commodore SCSI hard disk on a real Amiga: the
  1.5.10.2 kernel copied to the boot disk, partition sizes worked out by
  hand, then `mknod` and `mkfs`. The root file system stayed in the RAM
  disk; he copied it back to disk with scripts before shutting down. The
  controller model is not named. This shows that the driver did work on
  real hardware in 1992, which fits section 5: there the SCSI selection
  took long enough for the DMA to be set up in time.

## 9. Next steps

1. First finish Amiga MINIX 1.5.10.2 (the second community update). The
   update does not fix the hard disk problem – `amwini.c` and `amwini.h`
   are identical in 1.5.10.1 and 1.5.10.2 – but doing it first avoids two
   parallel branches: the driver fix is then made once, against the
   1.5.10.2 sources.
2. Patch `HDrdwr()` so that `WTC`, `SAC` and `ST_DMA` are set before
   `HDrdwr1()` starts the SCSI command.
3. Build the kernel inside MINIX and make a new boot disk.
4. Repeat the data test: first with WinUAE 6.1.1 (fails reliably without
   the fix), then with FS-UAE on the A2000 with A590 (test 16) and the
   A3000 (tests 5, 6).
5. Install `/usr` on the hard disk (`HOWTOINSTALL`, with the corrections
   of sections 1 and 7.2) and mount it from `/etc/rc`.

---

This report was compiled by roodemol with the help of AI. The tests with
the original Kickstart ROMs and several of the AROS tests were run by
roodemol; further AROS tests and the analysis of the driver sources were
done with the help of AI and checked by roodemol.

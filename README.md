# 🕵️‍♂️ The Bit-Rot Detective: Persistence In-Class Lab

- ❌ Don't use the Internet.
- ❌ Don't use ChatGPT, Copilot, Grok, Gemini, or any other large language model

**Time Limit:** ~25–30 Minutes  
**Reference Chapters (OSTEP):** Chapter 38 (RAID), Chapter 40 (VSFS Implementation), Chapter 45 (Data Integrity & Protection)  
**Files to Edit:** `detective.c` (only the 3 functions marked `TODO`)

---

## 🚨 Mission Briefing

A 4-disk **RAID-4** storage array holding a **Very Simple File System (VSFS)** image was just hit by a cosmic ray, causing silent data corruption (*bit-rot*) on one of the data blocks. 

Locked inside the root directory of that file system is a file named `secret.txt` containing the capture-the-flag code for today's lab. Unfortunately, the storage driver (`detective.c`) has **three unfinished functions** preventing you from detecting the corruption, rebuilding the lost block, and locating the file's inode.

Your job is to fix the three stages in `detective.c` and recover the secret flag!

---

## ⚡ Quick Start

1. Build and run the test suite:
   ```bash
   make test
   ```
2. On your first run, `make test` will automatically generate the `disks/` directory (`disk0.img`–`disk3.img` and `checksums.bin`), compile `detective.c`, and run the verification harness:
   ```text
   === THE BIT-ROT DETECTIVE: C TEST SUITE ===

   [FAIL] Stage 1 (Ch. 45 Integrity): fletcher16("OSTEP")=0x0000 (expected 0xb18c)...
   ```
3. Open `detective.c`, complete **Stage 1**, **Stage 2**, and **Stage 3**, and re-run `make test` after each fix until all 3 stages pass!

---

## 🗺️ System Architecture Reference

### 1. RAID-4 Array Layout (OSTEP Ch. 38)
The 12 blocks of our VSFS volume (each **64 bytes**) are striped across 3 data disks (`disk0`–`disk2`) with a dedicated XOR parity disk (`disk3`):

| Stripe Index | `disk0.img` (Data) | `disk1.img` (Data) | `disk2.img` (Data) | `disk3.img` (Parity) |
|---|---|---|---|---|
| **Stripe 0** | FS Block 0 (Superblock) | FS Block 1 (Inode Bmap) | FS Block 2 (Data Bmap) | `B0 ^ B1 ^ B2` |
| **Stripe 1** | FS Block 3 (Inodes 0–3) | FS Block 4 (Inodes 4–7) | FS Block 5 (Root Dir `/`) | `B3 ^ B4 ^ B5` |
| **Stripe 2** | FS Block 6 (Data) | FS Block 7 (Data) | FS Block 8 (Data) | `B6 ^ B7 ^ B8` |
| **Stripe 3** | FS Block 9 (Data) | FS Block 10 (Data) | FS Block 11 (Data) | `B9 ^ B10 ^ B11` |

---

### 2. VSFS On-Disk Structures (OSTEP Ch. 40)
Each block is `BLOCK_SIZE` (**64 bytes**), and each `inode_t` is `INODE_SIZE` (**16 bytes**). That means **4 inodes are packed into each 64-byte Inode Table block**:

| FS Block | Contents | Byte Offset `0..15` | Byte Offset `16..31` | Byte Offset `32..47` | Byte Offset `48..63` |
|---|---|---|---|---|---|
| **Block 3** | Inode Table (Part 1) | `inum 0` (Root `/`) | `inum 1` | `inum 2` | `inum 3` |
| **Block 4** | Inode Table (Part 2) | `inum 4` | `inum 5` (`secret.txt`) | `inum 6` | `inum 7` |

---

## 🛠️ Your 3 Tasks in `detective.c`

### Stage 1: Detect the Bit-Rot (`fletcher16` — OSTEP Ch. 45.5)
The disk controller stored known-good 16-bit Fletcher checksums for every data block before the cosmic ray hit. Implement `fletcher16(const uint8_t *data, size_t len)`:
* Initialize two 32-bit running sums: `uint32_t s1 = 0, s2 = 0;`
* Loop over every byte `data[i]` from `0` to `len - 1`:
  * `s1 = (s1 + data[i]) % 255;`
  * `s2 = (s2 + s1) % 255;`
* Return the 16-bit combined checksum: `(uint16_t)((s2 << 8) | s1);`

---

### Stage 2: Reconstruct the Corrupted Block (`recover_raid4_block` — OSTEP Ch. 38.6)
Once Stage 1 pinpoints the exact `(failed_disk, stripe)` that failed its checksum, reconstruct its 64 bytes into `out_block`:
* Recall that in RAID-4, $\text{Parity} = D_0 \oplus D_1 \oplus D_2$.
* By the properties of XOR ($\oplus$), any lost data block $D_i$ can be reconstructed by XORing all **other** healthy data disks in that same stripe together with the **Parity Disk** (`disks[PARITY_DISK][stripe]`).
* Loop across all `BLOCK_SIZE` (64) bytes and XOR the parity block with every data disk `d` where `d != failed_disk`.

---

### Stage 3: Fix the VSFS Inode Table Lookup (`read_inode` — OSTEP Ch. 40.3)
Now that the VSFS image is healthy, we need to read `secret.txt` (which is **Inode 5**). However, the previous developer wrote a buggy `read_inode()` calculation:
```c
/* BUGGY CODE: */
uint32_t blk_idx = inode_table_start + inum;
uint32_t offset  = 0;
```
Because `INODES_PER_BLOCK` (4) inodes share each 64-byte block, looking up `inum 5` at `inode_table_start + 5` reads way past the inode table! Fix `blk_idx` and `offset` using integer division (`/`) and modulo (`%`):
1. **Block Index (`blk_idx`):** `inode_table_start + (inum / INODES_PER_BLOCK)`
2. **Byte Offset (`offset`):** `(inum % INODES_PER_BLOCK) * INODE_SIZE`

---

## ✅ Submitting Your Work

Once `make test` outputs:
```text
🎉 ALL 3/3 STAGES PASSED! Ready for the FUSE Final Project!
```
Commit and push your updated `detective.c` to GitHub:
```bash
git add detective.c
git commit -m "Complete Bit-Rot Detective lab"
git push
```

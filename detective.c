/*
 * THE BIT-ROT DETECTIVE (Student Implementation)
 * Complete the 3 TODO functions below and run `make test`.
 * Chapters Covered:
 *   - Stage 1: OSTEP Ch. 45 Data Integrity & Protection (Fletcher-16 Checksum)
 *   - Stage 2: OSTEP Ch. 38 RAID-4 Parity Reconstruction
 *   - Stage 3: OSTEP Ch. 40 Very Simple File System (VSFS Inode Indexing)
 */

#include <string.h>
#include "detective.h"

/* =====================================================================
 * STAGE 1: DATA INTEGRITY (OSTEP Ch. 45)
 * ===================================================================== */
uint16_t fletcher16(const uint8_t *data, size_t len) {
    /*
     * TODO (Stage 1): Compute the 16-bit Fletcher checksum for `data` of `len` bytes.
     * Formula (OSTEP Ch. 45.5):
     *   - Maintain two running sums (uint32_t s1 = 0, s2 = 0).
     *   - For each byte data[i] (from i = 0 to len - 1):
     *       s1 = (s1 + data[i]) % 255;
     *       s2 = (s2 + s1) % 255;
     *   - Return the combined 16-bit integer: (uint16_t)((s2 << 8) | s1)
     */
    uint32_t s1 = 0, s2 = 0;
    size_t i;
     for (i=0; i < len; i++) {
        s1 = (s1 + data[i])%255;
        s2 = (s2 + s1)%255;
    }
    return (uint16_t)((s2 << 8) | s1);
}

/* =====================================================================
 * STAGE 2: RAID-4 PARITY RECOVERY (OSTEP Ch. 38)
 * ===================================================================== */
void recover_raid4_block(int failed_disk, int stripe, uint8_t *out_block) {
    /*
     * TODO (Stage 2): Reconstruct the corrupted block at `disks[failed_disk][stripe]`
     * and write the 64 recovered bytes into `out_block`.
     *
     * Hint (OSTEP Ch. 38.6):
     *   In RAID-4, Parity = D0 ^ D1 ^ D2.
     *   Therefore, any lost disk D_i is the byte-wise XOR (^) of all OTHER
     *   healthy data disks (d != failed_disk) AND the parity disk (`disks[PARITY_DISK][stripe]`).
     */
    memcpy(out_block, disks[PARITY_DISK][stripe], BLOCK_SIZE);
     for (int i=0; i < PARITY_DISK; i++) {
        if (i != failed_disk) {
            for (int j=0; j < BLOCK_SIZE; j++) {
                out_block[j] ^= disks[i][stripe][j];
            }
        }
    }
}

/* =====================================================================
 * STAGE 3: VSFS INODE LOOKUP (OSTEP Ch. 40)
 * ===================================================================== */
inode_t read_inode(uint32_t inode_table_start, uint32_t inum) {
    /*
     * TODO (Stage 3): Locate and return the `inode_t` for inode number `inum`.
     * Each block in `fs_blocks` is 64 bytes (`BLOCK_SIZE`), and each `inode_t` is
     * 16 bytes (`INODE_SIZE`), so `INODES_PER_BLOCK` (4) inodes fit in one block.
     *
     * Hint (OSTEP Ch. 40.3):
     *   1. Which block holds `inum`?
     *      uint32_t blk_idx = inode_table_start + (inum / INODES_PER_BLOCK);
     *   2. What byte offset inside `fs_blocks[blk_idx]` starts `inum`?
     *      uint32_t offset = (inum % INODES_PER_BLOCK) * INODE_SIZE;
     */
    uint32_t blk_idx = inode_table_start + inum;
    uint32_t offset  = 0;

    inode_t node;
    memcpy(&node, &fs_blocks[blk_idx][offset], sizeof(inode_t));
    return node;
}

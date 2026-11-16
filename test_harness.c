/*
 * DO NOT MODIFY THIS FILE!
 * Any modifications to test_harness.c will cause the autograder to reject the submission.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "detective.h"

#define EXPECTED_OSTEP_CSUM 0xB18CU  /* fletcher16("OSTEP", 5) */
#define EXPECTED_FLAG_CSUM  0xDECDU

uint8_t  disks[TOTAL_DISKS][STRIPE_BLOCKS][BLOCK_SIZE];
uint16_t expected_checksums[NUM_DATA_DISKS][STRIPE_BLOCKS];
uint8_t  fs_blocks[TOTAL_FS_BLOCKS][BLOCK_SIZE];

static int find_corrupted_block(int *bad_disk, int *bad_stripe) {
    int count = 0;
    for (int d = 0; d < NUM_DATA_DISKS; d++) {
        for (int s = 0; s < STRIPE_BLOCKS; s++) {
            uint16_t actual = fletcher16(disks[d][s], BLOCK_SIZE);
            if (actual != expected_checksums[d][s]) {
                *bad_disk = d;
                *bad_stripe = s;
                count++;
            }
        }
    }
    return count;
}

static void load_raid_array(const char *disk_dir) {
    char path[256];
    for (int d = 0; d < TOTAL_DISKS; d++) {
        snprintf(path, sizeof(path), "%s/disk%d.img", disk_dir, d);
        FILE *f = fopen(path, "rb");
        if (!f) { perror("Failed to open disk image"); exit(1); }
        size_t n = fread(disks[d], BLOCK_SIZE, STRIPE_BLOCKS, f);
        assert(n == STRIPE_BLOCKS);
        fclose(f);
    }
    snprintf(path, sizeof(path), "%s/checksums.bin", disk_dir);
    FILE *cf = fopen(path, "rb");
    if (!cf) { perror("Failed to open checksums.bin"); exit(1); }
    size_t cn = fread(expected_checksums, sizeof(uint16_t), NUM_DATA_DISKS * STRIPE_BLOCKS, cf);
    assert(cn == NUM_DATA_DISKS * STRIPE_BLOCKS);
    fclose(cf);
}

static void assemble_vsfs_blocks(void) {
    for (int s = 0; s < STRIPE_BLOCKS; s++) {
        for (int d = 0; d < NUM_DATA_DISKS; d++) {
            int blk_idx = s * NUM_DATA_DISKS + d;
            memcpy(fs_blocks[blk_idx], disks[d][s], BLOCK_SIZE);
        }
    }
}

static void read_secret_file(char *out_buf, size_t buf_len) {
    superblock_t *sb = (superblock_t *)fs_blocks[0];
    assert(sb->magic == VSFS_MAGIC && "Invalid VSFS Superblock magic!");

    inode_t root_inode = read_inode(sb->inode_table_start, 0);
    if (root_inode.direct_ptr >= TOTAL_FS_BLOCKS) {
        snprintf(out_buf, buf_len, "<INVALID_ROOT_BLOCK_%u>", root_inode.direct_ptr);
        return;
    }

    dirent_t *entries = (dirent_t *)fs_blocks[root_inode.direct_ptr];
    uint32_t secret_inum = entries[1].inum;

    inode_t secret_inode = read_inode(sb->inode_table_start, secret_inum);
    /* Prevent segfault when Stage 3 starter code reads garbage inode pointers! */
    if (secret_inode.direct_ptr >= TOTAL_FS_BLOCKS) {
        snprintf(out_buf, buf_len, "<INVALID_DATA_BLOCK_%u>", secret_inode.direct_ptr);
        return;
    }

    size_t copy_len = secret_inode.size < (buf_len - 1) ? secret_inode.size : (buf_len - 1);
    memcpy(out_buf, fs_blocks[secret_inode.direct_ptr], copy_len);
    out_buf[copy_len] = '\0';

    char *nl = strchr(out_buf, '\n');
    if (nl) *nl = '\0';
}

int main(void) {
    /* Disable stdout block-buffering when piped to `grep` in GitHub Actions */
    setvbuf(stdout, NULL, _IONBF, 0);

    load_raid_array("disks");
    int passed = 0;

    printf("=== THE BIT-ROT DETECTIVE: C TEST SUITE ===\n\n");

    /* --- Test Stage 1 --- */
    uint16_t sanity = fletcher16((const uint8_t *)"OSTEP", 5);
    int bad_d = -1, bad_s = -1;
    int bad_count = find_corrupted_block(&bad_d, &bad_s);

    if (sanity == EXPECTED_OSTEP_CSUM && bad_count == 1 && bad_d == 2 && bad_s == 2) {
        printf("[PASS] Stage 1 (Ch. 45 Integrity): Detected bit-rot on disk%d, stripe %d!\n", bad_d, bad_s);
        passed++;
    } else {
        printf("[FAIL] Stage 1 (Ch. 45 Integrity): fletcher16(\"OSTEP\")=0x%04x (expected 0x%04x), "
               "corrupted_count=%d at (disk=%d, stripe=%d)\n",
               sanity, EXPECTED_OSTEP_CSUM, bad_count, bad_d, bad_s);
        return 1;
    }

    /* --- Test Stage 2 --- */
    uint8_t recovered[BLOCK_SIZE];
    recover_raid4_block(bad_d, bad_s, recovered);
    uint16_t rec_csum = fletcher16(recovered, BLOCK_SIZE);

    if (rec_csum == expected_checksums[bad_d][bad_s]) {
        printf("[PASS] Stage 2 (Ch. 38 RAID-4):    Reconstructed block matches checksum 0x%04x!\n", rec_csum);
        memcpy(disks[bad_d][bad_s], recovered, BLOCK_SIZE);
        passed++;
    } else {
        printf("[FAIL] Stage 2 (Ch. 38 RAID-4):    Reconstructed block checksum 0x%04x != expected 0x%04x\n",
               rec_csum, expected_checksums[bad_d][bad_s]);
        return 1;
    }

    /* --- Test Stage 3 --- */
    assemble_vsfs_blocks();
    char flag[BLOCK_SIZE + 1] = {0};
    read_secret_file(flag, sizeof(flag));
    uint16_t flag_csum = fletcher16((const uint8_t *)flag, strlen(flag));

    if (flag_csum == EXPECTED_FLAG_CSUM && strncmp(flag, "FLAG{", 5) == 0) {
        printf("[PASS] Stage 3 (Ch. 40 VSFS):      Inode resolved! Secret Flag: %s\n", flag);
        passed++;
    } else {
        printf("[FAIL] Stage 3 (Ch. 40 VSFS):      Read \"%s\" (checksum 0x%04x != expected 0x%04x).\n",
               flag, flag_csum, EXPECTED_FLAG_CSUM);
        return 1;
    }

    printf("\n🎉 ALL %d/3 STAGES PASSED! Ready for the FUSE Final Project!\n", passed);
    return 0;
}

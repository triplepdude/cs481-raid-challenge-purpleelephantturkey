#ifndef DETECTIVE_H
#define DETECTIVE_H

#include <stdint.h>
#include <stddef.h>

#define BLOCK_SIZE        64
#define NUM_DATA_DISKS    3
#define PARITY_DISK       3
#define TOTAL_DISKS       4
#define STRIPE_BLOCKS     4
#define TOTAL_FS_BLOCKS   (NUM_DATA_DISKS * STRIPE_BLOCKS)
#define INODE_SIZE        16
#define INODES_PER_BLOCK  (BLOCK_SIZE / INODE_SIZE)  /* 4 inodes per 64B block */
#define VSFS_MAGIC        0x56534653U                /* 'VSFS' */

/* On-Disk VSFS Structures */
typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint32_t inode_table_start;
    uint32_t data_start;
} superblock_t;

typedef struct __attribute__((packed)) {
    uint32_t mode;        /* 1 = directory, 2 = regular file */
    uint32_t size;        /* file size in bytes */
    uint32_t direct_ptr;  /* physical block number of data */
    uint32_t links_count;
} inode_t;

typedef struct __attribute__((packed)) {
    char     name[12];
    uint32_t inum;
} dirent_t;

/* Global RAID-4 array and assembled VSFS blocks (defined in test_harness.c) */
extern uint8_t  disks[TOTAL_DISKS][STRIPE_BLOCKS][BLOCK_SIZE];
extern uint16_t expected_checksums[NUM_DATA_DISKS][STRIPE_BLOCKS];
extern uint8_t  fs_blocks[TOTAL_FS_BLOCKS][BLOCK_SIZE];

/* Student Functions (implemented in detective.c) */
uint16_t fletcher16(const uint8_t *data, size_t len);
void     recover_raid4_block(int failed_disk, int stripe, uint8_t *out_block);
inode_t  read_inode(uint32_t inode_table_start, uint32_t inum);

#endif /* DETECTIVE_H */

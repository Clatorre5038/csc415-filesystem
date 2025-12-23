/**************************************************************
 * Class::  CSC-415-03 Fall 2024
 * Name::  Luis Espinosa, Christian Latorre, Katy O'Brien, John Bagwell, Phuong Nguyen
 * Student IDs::  920344019, 922615418, 921237158, 922052913
 * GitHub-Name::  sweartypalms, LAEV415, arrebolautumn, mekadozi
 * Group-Name::  BitDealers
 * Project:: Basic File System
 *
 * File:: freeSpace.c
 *
 * Description::  This contains the freespace functions
 *
 **************************************************************/

#define USEDBLOCK 0xFFFFFFFF
#define FREEBLOCK 0x00000000

#include "mfs.h"
#include "vcb.h"
#include "fsLow.h"
#include "freeSpace.h"

#include <stdlib.h>

int *fat;

int initFAT(uint64_t numberOfBlocks, uint64_t blockSize, VCB *vcbptr)
{

    // the number of blocks the freespace map needs
    // the total number of bytes needed to store the whole blocks
    int totalBytesNeeded = sizeof(int) * numberOfBlocks;
    int blocksNeeded = (totalBytesNeeded + blockSize - 1) / blockSize; // formula to round blocks
    fat = (int *)malloc(blocksNeeded * blockSize);

    if (!fat)
    {
        perror("FAT memory allocation failed");
        return -1;
    }

    // mark all the space as FREE
    for (int i = 1; i < numberOfBlocks - 1; i++)
    {
        fat[i] = FREEBLOCK;
    }

    // a linked list that points to the next free space/block
    // is going to be used in the getFreeBlocks()
    for (int i = 1; i < numberOfBlocks - 1; i++)
    {
        fat[i] = i + 1; // Point to the next free block
    }


    // mark the VCB as used
    fat[0] = USEDBLOCK;
    for (int i = 1; i <= blocksNeeded; i++)
    {
        fat[i] = USEDBLOCK; // mark FAT blocks as used
    }
    fat[numberOfBlocks - 1] = 0; // mark last block as end

    // write data to list, start writing at block 1
    int blocksWritten = LBAwrite(fat, blocksNeeded, 1);

    if (blocksWritten < 0)
    {
        perror("LBAwrite() failed in freespace.c : initFAT()");
        return -1;
    }
    return blocksNeeded + 1;
}

int getFreeBlocks(uint64_t numberOfBlocks, VCB *vcbptr)
{
    if (numberOfBlocks < 1)
    {
        printf("Invalid numberOfBlocks: %lu\n", numberOfBlocks);
        return -1;
    }

    if (vcbptr == NULL)
    {
        printf("vcbptr is NULL\n");
        return -1;
    }

    if (fat == NULL)
    {
        printf("fat is NULL\n");
        return -1;
    }

    if (numberOfBlocks > vcbptr->freeBlockCnt)
    {
        printf("Not enough free blocks. Requested: %lu, Available: %ld\n", numberOfBlocks, vcbptr->freeBlockCnt);
        return -1;
    }

    int head = vcbptr->firstFreeBlock;

    if (head < 0)
    {
        printf("Invalid first free block: %d\n", head);
        return -1;
    }

    int currBlockLoc = head;
    int prevBlockLoc = -1;

    for (uint64_t i = 0; i < numberOfBlocks; i++)
    {
        if (currBlockLoc < 0)
        {
            printf("Invalid currBlockLoc: %d at iteration: %lu\n", currBlockLoc, i);
            return -1;
        }

        if (i > 0)
        {
            fat[prevBlockLoc] = currBlockLoc; // Link the previous block to the current block
        }

        prevBlockLoc = currBlockLoc;
        currBlockLoc = fat[currBlockLoc];
        vcbptr->freeBlockCnt--;
    }

    fat[prevBlockLoc] = USEDBLOCK;         // Mark the last block as used
    vcbptr->firstFreeBlock = currBlockLoc; // Update the first free block
    return head;
}

int fileWrite(void *buffer, int numberOfBlocks, int location)
{

    int blockSize = 512;

    int blocksWritten = 0;
    int i = 0;

    while (location != USEDBLOCK && i < numberOfBlocks)
    {
        if (LBAwrite(buffer + blockSize * i, 1, location) == -1)
        {
            return -1;
        }
        location = fat[location];
        blocksWritten++;
        i++;
    }

    return blocksWritten;
}

int fileRead(void *buffer, int numberOfBlocks, int location)
{

    int blockSize = vcbptr->blockSize;
    int blocksRead = 0;
    int i = 0;

    while (location != USEDBLOCK && i < numberOfBlocks)
    {
        if (LBAread(buffer + blockSize * i, 1, location) == -1)
        {
            return -1;
        }
        location = fat[location];
        blocksRead++;
        i++;
    }

    return blocksRead;
}

int freeBlocks(int startingBlock, int blocksToFree, VCB *vcbptr)
{
    if (startingBlock < 0 || blocksToFree <= 0 || vcbptr == NULL)
    {
        printf("Invalid parameters passed to freeBlocks()\n");
        return -1;
    }

    if (fat == NULL)
    {
        printf("FAT is not initialized.\n");
        return -2;
    }

    int currentBlock = startingBlock;
    int freedBlocks = 0;
    int previousFirstFreeBlock = vcbptr->firstFreeBlock; // Save the current first free block

    for (int i = 0; i < blocksToFree; i++)
    {
        if (currentBlock == USEDBLOCK || currentBlock < 0)
        {
            printf("Invalid block at iteration %d. Stopping deallocation.\n", i);
            return -3;
        }

        int nextBlock = fat[currentBlock];
        fat[currentBlock] = FREEBLOCK;
        vcbptr->freeBlockCnt++;
        freedBlocks++;

        currentBlock = nextBlock;
    }

    // Update firstFreeBlock to startingBlock and chain the old first free block
    if (startingBlock >= 0)
    {
        fat[startingBlock] = previousFirstFreeBlock; // Link the newly freed block to the old first free block
        vcbptr->firstFreeBlock = startingBlock;      // Update VCB's first free block
    }
    return freedBlocks;
}
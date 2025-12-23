/**************************************************************
* Class::  CSC-415-03 Fall 2024
* Name::  Luis Espinosa, Christian Latorre, Katy O'Brien, John Bagwell, Phuong Nguyen
* Student IDs::  920344019, 922615418, 921237158, 922052913
* GitHub-Name::  sweartypalms, LAEV415, arrebolautumn, mekadozi
* Group-Name::  BitDealers
* Project:: Basic File System
*
* File:: VCB.h
*
* Description::  This contains the VCB struct to be initialized in fsInit.c
*
**************************************************************/

#ifndef VCB_H
#define VCB_H

#include <stdio.h>

typedef struct VCB {

    unsigned int totalBlockCnt;       // # of total blocks in volume
    unsigned int blockSize;           // size of each block in bytes
    unsigned int firstFreeBlock;      // Index where free space starts
    // unsigned int locFAT;              // location of the FAT

    // unsigned int rootLoc;             // block index of root directory entry
    // unsigned int rootSize;            // size of the root

    unsigned long sig;                // file system signature
    unsigned long freeBlockCnt;       // # of free blocks in volume
} VCB;
extern VCB *vcbptr;

#endif
/**************************************************************
* Class::  CSC-415-03 Fall 2024
* Name::  Luis Espinosa, Christian Latorre, Katy O'Brien, John Bagwell, Phuong Nguyen
* Student IDs::  920344019, 922615418, 921237158, 922052913
* GitHub-Name::  sweartypalms, LAEV415, arrebolautumn, mekadozi
* Group-Name::  BitDealers
* Project:: Basic File System
*
* File:: freeSpace.h
*
* Description::  This contains the freespace function declarations
*
**************************************************************/

#ifndef FREESPACE_H
#define FREESPACE_H
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <stdio.h>
#include <string.h>
#include "fsLow.h"
#include <fcntl.h>


#include "vcb.h"



typedef int b_io_fd;

int initFAT(uint64_t numberOfBlocks, uint64_t blockSize, VCB *vcbptr);

int getFreeBlocks(uint64_t numberOfBlocks, VCB *vcbptr);

int fileWrite(void* buffer, int numberOfBlocks, int location);

int freeBlocks(int startingBlock, int blocksToFree, VCB *vcbptr);

int fileRead(void* buffer, int numberOfBlocks, int location);

extern int *fat;

#endif
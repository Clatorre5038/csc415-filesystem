/**************************************************************
 * Class::  CSC-415-03 Fall 2024
 * Name::  Luis Espinosa, Christian Latorre, Katy O'Brien, John Bagwell, Phuong Nguyen
 * Student IDs::  920344019, 922615418, 921237158, 922052913
 * GitHub-Name::  sweartypalms, LAEV415, arrebolautumn, mekadozi
 * Group-Name::  BitDealers
 * Project:: Basic File System
 *
 * File:: fsInit.c
 *
 * Description:: This is where the VCB and the root directory are initialized setting up the file
 * system.
 *
 **************************************************************/

#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <stdio.h>
#include <string.h>

#include "fsLow.h"
#include "mfs.h"
#include "vcb.h"
#include "freeSpace.h"
#include "directory.h"
#include "pathParser.h"

VCB *vcbptr = NULL;

int initFileSystem(uint64_t numberOfBlocks, uint64_t blockSize)
{
	printf("Initializing File System with %ld blocks with a block size of %ld\n", numberOfBlocks, blockSize);
	/* TODO: Add any code you need to initialize your file system. */
	vcbptr = malloc(blockSize);
	// Allocate memory with blockSize to ensure complete block is written.

	if (vcbptr == NULL)
	{
		printf("Failed to allocate mem for VCB pointer.\n");
		return -1;
	}

	int blockInitialized = LBAread(vcbptr, 1, 0);

	if (blockInitialized != 1)
	{
		printf("Failed to read block\n");
	}

	else if (blockInitialized == 1)
	{
		vcbptr->sig = 0x6264343230;
		vcbptr->blockSize = blockSize;
		vcbptr->totalBlockCnt = numberOfBlocks;
		vcbptr->freeBlockCnt = numberOfBlocks;
		vcbptr->firstFreeBlock = 154;

		int writeSuccess = LBAwrite(vcbptr, 1, 0);
		if (writeSuccess == -1)
		{
			printf("file exists but can not open for write\n");
			return -1;
		}
		else if (writeSuccess == -2)
		{
			printf("insufficient space for the volume\n");
			return -2;
		}
		else if (writeSuccess == 1)
		{
			printf("Volume initialized.\n");
		}

		int fatSucess = initFAT(numberOfBlocks, blockSize, vcbptr);
		if (fatSucess < 0)
		{
			printf("FAT Failed. Error: %d \n ", fatSucess);
		}

		directoryEntry *rootDir = createDirectory(DEFAULT_DIRECTORY_SIZE, NULL, "/", vcbptr);
		if (!rootDir)
		{
			printf("Failed to create root directory.\n");
			free(vcbptr);
			return -1;
		}

		ROOTDIR = rootDir;
		CWD = rootDir;
	}

	return 0;
}

void exitFileSystem()
{
	free(vcbptr);
	vcbptr = NULL;
	printf("System exiting\n");
}

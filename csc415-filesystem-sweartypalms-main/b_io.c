/**************************************************************
 * Class::  CSC-415-03 Fall 2024
 * Name::  Luis Espinosa, Christian Latorre, Katy O'Brien, John Bagwell, Phuong Nguyen
 * Student IDs::  920344019, 922615418, 921237158, 922052913
 * GitHub-Name::  sweartypalms, LAEV415, arrebolautumn, mekadozi
 * Group-Name::  BitDealers
 * Project:: Basic File System
 *
 * File:: b_io.c
 *
 * Description:: Basic File System - Key File I/O Operations
 *
 **************************************************************/

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h> // for malloc
#include <string.h> // for memcpy
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include "b_io.h"

#include "directory.h"
#include "pathParser.h"

#define MAXFCBS 20
#define B_CHUNK_SIZE 512

typedef struct b_fcb
{
	/** TODO add al the information you need in the file control block **/
	char *buf;	// holds the open file buffer
	int index;	// holds the current position in the buffer
	int buflen; // holds how many valid bytes are in the buffer

	directoryEntry *fi;
	int blockRemainder;
	int currLocation;
	int filePos;
} b_fcb;

b_fcb fcbArray[MAXFCBS];

int startup = 0; 


void b_init()
{
	
	for (int i = 0; i < MAXFCBS; i++)
	{
		fcbArray[i].buf = NULL; 
	}

	startup = 1;
}


b_io_fd b_getFCB()
{
	for (int i = 0; i < MAXFCBS; i++)
	{
		if (fcbArray[i].buf == NULL)
		{
			return i; 
		}
	}
	return (-1); 
}


b_io_fd b_open(char *filename, int flags)
{
	if (startup == 0)
		b_init(); 

	b_io_fd resultFd = b_getFCB(); 
	if (resultFd == -1)
	{
		printf("Error: no free FCBs available\n");
		return -1;
	}

	
	directoryEntry *parent = NULL;
	int fileIndex = -1;
	char *basename = NULL;

	char *pathCopy = strdup(filename);
	if (pathCopy == NULL)
	{
		printf("Error: strdup failed\n");
		return -1;
	}

	if (parsePath(pathCopy, &parent, &fileIndex, &basename) != 0)
	{
		printf("Error: Failed to parse path\n");
		free(pathCopy);
		return -1;
	}

	// Initialize fcb
	b_fcb *fcb = &fcbArray[resultFd];
	fcb->buf = malloc(B_CHUNK_SIZE);
	fcb->fi = malloc(sizeof(directoryEntry));
	if (!fcb->buf || !fcb->fi)
	{
		printf("Error: failed to allocate FCB buffers\n");
		free(pathCopy);
		freeDir(parent);
		return -1;
	}

	fcb->index = 0;
	fcb->buflen = B_CHUNK_SIZE;
	fcb->index = fileIndex;
	fcb->filePos = 0;
	fcb->currLocation = 0;

	if (fileIndex >= 0)
	{
		directoryEntry *file = &parent[fileIndex];

		if (file->isDirectory == 1)
		{
			printf("Error: path is a directory\n");
			free(pathCopy);
			return -1;
		}

		memcpy(fcb->fi, file, sizeof(directoryEntry));

		
		if ((flags & O_ACCMODE) == O_RDONLY)
		{
			
			fcb->currLocation = file->blockLocation;
		}
		else if ((flags & O_ACCMODE) == O_WRONLY || (flags & O_ACCMODE) == O_RDWR)
		{
			if (flags & O_TRUNC)
			{
				
				if (file->blockLocation != 0)
				{
					if (getFreeBlocks(file->blockLocation, vcbptr) != 0)
					{
						printf("Error: failed to free file blocks\n");
						free(pathCopy);
						return -1;
					}
					file->blockLocation = 0;
				}
				file->size = 0;
				fcb->currLocation = 0;
			}
			else
			{
				fcb->currLocation = file->blockLocation;
			}
		}
		else
		{
			printf("Error: invalid access mode\n");
			free(pathCopy);
			return -1;
		}

		
		file->lastAccessed = time(NULL);
	}
	else if (flags & O_CREAT)
	{
		
		directoryEntry *newFile = fcb->fi;

		
		newFile->creationTime = time(NULL);
		newFile->lastAccessed = newFile->creationTime;
		newFile->lastModificationTime = newFile->creationTime;
		newFile->size = 0;
		newFile->blockLocation = 0;
		newFile->isDirectory = 0;
		strncpy(newFile->name, basename, 255);
		newFile->name[255] = '\0';

		
		int numEntries = parent[0].size / sizeof(directoryEntry);
		int emptySlot = -1;
		for (int i = 0; i < numEntries; i++)
		{
			if (parent[i].name[0] == '\0')
			{
				emptySlot = i;
				break;
			}
		}

		if (emptySlot < 0)
		{
			printf("Error: no space in directory\n");
			free(pathCopy);
			return -1;
		}

		fcb->index = emptySlot;

		
		memcpy(&parent[fcb->index], newFile, sizeof(directoryEntry));

		
		int parentBlocks = (parent[0].size + MINBLOCKSIZE - 1) / MINBLOCKSIZE;

		
		fcb->filePos = 0;
		fcb->currLocation = 0;
	}
	else
	{
		printf("Error: file does not exist\n");
		free(pathCopy);
		return -1;
	}

	free(pathCopy);
	return resultFd;
}


int b_seek(b_io_fd fd, off_t offset, int whence)
{
	if (startup == 0)
		b_init(); 

	
	if ((fd < 0) || (fd >= MAXFCBS))
	{
		printf("Error: Invalid file descriptor.\n");
		return (-1);
	}

	
	b_fcb *fcbEntry = &fcbArray[fd];
	if (fcbEntry->buf == NULL)
	{
		printf("Error: File descriptor %d does not have an open file.", fd);
		return -1;
	}

	
	switch (whence)
	{
	case SEEK_SET: 
		if (offset < 0 || offset >= fcbEntry->buflen)
		{
			printf("SEEK_SET Error: Offset %ld is out of range.\n", offset);
			return -1;
		}
		fcbEntry->index = offset;
		break;

	case SEEK_CUR: 
		if (fcbEntry->index + offset < 0 || fcbEntry->index + offset >= fcbEntry->buflen)
		{
			printf("SEEK_CUR Error: Offset %ld is out of range.\n", offset);
			return -1;
		}
		fcbEntry->index += offset;
		break;

	case SEEK_END: 
		if (offset > 0 || fcbEntry->buflen + offset < 0)
		{
			printf("SEEK_END Error: Offset %ld is out of range.\n", offset);
			return -1;
		}
		fcbEntry->index = fcbEntry->buflen + offset;
		break;

	default: 
		printf("Error: Invalid whence value %d.\n", whence);
		return -1;
	}

	return fcbEntry->index; 
}


int b_write(b_io_fd fd, char *buffer, int count)
{
	if (startup == 0)
		b_init(); 

	
	if ((fd < 0) || (fd >= MAXFCBS))
	{
		return (-1); 
	}

	b_fcb *fcbEntry = &fcbArray[fd];

	
	if (fcbEntry->buf == NULL)
	{
		return -1;
	}

	
	if (buffer == NULL || count < 0)
	{
		return -1; 
	}

	char *bufferBlock = malloc(B_CHUNK_SIZE);
	if (bufferBlock == NULL)
	{
		return -1; 
	}

	int bytesWritten = 0;
	int blockOffset = fcbEntry->currLocation % B_CHUNK_SIZE;
	int bytesToWrite;

	while (bytesWritten < count)
	{
		
		bytesToWrite = B_CHUNK_SIZE - blockOffset;
		if (bytesToWrite > (count - bytesWritten))
		{
			bytesToWrite = count - bytesWritten;
		}

		
		memcpy(bufferBlock + blockOffset, buffer + bytesWritten, bytesToWrite);
		blockOffset += bytesToWrite;
		bytesWritten += bytesToWrite;

		
		if (blockOffset == B_CHUNK_SIZE)
		{
			int lbaPosition = fcbEntry->currLocation / B_CHUNK_SIZE;
			if (LBAwrite(bufferBlock, 1, lbaPosition) < 1)
			{
				free(bufferBlock);
				return -1; 
			}
			blockOffset = 0; 
		}
	}

	
	if (blockOffset > 0)
	{
		int lbaPosition = fcbEntry->currLocation / B_CHUNK_SIZE;
	
		memset(bufferBlock + blockOffset, 0, B_CHUNK_SIZE - blockOffset);
		if (LBAwrite(bufferBlock, 1, lbaPosition) < 1)
		{
			free(bufferBlock);
			return -1; 
		}
	}

	
	fcbEntry->currLocation += bytesWritten;
	if (fcbEntry->currLocation > fcbEntry->buflen)
	{
		
		fcbEntry->buflen = fcbEntry->currLocation;
	}

	free(bufferBlock);
	return bytesWritten;
}

// Interface to read a buffer

// Filling the callers request is broken into three parts
// Part 1 is what can be filled from the current buffer, which may or may not be enough
// Part 2 is after using what was left in our buffer there is still 1 or more block
//        size chunks needed to fill the callers request.  This represents the number of
//        bytes in multiples of the blocksize.
// Part 3 is a value less than blocksize which is what remains to copy to the callers buffer
//        after fulfilling part 1 and part 2.  This would always be filled from a refill
//        of our buffer.
//  +-------------+------------------------------------------------+--------+
//  |             |                                                |        |
//  | filled from |  filled direct in multiples of the block size  | filled |
//  | existing    |                                                | from   |
//  | buffer      |                                                |refilled|
//  |             |                                                | buffer |
//  |             |                                                |        |
//  | Part1       |  Part 2                                        | Part3  |
//  +-------------+------------------------------------------------+--------+
int b_read(b_io_fd fd, char *buffer, int count)
{

	if (startup == 0)
		b_init(); 

	if ((fd < 0) || (fd >= MAXFCBS))
	{
		return (-1); 
	}

	b_fcb *fcbEntry = &fcbArray[fd];

	int bytesRead = 0;
	int offset = 0;

	while (count > 0 && fcbEntry->currLocation < fcbEntry->fi->size)
	{
		int bytesAvailable = fcbEntry->buflen - fcbEntry->index;

		if (bytesAvailable > 0)
		{ 
			int bytesToCopy = (bytesAvailable < count) ? bytesAvailable : count;
			memcpy(buffer + offset, &fcbEntry->index, bytesToCopy);

			fcbEntry->index += bytesToCopy;
			offset += bytesToCopy;
			count -= bytesToCopy;
			bytesRead += bytesToCopy;
		}

		if (count > 0 && bytesAvailable == 0)
		{
		
			int blocksToRead = 1;
			int blocksRead = LBAread(fcbEntry->buf, blocksToRead, fcbEntry->currLocation);

			if (blocksRead <= 0)
				break;

			fcbEntry->currLocation += blocksRead;
			fcbEntry->buflen = blocksRead * B_CHUNK_SIZE;
			fcbEntry->index = 0;
		}
	}

	return bytesRead;
}

int b_close(b_io_fd fd)
{
	if (startup == 0)
		b_init(); 

	if ((fd < 0) || (fd >= MAXFCBS))
	{
		return (-1); 
	}

	b_fcb *fcbEntry = &fcbArray[fd];

	if (fcbEntry->buf != NULL)
	{
		free(fcbEntry->buf);
		fcbEntry->buf = NULL;
	}

	memset(fcbEntry, 0, sizeof(b_fcb)); 

	return 0;
}

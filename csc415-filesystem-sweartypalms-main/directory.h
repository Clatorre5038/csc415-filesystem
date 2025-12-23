/**************************************************************
* Class::  CSC-415-03 Fall 2024
* Name::  Luis Espinosa, Christian Latorre, Katy O'Brien, John Bagwell, Phuong Nguyen
* Student IDs::  920344019, 922615418, 921237158, 922052913
* GitHub-Name::  sweartypalms, LAEV415, arrebolautumn, mekadozi
* Group-Name::  BitDealers
* Project:: Basic File System
*
* File:: directory.h
*
* Description::  This contains the directory function declarations and the directory struct
*
**************************************************************/

#ifndef DIRECTORY_H
#define DIRECTORY_H

#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include "freeSpace.h"
#include "vcb.h"

#define DEFAULT_DIRECTORY_SIZE 50


typedef struct directoryEntry
{
    size_t size;                 // size of file
    time_t creationTime;         // time file created
    time_t lastModificationTime; // date&time file was last modified
    time_t lastAccessed;         // date&time file was last accessed
    mode_t permissions;          // determines permissions of file
    int blockLocation;           // starting block of file or directory data
    int isDirectory;             // 1 if directory, 0 if file
    long location;               // check if block
    char name[256];              // name of file or directory
    

} directoryEntry;

directoryEntry *createDirectory(int numberOfEntries, directoryEntry *parent, char *name, VCB *vcbptr);

int writeDirectory(directoryEntry *dir, int num_blocks, int starting_block);
#endif

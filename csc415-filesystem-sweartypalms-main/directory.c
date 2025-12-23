/**************************************************************
* Class::  CSC-415-03 Fall 2024
* Name::  Luis Espinosa, Christian Latorre, Katy O'Brien, John Bagwell, Phuong Nguyen
* Student IDs::  920344019, 922615418, 921237158, 922052913
* GitHub-Name::  sweartypalms, LAEV415, arrebolautumn, mekadozi
* Group-Name::  BitDealers
* Project:: Basic File System
*
* File:: directory.c
*
* Description::  This contains the directory functions
*
**************************************************************/

#include <string.h>
#include "directory.h"
#include "fsLow.h"


directoryEntry *createDirectory(int numberOfEntries, directoryEntry *parent, char *name, VCB *vcbptr)
{
    if (vcbptr == NULL) {
        printf("Error: VCB pointer passed into createDirectory is NULL.\n");
        return NULL;
    }

    // Check if inputted variables are valid
    if (strlen(name) > 256) {
        printf("Error: Name is too large, creating directory failed.\n");
        return NULL;
    }

    int bytesNeeded = numberOfEntries * sizeof(directoryEntry);
    int blocksNeeded = (bytesNeeded + MINBLOCKSIZE - 1) / MINBLOCKSIZE;
    int bytesToAllocate = blocksNeeded * MINBLOCKSIZE;

    directoryEntry *newDir = malloc(bytesToAllocate);
    if (newDir == NULL) {
        printf("Error: Allocation of directory failed.\n");
        return NULL;
    }

    // Checking how many DE's fit in actual bytes
    int actualEntries = bytesToAllocate / sizeof(directoryEntry);

    // Initializing DE's to a known unused state
    for (int i = 2; i < actualEntries; i++) {
        newDir[i].name[0] = '\0';
        newDir[i].isDirectory = 0;
        newDir[i].size = 0;
        newDir[i].blockLocation = -1;
    }

    // Initialize the current directory entry
    newDir[0].isDirectory = 1;
    strncpy(newDir[0].name, ".", sizeof(newDir[0].name) - 1);
    newDir[0].name[sizeof(newDir[0].name) - 1] = '\0';
    newDir[0].creationTime = time(NULL);
    newDir[0].lastAccessed = time(NULL);
    newDir[0].lastModificationTime = time(NULL);
    newDir[0].size = actualEntries * sizeof(directoryEntry);

    int freeBlockLocation = getFreeBlocks(blocksNeeded, vcbptr);
    if (freeBlockLocation == -1) {
        printf("Error: No free blocks available for directory '%s'.\n", name);
        free(newDir);
        return NULL;
    }
    newDir[0].blockLocation = freeBlockLocation;

    // Initialize the parent directory entry
    strncpy(newDir[1].name, "..", sizeof(newDir[1].name) - 1);
    newDir[1].name[sizeof(newDir[1].name) - 1] = '\0';
    newDir[1].isDirectory = 1;
    newDir[1].creationTime = newDir[0].creationTime;
    newDir[1].lastAccessed = newDir[0].lastAccessed;
    newDir[1].lastModificationTime = newDir[0].lastModificationTime;
    newDir[1].size = newDir[0].size;
    newDir[1].blockLocation = parent ? parent[0].blockLocation : newDir[0].blockLocation;

    if (parent == NULL) {
        LBAwrite(newDir, blocksNeeded, newDir[0].blockLocation);
    } else {
        printf("Creating new directory: %s\n", name);
        int parentSize = parent[0].size / sizeof(directoryEntry);

        int slotFound = 0;
        for (int spot = 0; !slotFound && (spot < parentSize); spot++) {
            if (parent[spot].name[0] == '\0') {  // if an empty spot is found
                parent[spot] = newDir[0];  // set that location to the newDir
                strncpy(parent[spot].name, name, sizeof(parent[spot].name) - 1);
                parent[spot].name[sizeof(parent[spot].name) - 1] = '\0';
                slotFound = 1;
                // Write into disk
                LBAwrite(parent, (parent[0].size + MINBLOCKSIZE - 1) / MINBLOCKSIZE, parent[0].blockLocation);
            }
        }
        if (!slotFound) {
            printf("Error: Directory is full.\n");
            free(newDir);
            return NULL;
        }
    }

    // Write the new directory to disk
    LBAwrite(newDir, blocksNeeded, newDir[0].blockLocation);

    return newDir;
}
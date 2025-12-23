/**************************************************************
 * Class::  CSC-415-03 Fall 2024
 * Name::  Luis Espinosa, Christian Latorre, Katy O'Brien, John Bagwell, Phuong Nguyen
 * Student IDs::  920344019, 922615418, 921237158, 922052913
 * GitHub-Name::  sweartypalms, LAEV415, arrebolautumn, mekadozi
 * Group-Name::  BitDealers
 * Project:: Basic File System
 *
 * File:: pathParser.h
 *
 * Description::  This contains the path parsing functions
 *
 **************************************************************/

#include "mfs.h"
#include "directory.h"
#define BLOCKSIZE 512 // number of bytes printed before a blank line

int findInDir(directoryEntry *parent, char *name)
{
    if (parent == NULL || name == NULL)
    {
        printf("Error: parent or name is null in find_in_dir");
        return -2;
    }

    // how many number of entries we need to iterate from
    int num_entries = parent[0].size / sizeof(struct directoryEntry);

    // Iterate through all entries to find the DirectoryEntry with matching
    // name
    for (int i = 0; i < num_entries; i++)
    {
        // check if name exists and compare with char *name
        if (parent[i].name[0] != '\0' && strcmp(parent[i].name, name) == 0)
        {
            return i;
        }
    }
    return -1;
}

void freeDir(directoryEntry *dir)
{
    if (dir != NULL && dir != ROOTDIR && dir != CWD)
    {
        free(dir);
    }
}

directoryEntry *loadDir(directoryEntry *dir)
{
    if (dir == NULL || dir->isDirectory != 1)
    {
        printf("Error: Invalid directory entry.\n");
        return NULL;
    }

    int blocks_need = (dir->size + BLOCKSIZE - 1) / BLOCKSIZE;

    directoryEntry *new_dir = malloc(blocks_need * BLOCKSIZE);
    if (new_dir == NULL)
    {
        printf("Error: Memory allocation failed.\n");
        return NULL;
    }

    int blocksRead = LBAread(new_dir, blocks_need, dir->blockLocation);
    if (blocksRead != blocks_need)
    {
        printf("Error: Failed to read the expected number of blocks from disk.\n");
        free(new_dir);
        return NULL;
    }

    return new_dir;
}
// 0 success, -1 invalid
int parsePath(char *path, directoryEntry **return_parent, int *index, char **last_element_name) {

    if (path == NULL || strlen(path) == 0)
    {
        printf("Error: Provided path is NULL or empty.\n");
        return -1;
    }

    directoryEntry *start;

    if (path[0] == '/')
    {
        start = ROOTDIR; // ROOTDIR is a global with the root directory loaded into memory
        // printf("Using ROOTDIR as starting directory.\n");
    }
    else
    {
        start = CWD; // CWD is a global with the current working directory
       
    }

    directoryEntry *parent = start;

    char *token_one;
    char *token_two;
    char *save_ptr;

    token_one = strtok_r(path, "/", &save_ptr);
    if (token_one == NULL)
    {
      
        *return_parent = parent;
        *last_element_name = NULL;
        *index = 0; // Sentinel value or 0 for self
        return 0;
    }
    while (token_one != NULL)
    {
        token_two = strtok_r(NULL, "/", &save_ptr);

        // Go through each of the directories; return -1 if not found
        int idx = findInDir(parent, token_one);

        // If token_one is the last element in path
        if (token_two == NULL)
        {
            if (return_parent != NULL)
            {
                *return_parent = parent;
            }
            else
            {
                printf("Error: return_parent is NULL\n");
                return -1;
            }

            if (index != NULL)
            {
                *index = idx;
            }
            else
            {
                printf("Error: index is NULL\n");
                return -1;
            }

            if (last_element_name != NULL)
            {
                *last_element_name = token_one;
            }
            else
            {
                printf("Error: last_element_name is NULL\n");
                return -2;
            }

            return 0;
        }

        // If token_one is not found, or is not a directory
        if (idx == -1)
        {
            printf("Error: Token '%s' was not found in directory.\n", token_one);
            return -3;
        }

        if (parent[idx].isDirectory != 1)
        {
            printf("Error: '%s' is not a directory.\n", token_one);
            return -4;
        }

        // Load the next directory level
        printf("pathParser loading directory index: %d from parent name: %s\n", idx, parent->name);
        directoryEntry *new_parent = loadDir(&(parent[idx]));
        if (new_parent == NULL)
        {
            printf("Error: Failed to load directory '%s'.\n", token_one);
            return -5;
        }


        // freeDir(parent);  // Selectively free, will not free if root or cwd
        parent = new_parent;
        token_one = token_two; // Continue to next token in path

        // Normally, you would continue with the loop here, but the original function ends here.
        // Additional processing should be implemented as required.
        // Check if there are no more tokens
  
    }

    return 55;
}

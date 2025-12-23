/**************************************************************
 * Class::  CSC-415-03 Fall 2024
 * Name::  Luis Espinosa, Christian Latorre, Katy O'Brien, John Bagwell, Phuong Nguyen
 * Student IDs::  920344019, 922615418, 921237158, 922052913
 * GitHub-Name::  sweartypalms, LAEV415, arrebolautumn, mekadozi
 * Group-Name::  BitDealers
 * Project:: Basic File System
 *
 * File:: mfs.c
 *
 * Description::
 * 	This is the file system interface.
 *	This is the interface needed by the driver to interact with
 *	your filesystem.
 *
 **************************************************************/

#include <sys/types.h>
#include <unistd.h>
#include <time.h>

#include "b_io.h"

#include <dirent.h>
#include "directory.h"
#include "mfs.h"
#include "pathParser.h"
#include "vcb.h"

directoryEntry *ROOTDIR = NULL;
directoryEntry *CWD = NULL;

// char *currentPathname = '/';

char *fs_getcwd(char *pathName, size_t size)
{
    if (pathName == NULL || size == 0)
    {
        printf("Error: Invalid parameters\n");
        return NULL;
    }

    if (CWD == NULL)
    {
        printf("Error: Current working directory is not set\n");
        return NULL;
    }

    // If CWD is root directory
    if (CWD->blockLocation == ROOTDIR->blockLocation)
    {
        if (size < 2) // Need at least space for "/\0"
        {
            return NULL;
        }
        strncpy(pathName, "/", size);
        pathName[size - 1] = '\0';
        return pathName;
    }

    // Initialize variables
    directoryEntry *currentDir = CWD;
    char **dirNames = NULL;
    int dirCount = 0;
    size_t totalLength = 0;

    // Traverse up to the root directory
    while (currentDir->blockLocation != ROOTDIR->blockLocation)
    {
        // Load parent directory
        directoryEntry *parentDir = loadDir(&(currentDir[1]));
        if (parentDir == NULL)
        {
            printf("Error: Failed to load parent directory\n");
            // Free allocated memory
            for (int i = 0; i < dirCount; i++)
            {
                free(dirNames[i]);
            }
            free(dirNames);
            return NULL;
        }

        // Find current directory's entry in parent directory
        int numEntries = parentDir[0].size / sizeof(directoryEntry);
        int i;
        for (i = 0; i < numEntries; i++)
        {
            if (parentDir[i].blockLocation == currentDir[0].blockLocation &&
                parentDir[i].name[0] != '\0')
            {
                break;
            }
        }
        if (i == numEntries)
        {
            printf("Error: Could not find current directory in parent directory\n");
            // Free allocated memory
            for (int j = 0; j < dirCount; j++)
            {
                free(dirNames[j]);
            }
            free(dirNames);
            freeDir(parentDir);
            return NULL;
        }

        // Retrieve the directory name
        char *dirName = strdup(parentDir[i].name);
        if (dirName == NULL)
        {
            printf("Error: Memory allocation failed for directory name\n");
            // Free allocated memory
            for (int j = 0; j < dirCount; j++)
            {
                free(dirNames[j]);
            }
            free(dirNames);
            freeDir(parentDir);
            return NULL;
        }

        // Add to dirNames array
        char **temp = realloc(dirNames, sizeof(char *) * (dirCount + 1));
        if (temp == NULL)
        {
            printf("Error: Memory reallocation failed for dirNames\n");
            free(dirName);
            for (int j = 0; j < dirCount; j++)
            {
                free(dirNames[j]);
            }
            free(dirNames);
            freeDir(parentDir);
            return NULL;
        }
        dirNames = temp;
        dirNames[dirCount] = dirName;
        dirCount++;

        // Update total length
        totalLength += strlen(dirName) + 1; // +1 for '/'

        // Free current directory if it's not ROOTDIR or CWD
        if (currentDir != CWD)
        {
            freeDir(currentDir);
        }

        // Move up to parent directory
        currentDir = parentDir;
    }

    // Build the path
    if (totalLength + 1 > size) // +1 for '\0'
    {
        printf("Error: Buffer size %zu is too small for the constructed path of length %zu\n", size, totalLength + 1);
        // Free allocated memory
        for (int i = 0; i < dirCount; i++)
        {
            free(dirNames[i]);
        }
        free(dirNames);
        return NULL;
    }

    // Construct the path by concatenating directory names
    pathName[0] = '\0';
    strcat(pathName, "/");

    for (int i = dirCount - 1; i >= 0; i--)
    {
        strcat(pathName, dirNames[i]);
        if (i > 0)
        {
            strcat(pathName, "/");
        }
        free(dirNames[i]);
    }

    free(dirNames);

    // Ensure null-termination
    pathName[size - 1] = '\0';

    return pathName;
}

int fs_setcwd(char *pathname)
{ // linux chdir

    if (pathname == NULL)
    {
        printf("path is null");
        return -1;
    }

    directoryEntry *parent;
    int index = 0;
    char *newDirName;
    char pathCopy[PATH_MAX];
    strncpy(pathCopy, pathname, PATH_MAX - 1);
    pathCopy[PATH_MAX - 1] = '\0';
    int parseResult = parsePath(pathCopy, &parent, &index, &newDirName);

    if (parseResult == -1)
    {
        printf("error with path parsing\n");
        free(parent);
        return -1;
    }

    if (newDirName == NULL)
    {
        printf("newDirName is NULL");
        free(parent);
        return -1;
    }

    directoryEntry *buffer = &(parent[index]);

    if (buffer->isDirectory == 0)
    {
        printf("is not a directory");
        free(parent);
        free(buffer);
        return -1;
    }

    CWD = loadDir(buffer);

    if (CWD == NULL)
    {
        printf("CWD is NULL");
        free(parent);
        // free(buffer);
        return -1;
    }

    freeDir(parent);
    printf("Changed directory to %s\n", pathname);
    return 0;
}

int fs_mkdir(const char *pathname, mode_t mode, VCB *vcbptr)
{
    directoryEntry *parent;
    int index = 0;
    char *newDirName;
    char pathCopy[PATH_MAX];
    strncpy(pathCopy, pathname, PATH_MAX - 1);
    pathCopy[PATH_MAX - 1] = '\0';

    int parseResult = parsePath(pathCopy, &parent, &index, &newDirName);

    if (parseResult == -1)
    {
        printf("error with path parsing\n");
        return -1;
    }

    if (index != -1)
    {
        printf("directory already exists\n");
        return -2;
    }

    int numEntries = DEFAULT_DIRECTORY_SIZE;

    directoryEntry *newDir = createDirectory(numEntries, parent, newDirName, vcbptr);

    if (newDir == NULL)
    {
        printf("Error creating directory: %s\n", newDirName);
        return -1;
    }

    printf("Directory created successfully: %s\n", pathname);
    free(newDir);
    return 0;
}

// return 1 if directory, 0 otherwise
int fs_isDir(char *pathname)
{
    directoryEntry *parent = NULL;
    int index = 0;
    char *lastEleName = NULL;

    // Make a copy of pathname to avoid modifying the original string
    char *pathname_copy = strdup(pathname);
    if (pathname_copy == NULL)
    {
        printf("Error: Memory allocation failed\n");
        return -1;
    }

    int parseResult = parsePath(pathname_copy, &parent, &index, &lastEleName);
    free(pathname_copy); // Free the copied pathname

    if (parseResult == -1)
    {
        printf("Error with path parsing\n");
        return -1;
    }

    if (parent == NULL)
    {
        printf("Parent directory does not exist, therefore directory does not exist.\n");
        return -2;
    }

    // Check if the directory entry at the given index is a directory
    if (index < 0 || index >= (parent->size / sizeof(directoryEntry)))
    {
        printf("Error: Index %d is out of bounds. Valid range is 0 to %ld.\n", index, (parent->size / sizeof(directoryEntry)) - 1);
        return -3;
    }

    if (parent[index].isDirectory)
    {
        return 1; // It is a directory
    }
    else
    {
        return 0; // It is not a directory
    }
}

int fs_isFile(char *pathname)
{
    directoryEntry *parent = NULL;
    int index = 0;
    char *lastEleName = NULL;

    // Make a copy of pathname to avoid modifying the original string
    char *pathname_copy = strdup(pathname);
    if (pathname_copy == NULL)
    {
        printf("Error: Memory allocation failed\n");
        return -1;
    }

    int parseResult = parsePath(pathname_copy, &parent, &index, &lastEleName);
    free(pathname_copy); // Free the copied pathname

    if (parseResult == -1)
    {
        printf("Error with path parsing\n");
        return -1;
    }

    if (parent == NULL)
    {
        printf("Parent directory does not exist, therefore directory does not exist.\n");
        return -2;
    }

    // Check if the directory entry at the given index is a directory
    if (index < 0 || index >= (parent->size / sizeof(directoryEntry)))
    {
        printf("Path \"%s\" doesn't exist.\n", pathname);
        return -3;
    }

    if (parent[index].isDirectory)
    {
        return 0; // It is a file
    }
    else
    {
        return 1; // It is not a file
    }
    free(parent);
    free(lastEleName);
}

int fs_rmdir(const char *pathname, VCB *vcbptr)
{
    directoryEntry *parent;
    int index = 0;
    char *dirToRemoveName;
    char pathCopy[PATH_MAX];
    strncpy(pathCopy, pathname, PATH_MAX - 1);
    pathCopy[PATH_MAX - 1] = '\0';

    int parseResult = parsePath(pathCopy, &parent, &index, &dirToRemoveName);

    if (parseResult == -1)
    {
        printf("Error with path parsing\n");
        return -1;
    }

    if (index == -1)
    {
        printf("Directory does not exist\n");
        return -2;
    }

    directoryEntry *dirToRemove = &parent[index];

    if (!dirToRemove->isDirectory)
    {
        printf("Path is not a directory: %s\n", pathname);
        return -3;
    }

    // Load the directory contents from disk
    int blocksNeeded = (dirToRemove->size + MINBLOCKSIZE - 1) / MINBLOCKSIZE;
    directoryEntry *loadedDir = malloc(blocksNeeded * MINBLOCKSIZE);
    if (!loadedDir)
    {
        printf("Failed to allocate memory for directory contents\n");
        return -4;
    }

    LBAread(loadedDir, blocksNeeded, dirToRemove->blockLocation);

    // Check if the directory is empty (only "." and "..")
    for (int i = 2; i < dirToRemove->size / sizeof(directoryEntry); i++)
    {
        if (loadedDir[i].name[0] != '\0')
        {
            printf("Directory is not empty: %s\n", pathname);
            free(loadedDir);
            return -5;
        }
    }

    // Free the blocks occupied by the directory
    freeBlocks(loadedDir->blockLocation, blocksNeeded, vcbptr);

    // Remove the directory entry from the parent
    parent[index].name[0] = '\0';
    parent[index].isDirectory = 0;
    parent[index].size = 0;
    parent[index].blockLocation = -1;

    // Write the updated parent directory back to disk
    int parentBlocksNeeded = (parent[0].size + MINBLOCKSIZE - 1) / MINBLOCKSIZE;
    LBAwrite(parent, parentBlocksNeeded, parent[0].blockLocation);

    free(loadedDir);
    printf("Directory removed successfully: %s\n", pathname);
    return 0;
}

int fs_stat(const char *path, struct fs_stat *buf)
{

    if (path == NULL || buf == NULL)
    {
        printf("Path or buffer == NULL\n");
        return -1;
    }

    directoryEntry *parent = NULL;
    int index = 0;
    char *lastEleName = NULL;

    // Make a copy of pathname to avoid modifying the original string
    char *pathname_copy = strdup(path);
    if (pathname_copy == NULL)
    {
        printf("strdup error\n");
        return -1;
    }

    int parseResult = parsePath(pathname_copy, &parent, &index, &lastEleName);
    free(pathname_copy); // Free the copied pathname

    if (parseResult == -1)
    {
        printf("Error with path parsing\n");
        return -1;
    }

    if (parent == NULL)
    {
        printf("Parent directory does not exist, therefore directory does not exist.\n");
        return -2;
    }

    buf->st_size = parent[index].size;
    buf->st_blksize = MINBLOCKSIZE;
    buf->st_blocks = (buf->st_size + MINBLOCKSIZE - 1) / MINBLOCKSIZE;
    buf->st_createtime = parent[index].creationTime;
    buf->st_accesstime = parent[index].lastAccessed;
    buf->st_modtime = parent[index].lastModificationTime;
    buf->location = parent[index].location;
    buf->isDirectory = parent[index].isDirectory;
    strncpy(buf->name, parent[index].name, sizeof(parent[index].name));

    free(parent);
    free(lastEleName);

    return 0;
}

// removes a file
int fs_delete(char *filename)
{
    if (filename == NULL || strlen(filename) == 0)
    {
        printf("Error: Invalid filename\n");
        return -1;
    }

    directoryEntry *parent = NULL;
    int index = -1;
    char *lastEleName = NULL;

    // Copy filename to a mutable string because parse_path modifies it
    char *path_copy = strdup(filename);
    if (path_copy == NULL)
    {
        printf("Error: Memory allocation failed\n");
        return -1;
    }

    // Parse the path and retrieve the parent directory, index of the file, and its name
    int result = parsePath(path_copy, &parent, &index, &lastEleName);
    free(path_copy); // Free the copied path after use

    if (result == -1 || index == -1)
    {
        printf("Error: File not found\n");
        freeDir(parent);
        return -1;
    }

    directoryEntry entry = parent[index];

    // Check if the entry is a regular file
    if (entry.isDirectory == 0)
    {
        printf("Error: '%s' is not a file\n", lastEleName);
        freeDir(parent);
        return -1;
    }

    // Remove the directory entry by setting name[0] to '\0'
    memset(parent[index].name, 0, sizeof(parent[index].name));

    // Update the modification time of the parent directory
    parent[0].lastModificationTime = time(NULL);

    // Write the updated parent directory back to disk
    int blocksNeeded = (parent[0].size + MINBLOCKSIZE - 1) / MINBLOCKSIZE;
    int ret = LBAwrite(parent, blocksNeeded, parent[0].blockLocation);
    if (ret != blocksNeeded)
    {
        printf("Error: Failed to write parent directory to disk\n");
        freeDir(parent);
        return -1;
    }

    // Update the FAT to mark the blocks used by the file as free
    if (freeBlocks(entry.blockLocation, blocksNeeded, vcbptr) != 0)
    {
        printf("Error: Failed to free file blocks in FAT\n");
        freeDir(parent);
        return -1;
    }

    freeDir(parent);

    return 0; // pass
}

// Chloe's work

fdDir *fs_opendir(const char *pathname)
{
    if (pathname == NULL)
    {
        printf("Error: pathname is null\n");
        return NULL;
    }

    // Duplicate the pathname
    char *path_copy = strdup(pathname);
    if (path_copy == NULL)
    {
        printf("Error: strdup failed\n");
        return NULL;
    }

    directoryEntry *parent;
    int index;
    char *dirname;

    // Parse the path
    int parse_result = parsePath(path_copy, &parent, &index, &dirname);
    free(path_copy);

    if (parse_result != 0)
    {
        printf("Error: parsePath failed\n");
        freeDir(parent);
        return NULL;
    }

    directoryEntry *target_dir;

    // Check if opening root directory
    if (dirname == NULL)
    {
        target_dir = ROOTDIR;
    }
    else if (index >= 0)
    {
        // Check if it's a directory
        if (!S_ISDIR(parent[index].permissions))
        {
            printf("Error: '%s' is not a directory\n", dirname);
            freeDir(parent);
            return NULL;
        }

        // Load the directory
        target_dir = loadDir(&parent[index]);
        if (target_dir == NULL)
        {
            printf("Error: failed to load directory\n");
            freeDir(parent);
            return NULL;
        }
    }
    else
    {
        printf("Error: dir not found\n");
        freeDir(parent);
        return NULL;
    }

    // Create and initialize fdDir structure
    fdDir *dir = malloc(sizeof(fdDir));
    if (dir == NULL)
    {
        printf("Error: Failed to allocate fdDir\n");
        if (target_dir != ROOTDIR)
        {
            freeDir(target_dir);
        }
        freeDir(parent);
        return NULL;
    }

    // Create the diriteminfo struct
    struct fs_diriteminfo *di = malloc(sizeof(struct fs_diriteminfo));
    if (di == NULL)
    {
        printf("Error: failed to allocate fs_diriteminfo\n");
        free(dir);
        if (target_dir != ROOTDIR)
        {
            freeDir(target_dir);
        }
        freeDir(parent);
        return NULL;
    }

    // Set dirinfo variables
    di->d_reclen = sizeof(struct fs_diriteminfo);
    di->fileType = 0;
    di->d_name[0] = '\0';

    // Initialize fdDir
    dir->d_reclen = sizeof(fdDir);
    dir->dirEntryPosition = 0;
    dir->di = di;
    *(directoryEntry **)(&dir->directory) = target_dir;

    freeDir(parent);
    return dir;
}

struct fs_diriteminfo *fs_readdir(fdDir *dirPointer)
{
    if (dirPointer == NULL || dirPointer->di == NULL)
    {
        printf("Oops! Not a valid directory pointer! :(\n");
        return NULL;
    }

    // load the thingy we opened
    directoryEntry *dir = *(directoryEntry **)(&dirPointer->directory);
    if (dir == NULL)
    {
        printf("Uh oh, no directory loaded! :(\n");
        return NULL;
    }

    int numEntries = dir[0].size / sizeof(directoryEntry);

    // loop through the empty slots
    while (dirPointer->dirEntryPosition < numEntries &&
           dir[dirPointer->dirEntryPosition].name[0] == '\0')
    {
        dirPointer->dirEntryPosition++; // skip empty stuff
    }

    // end of the road, no more entries
    if (dirPointer->dirEntryPosition >= numEntries)
    {
        return NULL;
    }

    // grab the current directory thingy
    directoryEntry *entry = &dir[dirPointer->dirEntryPosition];

    // put it into the diriteminfo box
    dirPointer->di->d_reclen = sizeof(struct fs_diriteminfo);
    strncpy(dirPointer->di->d_name, entry->name, 255);
    dirPointer->di->d_name[255] = '\0';

    // decide if it's a folder or a file
    if (entry->isDirectory == 1)
    {
        dirPointer->di->fileType = 1;
    }
    else
    {
        dirPointer->di->fileType = 0;
    }

    // move to the next thingy
    dirPointer->dirEntryPosition++;

    return dirPointer->di;
}

/*
typedef struct
    {
    unsigned short  d_reclen;
    unsigned short	dirEntryPosition;
    directoryEntry *	directory;
    struct fs_diriteminfo * di;
    } fdDir;
 */

int fs_closedir(fdDir *dirp)
{
    if (dirp == NULL)
    {
        fprintf(stderr, "Directory is null, can't be closed \n");
        return 0;
    }
    free(dirp);
    return 1;
}

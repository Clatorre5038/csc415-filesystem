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
#ifndef PATHPARSER_H
#define PATHPARSER_H
#include "mfs.h"
#include "directory.h"

int parsePath(char *path, directoryEntry **returnParent, int *index, char **lastElementName);

int findInDir(directoryEntry *parent, char *name);

void freeDir(directoryEntry *dir);

directoryEntry *loadDir(directoryEntry *dir);

#endif
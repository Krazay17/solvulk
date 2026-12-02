#pragma once
#include "sol/types.h"

typedef struct SolResource
{
    void *data;
    long size;
    int isHeap;
} SolResource;

SolResource Sol_LoadResource(const char *prefix, const char *resourceName);
int Sol_ReadFile(const char *prefix, const char *filename, SolResource *outRes);
int Sol_DeleteFile(const char *prefix, const char *filename);
int Sol_WriteFile(const char *prefix, const char *filename, const void *buffer, const size_t size);
void Sol_Platform_LockCursor(bool lock);
void Sol_Platform_SetCursorpos(int x, int y);
void Sol_MessageBox(const char *text, const char *level);
void Sol_Quit();
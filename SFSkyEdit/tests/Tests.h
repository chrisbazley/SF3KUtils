/*
 * SFSkyEdit test: test suite definitions
 * Copyright (C) 2019 Christopher Bazley
 */

#ifndef Tests_h
#define Tests_h

void Sky_tests(void);
void EditorSelection_tests(void);
void SkySettings_tests(void);
void Delete_tests(void);
void BandEdit_tests(void);
void PlainInsert_tests(void);
void GradientInsert_tests(void);
void SkyInsert_tests(void);
void ArrayInsert_tests(void);
void Transfer_tests(void);
void App_tests(void);

#ifdef FORTIFY
#include "fortify.h"
#else
#define Fortify_SetAllocationLimit(x) ((void)(x))
#define Fortify_SetNumAllocationsLimit(x) ((void)(x))
#define Fortify_EnterScope()
#define Fortify_LeaveScope()
#define Fortify_OutputStatistics()
#define Fortify_CheckAllMemory()
#define Fortify_GetCurrentAllocation() (1)
#define Fortify_SetOutputFunc(x)
#endif

#endif /* Tests_h */

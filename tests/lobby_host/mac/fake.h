/* Just enough of the Macintosh Toolbox for the ParlorNet rulebook's lobby and tunnel to compile and run on the
   machine that tests them. Drawing does nothing and memory comes from malloc. */
#ifndef FAKE_H
#define FAKE_H

#include <stdlib.h>
#include <string.h>

typedef unsigned char Boolean;
typedef unsigned char *StringPtr;
typedef const unsigned char *ConstStringPtr;
typedef unsigned char Str255[256];
typedef char *Ptr;
typedef char **Handle;
typedef short OSErr;
typedef unsigned char OSType4[4];
typedef struct { short v, h; } Point;
typedef struct { short top, left, bottom, right; } Rect;
typedef struct GrafPort { int dummy; } GrafPort, *GrafPtr, *WindowPtr, *DialogPtr;
typedef struct { short what; long message; unsigned long when; Point where; short modifiers; } EventRecord;
typedef struct MenuInfo { int dummy; } MenuInfo, **MenuHandle;
typedef long Size;
typedef struct { unsigned char pat[8]; } Pattern;
typedef Str255 *StringHandle;
typedef long Fixed;

#define true 1
#define false 0
#define pascal
#define noErr 0
#define fnfErr (-43)
#define resNotFound (-192)
#define userItem 0
#define itemDisable 128
#define dBoxProc 2
#define kOSTrapType 0
#define kToolboxTrapType 1
#define RETRO68_RELOCATE() ((void)0)
#define Retro68FreeGlobals() ((void)0)

#define STUB(type, name) static inline type name
STUB(void, SetPort)(void *p) { (void)p; }
STUB(void, GetPort)(GrafPtr *p) { static GrafPort port; *p = &port; }
STUB(void, InvertRoundRect)(const Rect *r, short a, short b) { (void)r; (void)a; (void)b; }
STUB(Boolean, StillDown)(void) { return false; }
extern Point gHostMouse;
STUB(void, GetMouse)(Point *p) { *p = gHostMouse; }
STUB(Boolean, PtInRect)(Point p, const Rect *r) { return p.h >= r->left && p.h < r->right && p.v >= r->top && p.v < r->bottom; }
unsigned long TickCount(void);
STUB(void, SystemTask)(void) {}
STUB(void, SysBeep)(short n) { (void)n; }
STUB(Ptr, NewPtr)(long n) { return calloc(1, n ? n : 1); }
STUB(void, DisposePtr)(Ptr p) { free(p); }
STUB(void *, FrontWindow)(void) { return 0; }
STUB(void *, NGetTrapAddress)(short a, short b) { (void)a; (void)b; return 0; }
STUB(Ptr, NewPtrClear)(long n) { return calloc(1, n ? n : 1); }
STUB(void, SetHandleSize)(Handle h, long n) { (void)h; (void)n; }

/* the drawing and dialog calls: names only, found by compiling lobby.c */
#include "fake_calls.h"

#endif

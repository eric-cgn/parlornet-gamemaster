/* The Toolbox calls of the lobby that draw, build menus and run dialogs, for the machine that tests it: they do
   nothing, except the few that give the lobby a size or a number to work with. */
#include <time.h>
#include "fake.h"

Point gHostMouse;

#define NOTHING(name) long name() { return 0; }
NOTHING(AppendMenu) NOTHING(CheckItem) NOTHING(DeleteMenu) NOTHING(DisableItem) NOTHING(DisposeDialog)
NOTHING(DisposeMenu) NOTHING(DrawText) NOTHING(EraseRect) NOTHING(EraseRoundRect) NOTHING(FrameRect)
NOTHING(FrameRoundRect) NOTHING(GetDialogItem) NOTHING(GetDialogItemText) NOTHING(HLock) NOTHING(HUnlock)
NOTHING(InsertMenu) NOTHING(InvertRect) NOTHING(LineTo) NOTHING(LocalToGlobal) NOTHING(ModalDialog)
NOTHING(MoveTo) NOTHING(PenNormal) NOTHING(PenPat)
NOTHING(PenSize) NOTHING(PopUpMenuSelect) NOTHING(SelectDialogItemText) NOTHING(SetDialogItem)
NOTHING(SetMenuItemText) NOTHING(TextFace) NOTHING(TextFont) NOTHING(TextSize)

long CharWidth(short c)
{
	(void)c;
	return 6;
}

long TextWidth(const void *text, short first, short count)
{
	(void)text;
	(void)first;
	return count * 6;
}

void SetRect(Rect *r, short left, short top, short right, short bottom)
{
	r->left = left;
	r->top = top;
	r->right = right;
	r->bottom = bottom;
}

void InsetRect(Rect *r, short h, short v)
{
	r->left += h;
	r->right -= h;
	r->top += v;
	r->bottom -= v;
}

short HiWord(long x)
{
	return (short)(x >> 16);
}

short LoWord(long x)
{
	return (short)x;
}

Handle NewHandleClear(long n)
{
	Handle h = malloc(sizeof(Ptr));

	*h = calloc(1, n);
	return h;
}

DialogPtr NewDialog(void *a, const Rect *r, ConstStringPtr t, Boolean v, short p, WindowPtr b, Boolean g, long c,
	Handle items)
{
	return NULL;
}

MenuHandle NewMenu(short id, ConstStringPtr title)
{
	return NULL;
}

/* sixtieths of a second, from the clock */
unsigned long TickCount(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (unsigned long)(ts.tv_sec * 60 + ts.tv_nsec / 16666667);
}

enum { normal = 0, bold = 1 };
Handle NewHandleClear(long n);
DialogPtr NewDialog(void *a, const Rect *r, ConstStringPtr t, Boolean v, short p, WindowPtr b, Boolean g, long c, Handle items);
MenuHandle NewMenu(short id, ConstStringPtr title);

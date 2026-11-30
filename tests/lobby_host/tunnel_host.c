/* The rulebook's tunnel.c, compiled for the machine that tests it, with the few things that only a Mac has taken
   out, and the entry points the test driver uses in place of GameMaster. */
#define HOST_TEST
#include "fake.h"
/* a Mac's long is four bytes: tunnel.c reads GameMaster's records as the Mac lays them out */
#define long int
#include "../../rulebooks/parlornet/src/tunnel.c"
#undef long

static GMConn *HostConn(short n)
{
	return gSlots[n - 1].gm;
}

/* GameMaster placing a call (Game > Connect): the hook sends GMO. Returns the connection's number, or 0. */
short HostCall(const char *who)
{
	GMConn *c;
	Boolean ok;
	unsigned char name[256];

	gArmed = true;
	strcpy(gArmedWho, who);
	if (HPlaceCall(NULL, &c, &ok, name) != noErr || !ok)
		return 0;
	return (short)(SlotOf(c) - gSlots) + 1;
}

/* GameMaster opening the game connection that follows call k (GMS). Returns its number, or 0. */
short HostGame(short k)
{
	unsigned char addr[10];
	unsigned int port = 0x504E0000u + k;       /* tunnel.c reads the 32 bits as the machine holds them */
	GMConn *c;

	memset(addr, 0, sizeof addr);
	addr[0] = kKindTCP;
	memcpy(addr + 6, &port, 4);
	if (HOpenActive(&c, (Ptr)addr, NULL) != noErr)
		return 0;
	return (short)(SlotOf(c) - gSlots) + 1;
}

/* Bytes GameMaster sends on connection n (GMD lines). */
short HostSend(short n, const char *data, long len)
{
	return HSendData(HostConn(n), (Ptr)data, len);
}

/* The bytes the parlor sent on connection n so far, taken out; the count, and whether it has closed. */
long HostTake(short n, char *out, long max, Boolean *acked, Boolean *eof)
{
	Slot *s = &gSlots[n - 1];
	long k = s->len < max ? s->len : max;

	*acked = s->acked;
	*eof = s->eof;
	memcpy(out, s->buf, k);
	memmove(s->buf, s->buf + k, s->len - k);
	s->len -= k;
	return k;
}

void HostClose(short n)
{
	GMConn *c = HostConn(n);

	HClose(&c);
}

Ptr A5(void)
{
	static char a5[0x2000];

	return a5 + 0x1000;
}

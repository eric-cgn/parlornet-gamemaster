/* tcp.h on the machine that tests the rulebook: one plain socket, read without waiting. */
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include "../../rulebooks/parlornet/src/tcp.h"

static int gSock = -1;

OSErr TcpResolve(const unsigned char *host, unsigned long *addr)
{
	char name[64];

	memcpy(name, host + 1, host[0]);
	name[host[0]] = 0;
	*addr = inet_addr(name);
	return *addr == INADDR_NONE ? -1 : 0;
}

OSErr TcpOpen(unsigned long addr, unsigned short port)
{
	struct sockaddr_in a;

	gSock = socket(AF_INET, SOCK_STREAM, 0);
	memset(&a, 0, sizeof a);
	a.sin_family = AF_INET;
	a.sin_addr.s_addr = addr;
	a.sin_port = htons(port);
	if (connect(gSock, (struct sockaddr *)&a, sizeof a) != 0) {
		close(gSock);
		gSock = -1;
		return -2;
	}
	fcntl(gSock, F_SETFL, O_NONBLOCK);
	return 0;
}

OSErr TcpSend(const void *data, unsigned short len)
{
	if (getenv("LOBBY_TRACE"))
		fprintf(stderr, "tx %.*s", len, (const char *)data);
	return gSock >= 0 && write(gSock, data, len) == len ? 0 : -3;
}

long TcpRecv(void *buf, unsigned short max)
{
	long n;

	if (gSock < 0)
		return -1;
	n = read(gSock, buf, max);
	if (n == 0)
		return -1;
	if (n > 0 && getenv("LOBBY_TRACE"))
		fprintf(stderr, "rx %.*s", (int)n, (const char *)buf);
	return n < 0 ? 0 : n;
}

void TcpClose(void)
{
	if (gSock >= 0)
		close(gSock);
	gSock = -1;
}

Boolean TcpIsOpen(void)
{
	return gSock >= 0;
}

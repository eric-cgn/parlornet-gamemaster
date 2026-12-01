/*
 * The ParlorNet rulebook's lobby, compiled for the machine that tests it and driven from standard input. The
 * Toolbox is a set of stubs (mac/), the connection is a plain socket (tcp_host.c), and lobby.c is included as it
 * is, so that the test can read what the lobby holds. Each command is one line and answers with lines that end
 * with "ok".
 *
 *   open                  the rulebook's window opens
 *   server HOST PORT      the Server and Port fields
 *   name NAME             the name field
 *   signin                the Sign in button
 *   answer TEXT           typed into the answer field, then OK
 *   key CODE              a key, as its number
 *   pump MS               what the parlor sent is read for this many milliseconds
 *   who | invitations    the lobby asks the parlor (pump to read the answer)
 *   tab new|mine|all      a tab is opened (Your games and All games ask the parlor for the tables)
 *   decline               the Decline button of the first invitation
 *   signout               the Sign out button
 *   call WHO              GameMaster places a call (GMO), answered with its connection number
 *   game K                GameMaster opens the game connection after call K (GMS)
 *   send N HEX            GameMaster sends bytes on connection N (GMD)
 *   take N                the bytes that came for connection N
 *   close N               GameMaster closes connection N (GMX)
 *   show                  what the lobby holds
 */
#include "../../rulebooks/parlornet/src/lobby.c"

#include <stdio.h>
#include <unistd.h>

short HostCall(const char *who);
short HostGame(short k);
short HostSend(short n, const char *data, long len);
long HostTake(short n, char *out, long max, Boolean *acked, Boolean *eof);
void HostClose(short n);

static void PumpFor(long ms)
{
	while (ms > 0) {
		Pump();
		usleep(5000);
		ms -= 5;
	}
}

static void Press(short button)
{
	Point pt;
	Rect r = gButtonRect[button];

	pt.v = (r.top + r.bottom) / 2;
	pt.h = (r.left + r.right) / 2;
	gHostMouse = pt;
	Click(pt);
}

static void Show(void)
{
	short i, k;
	static const char *kinds[] = { "mine", "wait", "play" };

	printf("state %d me=%s server=%s auth=%s\n", gState, gMe, gServer, gAuth);
	if (gState == sAsking)
		printf("asking field=%s label=%s secret=%d max=%d\n", gAskField, gAskLabel, gAskSecret,
			gFields[fAnswer].max);
	for (i = 0; i < kNotes; i++)
		if (gNotes[i][0])
			printf("note %s\n", gNotes[i]);
	for (i = 0; i < gInviteN; i++)
		printf("invite table=%s from=%s game=%s\n", gInvites[i].table, gInvites[i].from,
			gGames[gInvites[i].game].name);
	for (i = 0; i < gWhoN; i++)
		printf("who %s\n", gWho[i]);
	for (k = 0; k < kKinds; k++)
		for (i = 0; i < gRowN[k]; i++)
			printf("row %s table=%s game=%s seat=%d turn=%d a=%s b=%s\n", kinds[k], gRows[k][i].table,
				gGames[gRows[k][i].game].name, gRows[k][i].seat, gRows[k][i].turn, gRows[k][i].a,
				gRows[k][i].b);
}

int main(void)
{
	static char cmd[8192];
	char *arg;
	GameEvent ev;
	short i;

	setvbuf(stdout, NULL, _IOLBF, 0);
	memset(&ev, 0, sizeof ev);
	ev.event = ge_InitRuleBook;
	RULES(&ev);
	while (fgets(cmd, sizeof cmd, stdin)) {
		cmd[strcspn(cmd, "\r\n")] = 0;
		arg = strchr(cmd, ' ');
		if (arg)
			*arg++ = 0;
		else
			arg = cmd + strlen(cmd);
		if (!strcmp(cmd, "open")) {
			ev.event = ge_NewGame;
			ev.game = (Handle)calloc(1, sizeof(char *));
			*ev.game = calloc(1, 16);
			RULES(&ev);
		} else if (!strcmp(cmd, "server")) {
			char *port = strchr(arg, ' ');

			*port++ = 0;
			strcpy(gFields[fHost].text, arg);
			strcpy(gFields[fPort].text, port);
		} else if (!strcmp(cmd, "name")) {
			strcpy(gFields[fName].text, arg);
		} else if (!strcmp(cmd, "signin")) {
			Key('\r');
		} else if (!strcmp(cmd, "answer")) {
			for (i = 0; arg[i]; i++)
				Key((unsigned char)arg[i]);
			Key('\r');
		} else if (!strcmp(cmd, "key")) {
			Key(atoi(arg));
		} else if (!strcmp(cmd, "pump")) {
			PumpFor(atoi(arg));
		} else if (!strcmp(cmd, "who")) {
			Ask('W', "WHO");
		} else if (!strcmp(cmd, "invitations")) {
			Ask('I', "INVITATIONS");
		} else if (!strcmp(cmd, "tab")) {
			OpenTab(!strcmp(arg, "new") ? tNew : !strcmp(arg, "mine") ? tMine : tAll);
		} else if (!strcmp(cmd, "decline")) {
			Press(bDecline);
			PumpFor(300);
		} else if (!strcmp(cmd, "signout")) {
			Press(bSignOut);
		} else if (!strcmp(cmd, "call")) {
			printf("call %d\n", HostCall(arg));
		} else if (!strcmp(cmd, "game")) {
			printf("game %d\n", HostGame(atoi(arg)));
		} else if (!strcmp(cmd, "send")) {
			char *hex = strchr(arg, ' '), data[4096];
			short n = atoi(arg), len = 0;

			*hex++ = 0;
			for (; hex[0] && hex[1]; hex += 2) {
				char two[3] = { hex[0], hex[1], 0 };

				data[len++] = (char)strtol(two, NULL, 16);
			}
			printf("sent %d\n", HostSend(n, data, len));
		} else if (!strcmp(cmd, "take")) {
			char data[1024];
			Boolean acked, eof;
			long n = HostTake(atoi(arg), data, sizeof data, &acked, &eof);

			printf("data acked=%d eof=%d ", acked, eof);
			for (i = 0; i < n; i++)
				printf("%02x", (unsigned char)data[i]);
			printf("\n");
		} else if (!strcmp(cmd, "close")) {
			HostClose(atoi(arg));
		} else if (!strcmp(cmd, "show")) {
			Show();
		} else if (!strcmp(cmd, "quit")) {
			break;
		} else {
			printf("unknown command %s\n", cmd);
		}
		printf("ok\n");
	}
	return 0;
}

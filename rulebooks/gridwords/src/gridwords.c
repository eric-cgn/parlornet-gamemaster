/*
 * Grid Words for GameMaster: ParlorNet's gridwords/1, any of its rulesets, for
 * two players (docs/types/gridwords-1.md in the ParlorNet repository).
 *
 * The game has a 15 by 15 board, a rack of seven tiles each, and a bag the
 * parlor keeps. The parlor deals, checks every word against its word list and
 * keeps the score, so this rulebook plays only on a parlor. The table's ruleset
 * sets the board's bonus squares and the letters' points, and the parlor sends
 * both. The rulebook draws the board, the rack and the scores the parlor sends,
 * and builds a play by clicks or typing.
 *
 * Moves are the parlor's own: PLAY x y H|V letters (the whole main word from x y,
 * across or down, the letters already on the board written out and _ before a
 * blank's letter), EXCH letters, PASS. Besides the messages of rb.h the parlor
 * sends K and the rack (_ a blank, - none), S and the two scores, and B and the
 * tiles left in the bag. A whole position (rb.h) is BD and the 225 squares row
 * by row (. empty, a letter, a blank's letter in lower case), K, S, B, and LP
 * x y H|V length for the last play.
 *
 * The parlor sends the table's board and points when the game starts, and again
 * before every whole position: SQ and the 225 squares row by row (. plain, d and
 * t double and triple letter, D and T double and triple word), and LV and the
 * points of A to Z, 26 numbers from 0 to 10. Until they come the board has no
 * bonus squares and the tiles have no numbers.
 */
#include <Quickdraw.h>
#include <Sound.h>
#include <Events.h>
#include <string.h>

#include "rb.h"

/*
 * The look of the board is chosen when the rulebook is built, with cmake -DGW_LOOK=A, B or C (C when none is
 * given):
 *   A  a black board with white tiles: the grid, the bonus labels and the start mark are white on black
 *   B  a white board with black tiles: the letters and points are white on black
 *   C  a white board with white tiles
 * Whatever the look, a tile on the square a play starts from covers the start mark and hides it.
 */
#if defined(GW_LOOK_A)
enum { kDarkBoard = 1, kDarkTiles = 0 };
#elif defined(GW_LOOK_B)
enum { kDarkBoard = 0, kDarkTiles = 1 };
#else
enum { kDarkBoard = 0, kDarkTiles = 0 };
#endif

enum { kN = 15, kSq = 15, kLeft = 6, kTop = 6, kTile = 22, kRackX = 246, kRackY = 152 };
enum { mBuild, mExchange };
enum { bPlay, bClear, bExchange, bPass, kButtons };

const short gPlayW = 432, gPlayH = 236;
const OSType gMagic = 'PNgw';
const short gFormat = 2;
const Boolean gDraws = false;
const Boolean gParlorOnly = true;

typedef struct {
	RBHead h;
	char board[kN * kN];        /* 1024: 0 empty, 'A'-'Z' a tile, 'a'-'z' a blank standing for that letter */
	char rack[8];               /* 1249: the rack the parlor sent, _ a blank */
	unsigned char dealt;        /* 1257: the parlor has sent a rack */
	unsigned char mode;         /* 1258: building a play, or marking tiles to exchange */
	short score[2];             /* 1260 */
	short bag;
	short start;                /* the square a play starts from, or -1 */
	unsigned char across;       /* the direction of the play */
	unsigned char placedN;
	short placedSq[7];          /* the play being built: its squares, */
	unsigned char placedSlot[7];    /* the rack's tiles on them, */
	char placedAs[7];           /* and the letters they stand for (a blank's chosen letter) */
	unsigned char marked;       /* exchange: a bit for each rack tile */
	unsigned char waitBlank;    /* a blank was clicked: the next letter typed is its letter */
	short lastSq, lastLen;      /* the last word played, to mark it */
	unsigned char lastAcross;
	unsigned char pad;
	char squares[kN * kN];      /* 1306: the table's board from SQ (. d t D T), or all 0 until SQ comes */
	unsigned char values[26];   /* 1531: the points of A to Z, from LV */
	unsigned char valued;       /* 1557: LV has come */
} Grid;

static const Pattern kTL = { { 0x88, 0x22, 0x88, 0x22, 0x88, 0x22, 0x88, 0x22 } };
static const Pattern kWhite = { { 0, 0, 0, 0, 0, 0, 0, 0 } };

static Rect gButtonRect[kButtons];
static short gButtonLook[kButtons];

long GameSize(void)
{
	return sizeof(Grid);
}

const char *GameSeat(short seat)
{
	return seat ? "Player 2" : "Player 1";
}

/* ---- the board ----------------------------------------------------------------------------------- */

static char Upper(char c)
{
	return c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c;
}

/* the letter on a square, with the play being built: 0 for none */
static char On(Grid *g, short sq)
{
	short i;

	if (g->board[sq])
		return g->board[sq];
	for (i = 0; i < g->placedN; i++)
		if (g->placedSq[i] == sq)
			return g->rack[g->placedSlot[i]] == '_' ? g->placedAs[i] - 'A' + 'a' : g->placedAs[i];
	return 0;
}

void GameInit(RBHead *h)
{
	Grid *g = (Grid *)h;

	memset(g->board, 0, sizeof g->board);
	g->rack[0] = 0;
	g->start = g->lastSq = -1;
	g->across = 1;
	h->turn = 0;
}

void GameClear(RBHead *h)
{
	Grid *g = (Grid *)h;

	g->placedN = 0;
	g->marked = 0;
	g->mode = mBuild;
	g->waitBlank = 0;
}

static short Num(const char **p)
{
	short v = 0;

	while (**p == ' ')
		(*p)++;
	if (**p < '0' || **p > '9')
		return -1;
	while (**p >= '0' && **p <= '9')
		v = v * 10 + *(*p)++ - '0';
	return v;
}

/* PLAY x y H|V letters (_ before a blank's letter, or a blank's letter in lower case), EXCH ..., PASS */
Boolean GameApply(RBHead *h, short seat, const char *move, char *why)
{
	Grid *g = (Grid *)h;
	const char *p = move + 5;
	short x, y, dx, sq, i;
	char d, word[16], c;
	Boolean blank;
	short n = 0;

	if (h->over) {
		strcpy(why, "the game is over");
		return false;
	}
	if (seat != h->turn) {
		strcpy(why, "it is not that player's turn");
		return false;
	}
	if (strncmp(move, "PASS", 4) == 0 || strncmp(move, "EXCH", 4) == 0) {
		h->turn = 1 - seat;
		return true;
	}
	if (strncmp(move, "PLAY ", 5) != 0 || (x = Num(&p)) < 1 || x > kN || (y = Num(&p)) < 1 || y > kN) {
		strcpy(why, "that is not a move in this game");
		return false;
	}
	while (*p == ' ')
		p++;
	d = Upper(*p++);
	if ((d != 'H' && d != 'V') || *p++ != ' ') {
		strcpy(why, "a word goes across or down");
		return false;
	}
	dx = d == 'H' ? 1 : kN;
	sq = (y - 1) * kN + x - 1;
	while (*p && n < kN) {
		blank = false;
		if (*p == '_') {
			blank = true;
			p++;
		}
		c = *p++;
		if (c >= 'a' && c <= 'z') {
			blank = true;
			c = Upper(c);
		}
		if (c < 'A' || c > 'Z' || (d == 'H' ? (x - 1 + n >= kN) : (y - 1 + n >= kN))) {
			strcpy(why, "the word does not fit");
			return false;
		}
		word[n++] = blank ? c - 'A' + 'a' : c;
	}
	for (i = 0; i < n; i++) {
		char on = g->board[sq + i * dx];
		if (on && Upper(on) != Upper(word[i])) {
			strcpy(why, "the word does not match the board");
			return false;
		}
	}
	for (i = 0; i < n; i++)
		if (!g->board[sq + i * dx]) {
			g->board[sq + i * dx] = word[i];
			if (seat == h->local && g->dealt) {         /* the tile leaves the rack until the parlor's K */
				char *r = strchr(g->rack, word[i] >= 'a' ? '_' : word[i]);
				if (r)
					memmove(r, r + 1, strlen(r));
			}
		}
	g->lastSq = sq;
	g->lastLen = n;
	g->lastAcross = d == 'H';
	g->placedN = 0;
	g->start = -1;
	h->turn = 1 - seat;
	return true;
}

static Boolean PositionLine(Grid *g, const char *m);

Boolean GameMessage(RBHead *h, const char *m)
{
	Grid *g = (Grid *)h;
	const char *p = m + 2;

	if (m[0] == 'K' && m[1] == ' ') {
		strncpy(g->rack, strcmp(p, "-") == 0 ? "" : p, 7);
		g->rack[7] = 0;
		g->dealt = 1;
		GameClear(h);
		return true;
	}
	if (m[0] == 'S' && m[1] == ' ') {
		g->score[0] = Num(&p);
		g->score[1] = Num(&p);
		return true;
	}
	if (m[0] == 'B' && m[1] == ' ') {
		g->bag = Num(&p);
		return true;
	}
	if (m[0] == 'S' && m[1] == 'Q' && m[2] == ' ') {
		p = m + 3;
		if (strlen(p) != kN * kN || strspn(p, ".dtDT") != kN * kN)
			return true;                /* not 225 squares: the board stays as it was */
		memcpy(g->squares, p, kN * kN);
		return true;
	}
	if (m[0] == 'L' && m[1] == 'V' && m[2] == ' ') {
		unsigned char v[26];
		short i, n;
		p = m + 3;
		for (i = 0; i < 26; i++) {      /* a bad line leaves the points as they were */
			if (i > 0 && *p++ != ' ')
				return true;
			if (*p < '0' || *p > '9')
				return true;
			n = *p++ - '0';
			if (*p >= '0' && *p <= '9')
				n = n * 10 + *p++ - '0';
			if (n > 10 || (*p >= '0' && *p <= '9'))
				return true;
			v[i] = n;
		}
		if (*p)
			return true;
		memcpy(g->values, v, 26);
		g->valued = 1;
		return true;
	}
	return PositionLine(g, m);
}

void GamePosition(RBHead *h)
{
	Grid *g = (Grid *)h;

	g->start = g->lastSq = -1;
	g->across = 1;
}

/* BD and the board, LP and the last play: a whole position's own lines */
static Boolean PositionLine(Grid *g, const char *m)
{
	const char *p = m + 3;
	short i, x, y, n;
	char c;

	if (m[0] == 'B' && m[1] == 'D' && m[2] == ' ') {
		for (i = 0; i < kN * kN; i++)
			if (p[i] != '.' && !(p[i] >= 'A' && p[i] <= 'Z') && !(p[i] >= 'a' && p[i] <= 'z'))
				return true;            /* not 225 squares: the board stays */
		for (i = 0; i < kN * kN; i++)
			g->board[i] = p[i] == '.' ? 0 : p[i];
		return true;
	}
	if (m[0] == 'L' && m[1] == 'P' && m[2] == ' ') {
		x = Num(&p);
		y = Num(&p);
		while (*p == ' ')
			p++;
		c = *p++;
		n = Num(&p);
		if (x >= 1 && x <= kN && y >= 1 && y <= kN && (c == 'H' || c == 'V') && n >= 1
			&& (c == 'H' ? x : y) - 1 + n <= kN) {
			g->lastSq = (y - 1) * kN + x - 1;
			g->lastLen = n;
			g->lastAcross = c == 'H';
		}
		return true;
	}
	return false;
}

void GameWin(RBHead *h, short seat, const char *how, char *out)
{
	const char *p = how;

	strcpy(out, GameSeat(seat));
	strcat(out, " wins. The scores are ");
	while (*p && *p != '/')
		p++;
	strncat(out, how, p - how);
	if (*p) {
		strcat(out, " and ");
		strcat(out, p + 1);
	}
	strcat(out, ".");
}

/* ---- drawing ------------------------------------------------------------------------------------- */

static void SquareRect(short sq, Rect *r)
{
	SetRect(r, kLeft + (sq % kN) * kSq, kTop + (sq / kN) * kSq, kLeft + (sq % kN + 1) * kSq + 1,
		kTop + (sq / kN + 1) * kSq + 1);
}

static void Letter(const Rect *r, char c, Boolean big)
{
	char t[2];

	t[0] = Upper(c);
	t[1] = 0;
	if (big)
		RBChrome();
	TextFace(c >= 'a' && c <= 'z' ? 0 : bold);
	MoveTo((r->left + r->right - TextWidth(t, 0, 1)) / 2, (r->top + r->bottom) / 2 + (big ? 5 : 4));
	RBText(t);
	RBBody();
}

static void DrawButton(short i, const char *label, short x, short y, short look)
{
	SetRect(&gButtonRect[i], x, y, x + 84, y + 18);
	gButtonLook[i] = look;
	if (!label) {
		gButtonRect[i].right = gButtonRect[i].left;
		return;
	}
	RBButton(&gButtonRect[i], label, look);
}

static Boolean Used(Grid *g, short slot)
{
	short i;

	for (i = 0; i < g->placedN; i++)
		if (g->placedSlot[i] == slot)
			return true;
	return false;
}

/* the mark on the square a play starts from: a triangle pointing the way the word goes. It is drawn only on an
   empty square, so no tile ever has it under it. */
static void StartMark(Grid *g, const Rect *r)
{
	PolyHandle tri = OpenPoly();
	short x = r->left, y = r->top;

	if (g->across) {
		MoveTo(x + 4, y + 3);
		LineTo(x + 12, y + 7);
		LineTo(x + 4, y + 11);
	} else {
		MoveTo(x + 3, y + 4);
		LineTo(x + 11, y + 4);
		LineTo(x + 7, y + 12);
	}
	ClosePoly();
	InvertPoly(tri);
	KillPoly(tri);
}

/* a pen for the board's lines: black, or white on a black board */
static void BoardPen(void)
{
	PenNormal();
	if (kDarkBoard)
		PenPat(&kWhite);
}

void GameDraw(RBHead *h)
{
	Grid *g = (Grid *)h;
	short sq, i, n = strlen(g->rack);
	Rect r, panel;
	char c, extra[64], t[8];
	Boolean mine = h->connected && h->turn == h->local && !h->over;
	Boolean pending, showStart = g->start >= 0 && mine && g->mode == mBuild && !g->placedN;     /* the start mark shows */

	if (kDarkBoard) {
		SetRect(&r, kLeft, kTop, kLeft + kN * kSq + 1, kTop + kN * kSq + 1);
		PaintRect(&r);
	}
	for (sq = 0; sq < kN * kN; sq++) {
		SquareRect(sq, &r);
		c = On(g, sq);
		if (c) {
			EraseRect(&r);              /* a tile hides whatever is on its square */
			FrameRect(&r);
			Letter(&r, c, false);
			pending = !g->board[sq];
			if (pending && kDarkBoard) {            /* a tile of the play being built: a second outline */
				Rect q = r;
				InsetRect(&q, 1, 1);
				FrameRect(&q);
			} else if (kDarkTiles != pending)
				InvertRect(&r);         /* a dark tile, or a tile of the play being built, which is the other way */
		} else {
			char k = g->squares[sq];
			BoardPen();
			FrameRect(&r);
			if (k && k != '.') {        /* the bonus in words: 3W, 2W, 3L, 2L */
				char t[3];
				t[0] = k == 'T' || k == 't' ? '3' : '2';
				t[1] = k == 'T' || k == 'D' ? 'W' : 'L';
				t[2] = 0;
				if (kDarkBoard)
					TextMode(srcBic);
				MoveTo((r.left + r.right - TextWidth(t, 0, 2)) / 2, r.bottom - 4);
				RBText(t);
				TextMode(srcOr);
			}
			PenNormal();
			if (showStart && sq == g->start)       /* where the play starts, and its direction */
				StartMark(g, &r);
		}
	}
	if (g->lastSq >= 0 && !g->placedN) {
		Rect a, b;
		SquareRect(g->lastSq, &a);
		SquareRect(g->lastSq + (g->lastLen - 1) * (g->lastAcross ? 1 : kN), &b);
		UnionRect(&a, &b, &r);
		InsetRect(&r, -1, -1);
		BoardPen();
		FrameRect(&r);
		PenNormal();
	}
	/* the panel, the rack and the buttons */
	SetRect(&panel, kRackX, kTop, gPlayW - 6, kRackY - 8);
	strcpy(extra, "Scores: ");
	RBNum(extra, g->score[0]);
	strcat(extra, " and ");
	RBNum(extra, g->score[1]);
	strcat(extra, ". Bag ");
	RBNum(extra, g->bag);
	strcat(extra, ".");
	RBDrawPanel(h, &panel, "Grid Words", extra, 0);
	for (i = 0; i < 7; i++) {
		SetRect(&r, kRackX + i * (kTile + 4), kRackY, kRackX + i * (kTile + 4) + kTile, kRackY + kTile);
		if (i >= n || Used(g, i)) {
			PenPat(&kTL);
			FrameRect(&r);
			PenNormal();
			continue;
		}
		EraseRect(&r);
		FrameRect(&r);
		if (g->rack[i] != '_') {
			Letter(&r, g->rack[i], true);
			if (g->valued && g->rack[i] >= 'A' && g->rack[i] <= 'Z') {
				t[0] = 0;
				RBNum(t, g->values[g->rack[i] - 'A']);
				MoveTo(r.right - 2 - TextWidth(t, 0, strlen(t)), r.bottom - 2);
				TextSize(9);
				RBText(t);
				RBBody();
			}
		}
		if (kDarkTiles)
			InvertRect(&r);
		if (g->mode == mExchange && (g->marked & (1 << i)))
			InvertRect(&r);
	}
	if (mine && g->dealt) {
		/* Play is the default button, which Return presses, once tiles are placed; until then it is dimmed */
		DrawButton(bPlay, g->mode == mExchange ? NULL : "Play", kRackX + 4, kRackY + 32,
			g->placedN ? kRBDefault : kRBDim);
		DrawButton(bClear, "Clear", kRackX + 98, kRackY + 32, kRBPush);
		DrawButton(bExchange, g->mode == mExchange ? "Exchange" : "Exchange...", kRackX + 4, kRackY + 58, kRBPush);
		DrawButton(bPass, g->mode == mExchange ? NULL : "Pass", kRackX + 98, kRackY + 58, kRBPush);
	} else
		for (i = 0; i < kButtons; i++)
			DrawButton(i, NULL, 0, 0, kRBPush);
}

/* ---- building a play ----------------------------------------------------------------------------- */

static Boolean Mine(RBHead *h)
{
	Grid *g = (Grid *)h;

	if (!h->connected) {
		RBNote(h, "Grid Words is played on a ParlorNet parlor. Start it from the ParlorNet window.");
		return false;
	}
	if (!g->dealt) {
		RBNote(h, "The parlor is dealing the tiles.");
		return false;
	}
	if (!RBCanMove(h)) {
		if (!h->over && !h->pending)
			RBNote(h, "Wait for your turn.");
		return false;
	}
	return true;
}

/* the next empty square from the start, along the play, or -1 */
static short NextSquare(Grid *g)
{
	short sq = g->start, step = g->across ? 1 : kN;

	if (sq < 0)
		return -1;
	while (On(g, sq)) {
		if (g->across ? sq % kN == kN - 1 : sq / kN == kN - 1)
			return -1;
		sq += step;
	}
	return sq;
}

static void Place(RBHead *h, short slot, char as)
{
	Grid *g = (Grid *)h;
	short sq = NextSquare(g);

	if (sq < 0) {
		SysBeep(10);
		RBNote(h, g->start < 0 ? "First click the square where the word starts." : "The word runs off the board.");
		return;
	}
	g->placedSq[g->placedN] = sq;
	g->placedSlot[g->placedN] = slot;
	g->placedAs[g->placedN] = as;
	g->placedN++;
	h->note[0] = 0;
}

/* the play built, as the parlor takes it: PLAY x y H|V and the whole main word */
static Boolean Token(Grid *g, char *out)
{
	short step, first, last, sq, i;
	Boolean across = g->across;
	char c;

	if (!g->placedN)
		return false;
	step = across ? 1 : kN;
	first = last = g->placedSq[0];
	for (i = 1; i < g->placedN; i++) {
		if (g->placedSq[i] < first)
			first = g->placedSq[i];
		if (g->placedSq[i] > last)
			last = g->placedSq[i];
	}
	while ((across ? first % kN : first / kN) > 0 && On(g, first - step))
		first -= step;
	while ((across ? last % kN : last / kN) < kN - 1 && On(g, last + step))
		last += step;
	strcpy(out, "PLAY ");
	RBNum(out, first % kN + 1);
	strcat(out, " ");
	RBNum(out, first / kN + 1);
	strcat(out, across ? " H " : " V ");
	for (sq = first; sq <= last; sq += step) {
		short n = strlen(out);
		c = On(g, sq);
		if (!c)
			return false;           /* a gap: the parlor would refuse it */
		if (c >= 'a' && c <= 'z') {
			out[n++] = '_';
			c = Upper(c);
		}
		out[n++] = c;
		out[n] = 0;
	}
	return true;
}

static void Play(RBHead *h)
{
	Grid *g = (Grid *)h;
	char move[64];

	if (!Token(g, move)) {
		SysBeep(10);
		RBNote(h, g->placedN ? "The tiles must make one word with no gap." : "Place some tiles first.");
		return;
	}
	g->start = -1;
	RBPlay(h, move);
}

void GameClick(RBHead *h, Point pt)
{
	Grid *g = (Grid *)h;
	short i, sq;

	for (i = 0; i < kButtons; i++)
		if (gButtonRect[i].right > gButtonRect[i].left && PtInRect(pt, &gButtonRect[i])) {
			if (!RBTrack(&gButtonRect[i], gButtonLook[i]) || !Mine(h))
				return;
			if (i == bPlay)
				Play(h);
			else if (i == bClear) {
				GameClear(h);
				h->note[0] = 0;
			} else if (i == bPass) {
				GameClear(h);
				RBPlay(h, "PASS");
			} else if (g->mode != mExchange) {
				GameClear(h);
				g->mode = mExchange;
				RBNote(h, g->bag < 7 ? "You cannot exchange when the bag holds fewer than seven tiles."
					: "Click the tiles to put back, then Exchange.");
			} else {
				char move[16];
				short n = 5;
				strcpy(move, "EXCH ");
				for (i = 0; i < 7 && g->rack[i]; i++)
					if (g->marked & (1 << i))
						move[n++] = g->rack[i];
				move[n] = 0;
				if (n == 5) {
					SysBeep(10);
					RBNote(h, "Click the tiles to put back first.");
					return;
				}
				RBPlay(h, move);
			}
			return;
		}
	if (pt.h >= kRackX && pt.v >= kRackY && pt.v < kRackY + kTile) {     /* the rack */
		i = (pt.h - kRackX) / (kTile + 4);
		if (i >= 7 || i >= (short)strlen(g->rack) || !Mine(h))
			return;
		if (g->mode == mExchange) {
			g->marked ^= 1 << i;
			return;
		}
		if (Used(g, i)) {
			SysBeep(10);
			return;
		}
		if (g->rack[i] == '_') {
			if (NextSquare(g) < 0) {
				Place(h, i, 'A');
				return;
			}
			g->waitBlank = i + 1;
			RBNote(h, "Type the letter the blank stands for.");
			return;
		}
		Place(h, i, g->rack[i]);
		return;
	}
	if (pt.h < kLeft || pt.v < kTop || pt.h >= kLeft + kN * kSq || pt.v >= kTop + kN * kSq)
		return;
	sq = (pt.v - kTop) / kSq * kN + (pt.h - kLeft) / kSq;
	if (!Mine(h) || g->mode == mExchange)
		return;
	for (i = 0; i < g->placedN; i++)
		if (g->placedSq[i] == sq) {         /* a tile of the play: it goes back, with those after it */
			g->placedN = i;
			return;
		}
	if (g->board[sq]) {
		SysBeep(10);
		return;
	}
	if (g->placedN) {
		SysBeep(10);
		RBNote(h, "Click Clear to start somewhere else.");
		return;
	}
	if (sq == g->start)
		g->across = !g->across;
	else {
		g->start = sq;
		g->across = 1;
	}
	RBNote(h, g->across ? "The word goes across. Click tiles in the rack or type letters." :
		"The word goes down. Click tiles in the rack or type letters.");
}

void GameKey(RBHead *h, short ch)
{
	Grid *g = (Grid *)h;
	short i;
	char c = Upper((char)ch);

	if (!h->connected || !g->dealt || !RBCanMove(h) || g->mode == mExchange)
		return;
	if (ch == 8) {
		if (g->waitBlank)
			g->waitBlank = 0;
		else if (g->placedN)
			g->placedN--;
		return;
	}
	if (ch == '\r' || ch == 3) {          /* Play, when it is the default button */
		if (g->placedN) {
			RBFlash(&gButtonRect[bPlay], kRBDefault);
			Play(h);
		}
		return;
	}
	if (c < 'A' || c > 'Z')
		return;
	if (g->waitBlank) {
		short slot = g->waitBlank - 1;
		g->waitBlank = 0;
		Place(h, slot, c);
		return;
	}
	for (i = 0; i < 7 && g->rack[i]; i++)
		if (g->rack[i] == c && !Used(g, i)) {
			Place(h, i, c);
			return;
		}
	for (i = 0; i < 7 && g->rack[i]; i++)
		if (g->rack[i] == '_' && !Used(g, i)) {
			Place(h, i, c);
			return;
		}
	SysBeep(10);
}

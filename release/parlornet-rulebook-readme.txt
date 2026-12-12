ParlorNet rulebook for GameMaster 0.7
=====================================

This rulebook for GameMaster 1.0.0, the Macintosh game program of 1991,
connects your Mac to a ParlorNet parlor. Put it in the folder with GameMaster
like any other rulebook and choose File > New Game > ParlorNet. Its window
signs you in. From there you can start Othello, Dots&Boxes, BattleShips or
one of ParlorNet's own games against the bot or another player, accept
invitations, and take up the games you are already playing. Each game opens
in GameMaster's own window, already connected. You can play two or more games
at once.

A parlor plays GameMaster only through this rulebook. It works with
GameMaster's own Othello, Dots&Boxes and BattleShips rulebooks and with
ParlorNet's seven. The parlor does not accept a game connected with
GameMaster's Game > Connect.

GameMaster and its rulebooks are not included.

Web page: http://docs.parlornet.org/parlornet-rulebook.html


Requirements
------------

You need a Mac Plus or later with System 6.0 or later, MacTCP or Open
Transport's TCP/IP, and GameMaster 1.0.0 with the rulebooks of the games you
play. Those are GameMaster's own Othello, Dots&Boxes and BattleShips, and
ParlorNet's game rulebooks
(http://docs.parlornet.org/gamemaster-rulebooks.html).
The rulebook works only with GameMaster 1.0.0 as it was released. It checks
GameMaster first. If your copy differs, the ParlorNet window still opens but
no game starts from it.


Using it
--------

1. Install it with Install ParlorNet Rulebooks, which puts it and the game
   rulebooks in the folder that holds GameMaster.
2. Open GameMaster and choose File > New Game > ParlorNet.
3. The Server field holds the parlor's name. The Port field holds its
   GameMaster port, 6508. Type your name and click Sign in. If the parlor
   asks for a password or a code, type it and click OK. A password has 8 to
   28 characters.
4. The window has three tabs. On New game, choose a game and pick an opponent
   from the Opponent menu. Choose Bot to play the bot, or Wait for opponent
   to wait for whoever joins your table. You can also choose one of the
   players online, or Other... to type the name of any player, online or
   not. The button beside the menu says what you are about to play, such as
   "Othello vs the bot". Click it. GameMaster opens the game, connected, and
   you move first.
5. When another player invites you, the New game tab says so. Click Accept to
   open the game or Decline to turn the invitation down.
6. Your games lists the games you are playing, wherever you started them, and
   the tab shows how many. Click Resume to open one of ParlorNet's own games
   in GameMaster where it stands. GameMaster cannot take up Othello,
   Dots&Boxes and BattleShips halfway, so play those on the web or by telnet.
7. All games lists the tables where someone waits for a player, each with a
   Join button, and the games other players are playing.
8. Sign out ends your sign-in and the games you started through it.

Keep the ParlorNet window open while you play. Closing it or signing out ends
the games you started from it. A game you took up with Resume stays at its
table, and you can take it up again.


How it works
------------

GameMaster sends all of its network traffic through one part of its code.
While the ParlorNet window is open, the rulebook sends the games it starts
over the window's single connection to the parlor. Every other connection
still goes through GameMaster as before, so calls you make yourself with
Game > Connect work as before. The rulebook writes nothing to GameMaster or
to any file, and closing the window puts everything back.

The parlor checks your sign-in against its own accounts. A game that comes
over your signed-in connection is yours. Your Mac's address and name play no
part.


The files
---------

The rulebook comes with the game rulebooks in Install ParlorNet Rulebooks
(parlornet-rulebooks-installer.hqx, .bin or .dsk). You can download it at
http://docs.parlornet.org/gamemaster-rulebooks.html


GameMaster
----------

GameMaster is by Rhys Hollow, with Peter N. Lewis and Quinn. This rulebook is
not affiliated with them and contains none of GameMaster.


License
-------

MIT License

Copyright (c) 2026 the ParlorNet authors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

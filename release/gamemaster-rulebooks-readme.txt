ParlorNet game rulebooks for GameMaster 1.1
===========================================

These rulebooks let GameMaster 1.0.0, the Macintosh game program of 1991, play
ParlorNet's games. Each one plays on a ParlorNet parlor against the bot or
another player. Checkers, Mancala and Five in a Row also play between two
Macs like any other rulebook. The ParlorNet rulebook starts the games on a
parlor.

GameMaster and its own rulebooks are not included.

Web page: http://docs.parlornet.org/gamemaster-rulebooks.html


The games
---------

ParlorNet      Signs you in, starts games and takes invitations.
Checkers       Plays Checkers by American rules.
Mancala        Plays Mancala by Kalah rules with four seeds a pit.
Five in a Row  Plays on a 15 by 15 board. Five or more in a line wins.
Grid Words     Plays the crossword game on a parlor only. The parlor deals
               the tiles, checks the words and sends the table's own board
               and letter values.
Rummy Tile     Plays tile rummy for two by the standard rules, on a parlor
               only.
Cannon Fire    Has two tanks shelling each other across a landscape. It plays
               only on a parlor, which flies the shells.
Backgammon     Plays backgammon with the doubling cube. It plays only on a
               parlor, which rolls the dice and checks every turn.

Othello, Dots&Boxes and BattleShips play on a parlor with GameMaster's own
rulebooks of those names. You start them from the ParlorNet rulebook's window
like the others. A parlor plays GameMaster only through the ParlorNet
rulebook.


Requirements
------------

You need a Mac Plus or later with System 6.0 or later, and GameMaster 1.0.0.
To play on a parlor you also need MacTCP or Open Transport's TCP/IP and the
ParlorNet rulebook. The installer needs System 6.0.3 or later.


Installing
----------

The installer puts the ParlorNet rulebook and every game rulebook in the
folder that holds GameMaster. Custom Install lets you pick which ones.

1. Open the installer. Its first screen says what it installs. Click
   Continue.
2. Install Location names the folder the rulebooks go into. If it is not the
   folder that holds GameMaster, click Choose... and pick that folder. The
   installer installs only into a folder that holds GameMaster.
3. Click Install, then click Quit when it says the rulebooks are installed.


Playing
-------

1. Open GameMaster and choose File > New Game > ParlorNet. Sign in, choose a
   game and an opponent from the Opponent menu, and click the button, for
   example "Checkers vs the bot". GameMaster opens the game, connected.
2. You can take up a game you are already playing in GameMaster, whether you
   started it on the web, by telnet or in GameMaster. Click Resume beside it
   on the Your games tab of the ParlorNet window. The parlor sends the whole
   position, with the board, your rack or tiles, the scores and whose turn it
   is, and the game goes on from there.
3. Click where you want to move. In Checkers, click the piece and then each
   square it lands on. In Mancala, click one of your pits along the bottom
   row. In Five in a Row, click a point. In Grid Words, click the square
   where the word starts (click it again for down), then click the tiles of
   your rack or type the letters, and click Play. Exchange... and Pass are
   beside the rack. In Rummy Tile, select tiles of your rack or one on the
   table, then click a set, or click New set, Split, Join or To rack. End turn
   (or Draw a tile) ends your turn. In Cannon Fire, set the angle and the
   power with the buttons or the arrow keys, then click Fire or press Return.
   Drive left and Drive right move your tank first, once a turn. In
   Backgammon, click Roll (or Double), then a checker and the point it goes
   to, or the tray to bear off. Undo takes a step back, and Done sends your
   turn once nothing more can be played. Take and Drop answer a double. Home
   left puts your home board on the left (or press H), and the parlor
   remembers it.
   Your move shows on the board once the parlor has checked and accepted it.
   A move the parlor refuses comes back with the reason.
4. Resign is a small button at the bottom right of the panel. In Checkers,
   Offer draw is at the bottom left. Resign asks for a second click. The
   usual next step, such as Roll, Done, Play or Fire, is the default button
   with the heavy outline, and Return or Enter presses it. Return does
   nothing when no button is the default, such as while dice are still to be
   played.
5. To play Checkers, Mancala or Five in a Row against a friend's Mac with the
   same rulebook, start a new game and use GameMaster's Game > Connect, as
   with any rulebook. The other Mac checks each move the same way.


The files
---------

The installer comes as three files, and you need only one of them.

parlornet-rulebooks-installer.hqx is BinHex. Use it on a Mac that decodes
BinHex with StuffIt Expander or BinHex 4.0.

parlornet-rulebooks-installer.bin is MacBinary. Use it on a Mac or with a
download program that reads MacBinary.

parlornet-rulebooks-installer.dsk is an 800K disk image that holds the
installer. Use it with an emulator or to write a floppy disk.


GameMaster
----------

GameMaster is by Rhys Hollow, with Peter N. Lewis and Quinn. These rulebooks
are not affiliated with them and contain none of GameMaster.


The installer
-------------

The installer is made with EUP (https://github.com/eric-cgn/eup). It carries
parts of newlib, Multiversal Interfaces, and the Retro68 and GCC runtimes.
Their notices are in EUP's licenses folder.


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

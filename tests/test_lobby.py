"""The ParlorNet rulebook's lobby against a scripted parlor. tests/lobby_host builds lobby.c and tunnel.c as they
are for the machine that runs the tests, with the Toolbox stubbed out and a plain socket for the connection, and
this test drives that program as a player would, answering as the extension and the core answer. Every line, in
both directions, is fields separated by TAB.

The parlor's lines are the ones the ParlorNet server sends (docs/protocol.md there, and its GameMaster extension).
The same program can talk to a real server, since it takes the host and port as commands."""
import os
import shutil
import socket
import subprocess
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HOST = os.path.join(ROOT, "tests", "lobby_host")
SOURCES = ["lobby_host.c", "tunnel_host.c", "tcp_host.c", "machine_host.c", "toolbox_host.c"]
CC = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
TIMEOUT = 10

GREETING_NONE = ("PARLORNET/1", "parlornet", "AUTH=none", "SIGNUP=none", "CHAT=open")
GREETING_PASSWORD = ("PARLORNET/1", "parlornet", "AUTH=password", "SIGNUP=email", "CHAT=open", "LABEL=Password")


def build(out):
    subprocess.run([CC, "-std=gnu89", "-w", "-O0", "-I" + os.path.join(HOST, "mac"),
                    "-I" + os.path.join(ROOT, "rulebooks", "parlornet", "src"), "-o", out]
                   + [os.path.join(HOST, s) for s in SOURCES], check=True)


@unittest.skipUnless(CC, "no C compiler")
class Lobby(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.dir = tempfile.mkdtemp(prefix="lobbyhost")
        cls.exe = os.path.join(cls.dir, "lobby_host")
        build(cls.exe)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.dir, True)

    def setUp(self):
        self.server = socket.socket()
        self.server.bind(("127.0.0.1", 0))
        self.server.listen(1)
        self.server.settimeout(TIMEOUT)
        self.conn = None
        self.buf = b""
        self.host = subprocess.Popen([self.exe], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, bufsize=1)
        self.addCleanup(self.stop)
        self.cmd("open")
        self.cmd("server 127.0.0.1 %d" % self.server.getsockname()[1])

    def stop(self):
        try:
            self.host.stdin.write("quit\n")
            self.host.stdin.flush()
        except OSError:
            pass
        self.host.wait(TIMEOUT)
        self.host.stdout.close()
        self.host.stdin.close()
        if self.conn:
            self.conn.close()
        self.server.close()

    # ---- the program and the parlor ----------------------------------------------------------------

    def cmd(self, text):
        """A command of the program; its answer's lines, without the closing ok."""
        self.host.stdin.write(text + "\n")
        self.host.stdin.flush()
        out = []
        while True:
            line = self.host.stdout.readline().rstrip("\n")
            if line == "ok":
                return out
            self.assertTrue(line, "the program ended during " + text)
            out.append(line)

    def pump(self, ms=150):
        self.cmd("pump %d" % ms)

    def show(self):
        return self.cmd("show")

    def send(self, *fields):
        """A line from the parlor: the fields joined by TAB, and then it is read."""
        self.conn.sendall("\t".join(fields).encode() + b"\r\n")

    def read(self):
        """The next line the lobby sent, as a list of its fields."""
        while b"\r\n" not in self.buf:
            chunk = self.conn.recv(4096)
            self.assertTrue(chunk, "the lobby closed the connection")
            self.buf += chunk
        line, _, self.buf = self.buf.partition(b"\r\n")
        self.assertLessEqual(len(line), 127, line)
        return line.decode().split("\t")

    def connect(self, greeting, name="ann"):
        """Sign in is clicked: the opening goes out, and the greeting comes back."""
        self.cmd("name " + name)
        self.cmd("signin")
        self.conn, _ = self.server.accept()
        self.conn.settimeout(TIMEOUT)
        self.assertEqual(self.read(), ["PARLORNET/1"])
        self.send(*greeting)
        self.pump()

    def sign_in(self, name="ann"):
        """A parlor with no passwords: SIGNIN is refused for a new name, REGISTER signs it up."""
        self.connect(GREETING_NONE, name)
        self.assertEqual(self.read(), ["SIGNIN", name])
        self.send("ERROR", "NOPLAYER", "no account named %s here" % name)
        self.pump()
        self.assertEqual(self.read(), ["REGISTER", name])
        self.send("OK", "-")
        self.pump()
        self.assertEqual(self.read(), ["IDENTIFY", "PROGRAM", "GameMaster + ParlorNet 0.6"])
        self.assertEqual(self.read(), ["IDENTIFY", "MACHINE", "Macintosh SE/30"])
        self.assertEqual(self.read(), ["TBL"])
        self.send("OK")
        self.send("OK")
        self.send("OK")
        self.pump()
        self.assertTrue(self.show()[0].startswith("state 4 "), self.show())

    # ---- signing in -----------------------------------------------------------------------------------

    def test_sign_in_without_passwords(self):
        """The first line after the greeting is SIGNIN with the name. A name with no account is signed up with
        REGISTER, as the parlor says. Once in, the lobby says what program and Mac it is, and asks for the tables."""
        self.sign_in("ann")
        self.assertIn("state 4 me=ann server=parlornet auth=none", self.show())

    def test_password_question_and_answer(self):
        """A password is asked for with ASK, whose label keeps its spaces. The answer is one ANSWER line with the
        field and the password, and a password is at most 28 characters."""
        self.connect(GREETING_PASSWORD, "ann")
        self.assertEqual(self.read(), ["SIGNIN", "ann"])
        self.send("INFO", "Welcome back.")
        self.send("ASK", "password", "Your password", "secret", "cred")
        self.pump()
        shown = self.show()
        self.assertIn("asking field=password label=Your password secret=1 max=28", shown)
        self.assertTrue(any(l.startswith("note Welcome back.") for l in shown), shown)
        self.cmd("answer " + "p" * 40)
        self.assertEqual(self.read(), ["ANSWER", "password", "p" * 28])
        self.send("OK", "-")
        self.pump()
        self.assertEqual(self.read()[:2], ["IDENTIFY", "PROGRAM"])
        self.assertTrue(self.show()[0].startswith("state 4 "))

    def test_other_answers_may_be_longer(self):
        """An answer that is not a password, such as an address, takes up to 64 characters, and a TAB typed into
        it is four spaces, so the line never gets a field the player did not mean."""
        self.connect(GREETING_PASSWORD, "ann")
        self.read()
        self.send("ASK", "email", "Your email address")
        self.pump()
        self.assertIn("asking field=email label=Your email address secret=0 max=64", self.show())
        self.cmd("key 9")
        for ch in "a@b":
            self.cmd("key %d" % ord(ch))
        self.cmd("key 13")
        self.assertEqual(self.read(), ["ANSWER", "email", "    a@b"])

    def test_a_refusal_is_shown_without_its_wait(self):
        """ERROR code text: the text is shown, without the wait=N that may start it, and the lobby signs out."""
        self.connect(GREETING_PASSWORD, "ann")
        self.read()
        self.send("ERROR", "LOCKED", "wait=30 Too many wrong answers.")
        self.pump()
        shown = self.show()
        self.assertTrue(shown[0].startswith("state 0 "), shown)
        self.assertIn("note Too many wrong answers.", shown)
        self.assertEqual(self.read(), ["SIGNOUT"])

    def test_a_parlor_with_passwords_does_not_sign_a_new_name_up(self):
        """With AUTH=password the answer NOPLAYER is the parlor's last word, shown as it is."""
        self.connect(GREETING_PASSWORD, "ann")
        self.read()
        self.send("ERROR", "NOPLAYER", "no account named ann here")
        self.pump()
        shown = self.show()
        self.assertTrue(shown[0].startswith("state 0 "), shown)
        self.assertIn("note no account named ann here", shown)

    def test_extra_fields_at_the_end_of_a_reply_are_ignored(self):
        """The lobby reads the fields it knows. A parlor that adds fields to a reply line changes nothing."""
        self.connect(GREETING_PASSWORD + ("SOMETHING=new",), "ann")
        self.read()
        self.send("ASK", "password", "Password", "secret", "cred", "later", "more")
        self.pump()
        self.assertIn("asking field=password label=Password secret=1 max=28", self.show())

    # ---- the lobby ------------------------------------------------------------------------------------

    def test_tables_invitations_and_players(self):
        """TBL, INVITATIONS and WHO: the rows of the tabs, from lines of fields separated by TAB. A list comes
        whole, and the TAG line before its OK is not the lobby's business."""
        self.sign_in("ann")
        self.cmd("tab all")
        self.assertEqual(self.read(), ["TBL"])
        self.send("YG", "7", "reversi/1", "standard", "1", "0", "bob", "extra")
        self.send("WG", "8", "checkers/1", "american", "cy")
        self.send("WG", "9", "chess/1", "standard", "dee")
        self.send("PG", "10", "mancala/1", "kalah", "eve", "fay")
        self.send("OK")
        self.pump()
        shown = self.show()
        self.assertIn("row mine table=7 game=Othello seat=1 turn=0 a=bob b=", shown)
        self.assertIn("row wait table=8 game=Checkers seat=0 turn=0 a=cy b=", shown)
        self.assertIn("row play table=10 game=Mancala seat=0 turn=0 a=eve b=fay", shown)
        self.assertFalse([l for l in shown if "table=9" in l], "a game no rulebook plays is not listed")
        self.cmd("tab new")
        self.cmd("invitations")
        self.assertEqual(self.read(), ["INVITATIONS"])
        self.send("INVITATION", "3", "mancala/1", "kalah", "bob", "open", "seat=1")
        self.send("INVITATION", "4", "reversi/1", "standard", "cy", "declined")
        self.send("TAG", "2")
        self.send("OK")
        self.pump()
        self.assertIn("invite table=3 from=bob game=Mancala", self.show())
        self.assertEqual(len([l for l in self.show() if l.startswith("invite ")]), 1)
        self.cmd("who")
        self.assertEqual(self.read(), ["WHO"])
        self.send("PLAYER", "ann", "idle=0")
        self.send("PLAYER", "bob", "idle=12")
        self.send("PLAYER", "bot", "idle=0", "bot")
        self.send("TAG", "1")
        self.send("OK")
        self.pump()
        shown = self.show()
        self.assertEqual([l for l in shown if l.startswith("who ")], ["who bob"])

    def test_decline_sends_uninvite(self):
        """Decline withdraws the invitation: UNINVITE, the table and the player's own name."""
        self.sign_in("ann")
        self.cmd("invitations")
        self.assertEqual(self.read(), ["INVITATIONS"])
        self.send("INVITATION", "3", "mancala/1", "kalah", "bob", "open")
        self.send("OK")
        self.pump()
        self.cmd("decline")
        self.assertEqual(self.read(), ["UNINVITE", "3", "ann"])
        self.send("OK")
        self.pump()

    def test_info_line_is_a_note(self):
        """An INFO line is one field of text, shown as the lobby's note."""
        self.sign_in("ann")
        self.send("INFO", "Table 12: bob plays with Netscape Navigator 3.0 on a Macintosh.")
        self.pump()
        self.assertTrue(any("Table 12: bob plays with Netscape" in l for l in self.show()), self.show())

    def test_sign_out(self):
        """Sign out sends SIGNOUT and closes the connection."""
        self.sign_in("ann")
        self.cmd("signout")
        self.assertEqual(self.read(), ["SIGNOUT"])
        self.assertTrue(self.show()[0].startswith("state 0 "))
        self.conn.settimeout(TIMEOUT)
        self.assertEqual(self.conn.recv(10), b"")

    # ---- GameMaster's connections ---------------------------------------------------------------------

    def test_the_tunnel_lines(self):
        """GMO, GMS, GMD and GMX go out with TAB between their fields, and GMK, GMD and GMX come back the same
        way."""
        self.sign_in("ann")
        self.assertEqual(self.cmd("call bob"), ["call 1"])
        self.assertEqual(self.read(), ["GMO", "1", "bob"])
        self.send("GMK", "1")
        self.pump()
        self.assertEqual(self.cmd("take 1"), ["data acked=1 eof=0 "])
        self.assertEqual(self.cmd("send 1 0a0b0c"), ["sent 0"])
        self.assertEqual(self.read(), ["GMD", "1", "0a0b0c"])
        big = bytes(range(100))
        self.cmd("send 1 " + big.hex())
        got = b""
        while len(got) < 100:
            fields = self.read()
            self.assertEqual(fields[:2], ["GMD", "1"])
            self.assertLessEqual(len(fields[2]), 72)
            got += bytes.fromhex(fields[2])
        self.assertEqual(got, big)
        self.send("GMD", "1", "187e4a7573742061")
        self.pump()
        self.assertEqual(self.cmd("take 1"), ["data acked=1 eof=0 187e4a7573742061"])
        self.cmd("close 1")
        self.assertEqual(self.read(), ["GMX", "1"])
        self.assertEqual(self.cmd("game 1"), ["game 1"])
        self.assertEqual(self.read(), ["GMS", "1", "1"])
        self.send("GMK", "1")
        self.send("GMX", "1")
        self.pump()
        self.assertEqual(self.cmd("take 1"), ["data acked=1 eof=1 "])

    def test_a_line_that_uses_spaces_is_not_a_tunnel_line(self):
        """The old form, with spaces, is not read."""
        self.sign_in("ann")
        self.cmd("call bob")
        self.read()
        self.conn.sendall(b"GMK 1\r\n")
        self.pump()
        self.assertEqual(self.cmd("take 1"), ["data acked=0 eof=0 "])


if __name__ == "__main__":
    unittest.main()

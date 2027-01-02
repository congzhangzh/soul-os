# Technology report: an account, a browser, and a login that holds

*Third batch of 2 January 2027. The same batch [from the user's side](story.md). More depth and the sources: [the book](../../hurd-book/README.md).*

## Summary

| Problem | Cause | Change | Before → after | Sure? |
|---|---|---|---|---|
| the desktop was the administrator's | only root may reach the graphics card | a second desktop without a monitor, run by the user `soul`, shown over RDP | root → an ordinary account | its programs were listed: all belong to `soul` |
| the login was cut off | the server took a harmless message for an error while the size changed | the message is read and passed over | 4 of 4 logins cut → 6 of 6 held | tried with two window sizes |
| the desktop kept 1280 by 720 | the server was not told that it may change the size | one setting | fixed → the size of the window | seen |
| the new home was half empty | `useradd` stops after the first file on the Hurd | the files are copied once more | 1 empty file → all three | listed |
| ten dark seconds at the start | the system's messages go to the serial port | a few words on the screen; the desktop no longer waits five seconds for nothing | desktop after 21 s → 17 s | one start each |

## 1. A desktop without a monitor

The compositor can draw into memory instead of onto a card. Then it needs no right that an ordinary user does not have. FreeRDP's server takes the picture from there and sends it to the person's RDP program; keys and mouse come back the same way. It asks the system whether the password is right.

The archive has grown by three parts that Debian does not have in the form we need: PipeWire, WirePlumber and the RDP server. The browser is a small program of ours on Debian's own WebKitGTK.

## 2. The login that was cut off

The automatic test was content: the port answered. Then a person's login, by hand, with a window of 1600 by 900: the password was accepted, and the connection was gone.

An RDP session is made active, and when the server wants another size it is made active a second time. Between the two the client may still send something that belongs to the first one, here *Suppress Output*: "you need not draw just now". FreeRDP reads such a message only when the session is active. Otherwise it reports an error, and an error ends the connection. On a
fast computer that moment is hardly ever hit. Here it was hit every time.

Now the message is read to its end and then passed over. Nothing is lost, because each activation sends the whole picture. The patch is `hurd/patches/freerdp-release-20270101.6-another-size-at-login.patch`.

**What we learned:** a port that answers is not a login. The list of things to do by hand before a release now has: log in with a window of another size, open the terminal, open a page.

## 3. Words on a dark screen

The kernel's messages go to the serial port, where our tests read them. So the person saw a black screen. A picture from the boot loader does not survive: the kernel does not ask for graphics, and GRUB goes back to text. But text that GRUB has written stays. So that is where the words stand now. Three seconds of black remain, while the console hands the screen over.

## 4. A test that looked at the wrong place

Our test said that the user's programs did not run, and they did. The Hurd's `ps` puts a space before the user's name, and the test looked for the name at the start of the line.

## 5. Open

| What | What we know |
|---|---|
| sound | off until it is tested to the end |
| the machine's own screen for an ordinary user | a small server for the graphics card exists, and the desktop has run on it in our tests; it is not in this release |
| a browser with walls between pages | WebKit's sandbox is made of Linux parts |
| a hard stop | may need a person at the next start |
| a key that repeats itself over a bad line | seen twice in our two logins, over a line with a quarter of a second of delay and about 8 of 100 packets lost; in the second login it was 1 key of about 290. Likely cause: the program in the desktop repeats a key that is held for 0.6 seconds, and a lost packet can hold back the news that the key was let go |
| useradd | not looked at why it stops; worth a report to Debian |

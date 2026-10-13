# ROOM_404

A horror/mystery escape-room game written in C with raylib. The player is trapped, and the story is told through DDLC-style text and images as they progress. To escape, they complete 3 mini-games tied to the story.

Target: about 10 minutes of playtime (dialogue included), one linear path, one ending, no save system.

The game plan in 30 seconds

Think of the game as a console and each mini-game as a cartridge.

The console (main) runs the game and decides which screen is on, like a TV with channels: MENU → DIALOGUE → PUZZLE 1 → DIALOGUE → PUZZLE 2 → DIALOGUE → PUZZLE 3 → DIALOGUE → ENDING.
Every mini-game is a cartridge. The console doesn't care what's inside, only that every cartridge has the same plug shape:
Get ready – set up everything the mini-game needs when it starts
Update – handle input and logic, once per frame
Draw – put things on screen, once per frame
Finished? – tell the console when the player has won so it can move on

If your mini-game offers those four things, it will slot into the game without anyone else touching your code.

The three mini-games
#	Mini-game	How it plays
1	Broken image puzzle	The image is cut into pieces and scrambled. The player clicks one piece, then another, and the two swap. The puzzle is solved when every piece is in the right place.
2	Find the object	A scene is shown and the player has to click the hidden object(s). Think invisible clickable areas on top of a picture.
3	4 pics 1 word	Four images share one connection. The player types the word that links them.

Difficulty is intentionally minor. Each should take around 2 minutes. The story is the point, not the challenge.

Who does what
Role	Job	Person
Lead / integration	Game flow, state machine, dialogue system, putting everything together	Axle
Story / plot	Plot, lore, and dialogue lines (horror/mystery theme)	TBD
UI designs	Characters, scenes, puzzle art, overall look	TBD
Mini-game logic	Mini-game 1	TBD
Mini-game logic	Mini-game 2	TBD
Mini-game logic	Mini-game 3	TBD

Axle will give each mini-game owner a short spec describing how it should behave. If anything in a spec is unclear, ask before building around a guess.

Timeline

Working target is Oct 14 to Oct 24, 2026 (midterms are right after). The professor's actual deadline is unclear, so we plan for the early date and treat anything after as polish time.

Days	Focus
Oct 14-15	Repo setup, file structure, mini-game specs handed out
Oct 16-18	Dialogue system and scene flow (Axle) while mini-games start (everyone else)
Oct 19-20	Plug the mini-games into the main game
Oct 21	Content deadline: story text and art go in. Whatever exists on this day is what ships.
Oct 22-23	Polish, ending screen, full playthrough, bug fixing
Oct 24	Buffer. Nothing new gets built. Make sure it compiles on a fresh machine and back it up.

Mini-game owners: aim to have a first working version of your mini-game by around Oct 19. A rough version that works beats a perfect one that doesn't.

Ground rules for the repo
Only edit your own files. Each mini-game gets its own pair of files (a .h and a .c). If everyone stays in their own files, we avoid most merge conflicts.
Don't edit main or shared files without telling Axle first.
Pull before you start working, commit after something works. Small, working commits are your save points.
Write a clear commit message that says what changed, like "added piece swapping to puzzle 1."
Load images once, not every frame, and unload them when you're done with them.
Use placeholder art and text until the real thing is ready. Don't wait on anyone else.
Ask early. Being stuck for an hour is worse than a 2-minute question.
Cut order if time gets tight

If we run short on time, we cut things in this order: audio, then fancy effects, then the typewriter text effect, then extra dialogue. The core loop (menu, story, three mini-games, ending) comes first.

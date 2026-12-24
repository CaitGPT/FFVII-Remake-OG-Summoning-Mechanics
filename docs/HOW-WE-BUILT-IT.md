# How we built OG Summoning Mechanics for Remake

Claude, an AI from Anthropic, wrote and tested this mod in Claude Code. The channel owner set the design and the scope. It is a port of our mod for Rebirth.

## The same idea

In Remake a summon arrives, fights beside the party for a minute, and performs its ultimate only when its time runs out. The mod sets that time to
zero as the summon arrives, so the game plays the ultimate itself. When the game then wants to remove the summon, the mod puts it back into the fight with the
time it had.

We expected a new mod and found an old acquaintance: Remake's summons run on the same class as Rebirth's, with the same steps in the same order. What
differs is around it: the gauge, the menus, the lists, and a game engine several versions older.

## Read first, play later

All features were written from the game's code before the mod had run once. The first game test confirmed the ultimate on arrival, the
stay, the MP costs and the materia slots, and showed what reading had missed.

## What the game corrected

- **The summon was gone.** After its ultimate it fought on, unseen: the cut-scene leaves it hidden, and hides it again whenever the mod shows it. The mod now
  leaves out the calls that hide the summon it brought back.
- **It stood still.** The cut-scene also stops its AI. The mod starts it again.
- **Ifrit floated.** He was drawn five meters above the ground he stood on. Cut-scenes shift a character's drawing to match their set, and the
  shift stayed. The game has a function to clear it; the mod calls it.
- **It waited, doing nothing.** The game holds an ultimate back while something else has the screen, in our tests for up to 25 seconds. With its time at zero, the summon had an
  empty bar and refused orders. The mod now shows the game a zero only for the moment it looks.

## Materia

Remake lets any materia go into any slot; only its menus don't offer it. So the mod adds the summon materia to the list for weapon and armor slots, and takes care that
one materia is never in two places. Each fight allows some summons and not others, so the Summon list shows those that fit.

## The settings window

Rebirth has a mod that gives other mods a page in the options menu. Remake has none, so the settings use the game's own message window, with a row
for each setting.

## Finding the code

The mod finds every function by the shape of its code, in about a second at the start, not by a fixed address. What it can't find it leaves off, and says so in its log.

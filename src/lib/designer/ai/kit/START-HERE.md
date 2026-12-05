# OpenShores ship designer with an AI helper (beta)

You describe the ship you want to an AI chat assistant. It writes files, you import them into the offline designer,
and you tell it what to change. The AI cannot see your screen or open the designer: it knows only what you tell it,
what you attach, and any screenshots you send.

## What you need

* The offline spacecraft designer from the AI-assist build.
* A chat assistant that accepts file uploads. A capable model with a large context works best; this kit is long.

## Start a session

In the designer, **Help → Using the AI Helper** has a short version of these steps and saves a copy of this kit.

1. Open a new chat and attach `1-instructions.md`, `2-reference.md` and `3-examples.md`.
2. For a **new ship**, say what you want: "Help me design a small scout ship for two crew."
3. For an **existing ship**, open it, choose **File → Export for AI**, attach that file too, and say what to change.

Reference pictures of the look you want help a lot, at the start or at any point.

## The loop

1. Save the file the assistant gives you with a name ending in `.json`. If it only shows the text, paste all of it
   into a plain text editor and save it that way.
2. In the designer, choose **File → Import AI Changes** and pick the file.
   * For a whole new ship, start from **New Spacecraft** so the design is empty. A file like this is added
     **without asking first**, and importing it into a design that already has the ship puts a second copy on top.
   * A file that works with an existing design shows a summary and asks before applying it.
3. Check the designer's report for errors, or export again so the assistant can. Look the ship over. Tell the assistant what you like and what is wrong. Screenshots help a lot.
4. When it needs to see the current design, **Export for AI** again and attach the new file.

## If something goes wrong

* **The import is refused:** nothing was changed. Copy the whole message (or screenshot it) to the assistant. Expect
  this a few times; the assistant cannot test its files before you do.
* **You do not like the result:** use **Undo**. One Undo removes the parts of one import. It does not restore system
  volumes or the texture palette.
* **The designer shows odd figures:** use **Refresh Obstructions**. The export does not need this.

## Keep your work safe

* Save under a new name before importing into a ship you care about.
* An export includes your custom textures. Think about that before sharing it with an online service.
* Parts sealed by another architect are not described in exports and cannot be changed.
* Check that you have the right to reuse anything copied from another player's design.

## Reporting a problem to the developer

Send: what you asked for, the file the assistant wrote, the exact message or a screenshot, an export of the design,
and which assistant and model you used.

## Known limits

* Offline designer only.
* It cannot create or name a design, or set some design properties; do those in the designer.
* Slanted or irregular openings cannot be filled automatically once cut.
* Moving a door does not move the crew walk paths that led to it; the assistant has to rewrite them.
* Imported doors vanish when open until you animate them in the designer.
* Always preview the ship and walk through it. A successful import does not prove that everything works in play.

# Edits to original OpenShores files

AI assistance lives in `src/lib/designer/ai` and `docs/ai`. An original file is edited only where a feature cannot work
without it. Keep this list current; it is what must be carried over to a new copy of the source.

| File | Edit | Needed for |
|---|---|---|
| `README.md` | A section about AI assistance | Telling users of this fork about it |
| `src/lib/designer/core/audesignerframe.cpp` | Include and one call, `AuAiMenu::Add` | The File menu entries |
| `src/lib/client/core/auapp.h` | `friend class AuAiDesigner;` | Reaching the offline designer to apply changes |
| `src/lib/atom/entities/design/dadesigner.h` | `friend class AuAiDesigner;` | Applying repaint, move, delete and add as one Undo |
| `src/lib/data/designs/auscreport.h` | Read-only `IdlePowerNoShields()` | That figure in Export for AI |
| `src/app/clients/scene/auintro.cpp` | Play button hidden; Design button 192x108 | A main menu for the offline designer only |
| `src/app/clients/scene/auclientapp.cpp` | New slogan | The subtitle in the credits and About |
| `src/app/clients/scene/resources/data/Splash.png` | New subtitle painted into the picture | The subtitle on the main menu |

The last three are the fork's own presentation, not needed for the AI features. To restore Play, put `m_LoginButton`
back in the layout in `AuIntroLaunch` in place of the `hide()` call.

The `friend` lines depend on these private names: `AuApp::m_I`; `DaDesigner::m_Design`, `m_EnvLock` and
`SetPartChangeTimesNoLock`. `AuAiDesigner` mirrors `DaDesigner::AddParts`, so compare the two after updating the source.

## Source and compatibility

The work is based on https://github.com/Open-Shores/OpenShoresMain at commit 5972fc2. This source calls the "Space
Vehicle Recovery System" part "Runway" in exports, so make change files from an export made by the same build.

## What has been checked

On Linux, with this source (2026-12-04):

* `AuSceneClient` builds and links (native build, GCC 13; a placeholder stood in for the generated audio pack).
* The nine spacecraft shipped with the source load, and their exports differ from the earlier source only by that name.
* All 28 examples saved by this build load in a build of the earlier source. A design saved by the earlier build was
  edited in this one.

On Windows:

* The cross build launches and opens the designer.
* Importing and exporting designs works, including the refusal of meshes outside the hull.

Not checked:

* On Windows: windows cut from `corners`, `windowPane`, open hulls and `asExported`, which have only been run on Linux.
* Designs using this source's added part kinds or decor doors.
* Multiplayer or server programs.

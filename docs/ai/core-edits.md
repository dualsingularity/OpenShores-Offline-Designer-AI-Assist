# Edits to original OpenShores files

AI assistance lives in `src/lib/designer/ai` and `docs/ai`. An original file is edited only where a feature cannot work
without it. Keep this list current; it is what must be carried over to a new copy of the source.

| File | Edit | Needed for |
|---|---|---|
| `README.md` | A section about AI assistance | Telling users of this fork about it |
| `src/lib/designer/core/audesignerframe.cpp` | Include and two calls, `AuAiMenu::Add` and `AddHelp`; title bar shows the display name | The File and Help menu entries; the fork's name |
| `src/lib/client/core/auapp.h` | `friend class AuAiDesigner;` | Reaching the offline designer to apply changes |
| `src/lib/atom/entities/design/dadesigner.h` | `friend class AuAiDesigner;` | Applying repaint, move, delete and add as one Undo |
| `src/lib/data/designs/auscreport.h` | Read-only `IdlePowerNoShields()` | That figure in Export for AI |
| `src/app/clients/scene/auintro.cpp` | Play button hidden; Design button 192x108 | A main menu for the offline designer only |
| `src/app/clients/scene/auclientapp.cpp` | New slogan | The subtitle in the credits and About |
| `src/app/clients/scene/auclientapp.h` | `DisplayName()` returns "Open Shipyard" | The fork's name |
| `src/lib/client/core/auapp.h` | `DisplayName()`, by default the application name | The fork's name, leaving other programs as they were |
| `src/lib/client/player/auintrobase.cpp` | Credits heading uses `DisplayName()`; no menu music in the scene client | The fork's name; a quiet menu |
| `src/lib/client/ui/auabout.cpp` | About title and heading use `DisplayName()` | The fork's name |
| `src/app/clients/scene/auclientapp.h` | `VersionText()` returns "Version 1.0.0 beta" with the OpenShores numbers | The fork's version |
| `src/lib/client/core/auapp.h` | `VersionText()`, by default `AuUtil::VersionFull()` | The fork's version, leaving other programs as they were |
| `src/lib/client/player/auintrobase.cpp`, `src/lib/client/ui/auabout.cpp` | Show `VersionText()` | The fork's version in the credits and About |
| `src/app/clients/scene/platform/windows/AuSceneClient.rc` | File and product version 1.0.0.0, product name "Open Shipyard" | Windows file properties |
| `src/lib/data/designs/audesign.h`, `audesign.cpp` | `AuDesignTex::ImageLimit()`, `LargeImages()`, `SetLargeImages()`; `IsValid` and `RepairPalette` use `ImageLimit()` (256, or 2048 when the switch is on) | Palette pictures larger than 256 px, such as a sheet of several textures |
| `src/lib/designer/spacecraft/appearance/auscpalettedlg.h`, `auscpalettedlg.cpp` | "Allow large pictures (up to 2048 pixels)" check box, kept in settings; the picture shown is scaled to 256; the Choose Image limit follows the switch | The switch for large palette pictures |
| `src/app/clients/scene/resources/data/Splash.png` | New background with the title and subtitle painted in | The main menu |

The menu, picture and name edits are the fork's own presentation, not needed for the AI features. `ApplicationName()`
stays "OpenShores", so folders and settings do not move. To restore Play, put `m_LoginButton`
back in the layout in `AuIntroLaunch` in place of the `hide()` call.

The `friend` lines depend on these private names: `AuApp::m_I`; `DaDesigner::m_Design`, `m_EnvLock` and
`SetPartChangeTimesNoLock`. `AuAiDesigner` mirrors `DaDesigner::AddParts`, so compare the two after updating the source.

Large palette pictures: with the switch off, everything behaves as in the original. The other texture windows and the 3DS
import still reduce pictures to 256, and the original, and so the standard designer, reduces every palette picture
over 256 whenever any palette entry is changed, so a design relying on large pictures should not have its palette
edited there. Loading, drawing and saving do not look at picture size. Turn the switch off here and the next palette
change does the same.

The version numbers in `auversion.h` are unchanged: network keys and the designer depend on them.

## Source and compatibility

The work is based on https://github.com/Open-Shores/OpenShoresMain at commit 5972fc2.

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

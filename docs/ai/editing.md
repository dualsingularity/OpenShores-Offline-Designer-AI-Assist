# Changing existing parts

An AI import file may carry a `"changes"` list that repaints, moves, deletes or reshapes parts already in the design and takes out doors and windows, and `"refs"` that let new
parts cut into or attach to existing ones. Read this
before writing one, especially before touching doors or windows.

## Workflow

1. **File → Export for AI.** Always start from a fresh export.
2. Write the change file, taking part ids, types and extents from that export.
3. **File → Import AI Changes** (offline designer only). A summary lists every change, anything likely to need repair
   and any new designer errors or warnings. Nothing happens unless the user answers Yes.

One Undo reverses all the part changes in a file. It does not reverse system volumes or the texture palette. If any
change is invalid, nothing at all is applied.

## Format

```json
{"format": "openshores-ai-import", "version": 1,
 "changes": [
   {"op": "repaint", "id": 4, "expect": {"type": "Room", "min": [-16,-12,0.5], "max": [16,12,11]},
    "faces": [0, 1], "paint": "#804020", "texture": 3},
   {"op": "move", "id": 33, "expect": {"type": "Mesh", "min": [-12.8,-32.4,0.5], "max": [-9.2,-25.6,1.55]},
    "by": [0, 2, 0]},
   {"op": "delete", "id": 45, "expect": {"type": "Decal", "min": [-18.05,-6,8], "max": [-18.05,6,20]}}
 ],
 "parts": []}
```

`parts`, `systems` and `palette` work as in an ordinary import and may be left out. Changes are made first, then the
new parts are added.

* `id` and `expect` are required. `expect` is the part's `type`, `min` and `max` exactly as exported (leave `min` and
  `max` out only if the export has none). Several changes to one part all quote the part as exported. If the design has
  changed since, the file is refused.
* `repaint` takes any of `texture` (palette slot 0 to 14), `paint` (`"#rrggbb"`, `"#aarrggbb"` or `"none"`),
  `selfIllumination` (0 to 1) and `effect` (a surface effect name or `"none"`). `faces` lists face numbers in the order
  the export gives them; without it every face changes. Doors and other parts with states change in every state.
  Texture coordinates are kept. Voids and paths cannot be repainted.
* `move` takes `by` `[x,y,z]` in feet and/or `rotate` `{"about": [x,y,z], "degrees": d}`. A turn is about a vertical
  axis, positive counterclockwise seen from above (front goes to port), and happens before the shift.
* `removeOpening` takes out a door, hull door or window and closes the walls. See "Doors and windows" below.
* `animateDoor` gives a swinging door or ramp its in-between steps. See "Animating a swinging door" below.
* `retexture` maps the faces of a hull, room or mesh again, each face by itself at one copy of the texture per 8 ft,
  lined up with the grid, as the importer maps its own faces. Use it when a texture streaks. `faces` lists face numbers
  as exported and `box` (`{"min": [x,y,z], "max": [x,y,z]}`) keeps faces whose middle is inside it; give both to
  require both, neither for every face. `"split": "bent"` first cuts every chosen quad whose halves differ by more
  than 2 degrees into two triangles, `"split": "all"` cuts every chosen quad, and `"none"` (the default) cuts none. A
  quad is mapped from one plane, so a bent one smears its second half; triangles are always flat. Splitting changes the
  face count, so later face numbers move. Palette slots, paint and glow are kept. Doors, windows and voids cannot be
  retextured. Export again after a split.
  **Streaks on a large hull:** seen on the Miranda saucer (2026-12). Its data was uniform and the quads were flat to
  well under a degree, yet a few patches drew as zigzag streaks along a quad's diagonal. Rebuilding the hull from its
  exported faces fixed most of it; `"split": "all"` on the rebuilt hull fixed the rest. So when a texture streaks,
  try `replace` with the exported faces and `"asExported": true`, then `retexture` with `"split": "all"`.
  **Wrapping methods.** With no `method`, `retexture` maps each face by itself as above. Give a `method` to use the
  designer's own texture tools on the chosen faces: `byFace`, `byFacing`, `edges`, `horizontal`, `vertical`
  (the Unwrap tool), `project`, `cylindrical` or `spherical`. Options, with the designer's defaults where it has them:
  `texture` (palette slot 0 to 14; omitted keeps each face's slot), `size` (feet per copy, 8 if omitted),
  `angle` (degrees, 2; byFacing only), `gridAlign` (true), `axis` (`"x"`, `"y"` default, `"z"`; the unwrap's
  alignment axis), `repeats` (copies around the equator, 10; cylindrical and spherical), and `grid`
  (`{"origin": [x,y,z], "rotate": {"x": 0, "y": 0, "z": 0}}` in degrees), the designer's grid plane. As in the designer,
  a cylinder is wrapped around the grid's X axis and a sphere around its Z axis, through the grid origin, and a
  projection runs along the grid's Z axis. Without an `origin` the grid sits at the middle of the chosen faces.
  `around` (`"x"`, `"y"` or `"z"`) is a shortcut that turns the grid so the cylinder or sphere goes around that axis
  of the ship; do not combine it with `grid.rotate`. `adjust` moves, turns and stretches the mapping afterwards, in
  texture copies: `{"move": [du, dv], "rotate": {"pivot": [u, v], "degrees": 15}, "stretch": {"base": [u, v],
  "scale": [sx, sy]}}`, applied in that order, and it may be given alone. `effect` (one of the face effect names,
  such as `powerPlant`) maps that surface effect with the same method instead of a texture. Any of these options
  without a `method` is refused. Use `faces` or `box` to wrap just part of a hull, such as the top of a saucer.
  A `"mapping"` may also be a list of such objects, applied in turn, and `"facing": "x"|"y"|"z"` keeps to faces looking mostly along that axis.
  A new shape in `parts` accepts the same options as `"mapping": {...}`, plus `"onlyTexture": slot` to wrap only the
  faces of one palette slot.
* `setVoid` changes a room void's `gravity` (`artificial`, `natural`, `zero`), `up`, `holdAccess` and `personnelAccess`
  (the same values as for a new `roomVoid`; give any of them, the rest stay as they are). It is refused on any other part.
* `replace` gives a room, mesh, hull or room void a new shape (to widen a void, send its exported vertices with the new size). See "Replacing a shape" below.
* `removeStop` takes one stop and its landing door off a turbo lift. See "Turbo lift stops" below.
* `delete` removes the part. Every part whose `associatedPart` is a deleted part must be deleted in the same file.

Locked parts, hidden parts and parts sealed by another architect cannot be changed.

## Cutting and attaching to existing parts

Name existing parts in a top-level `"refs"`, then use those names in `parts` wherever an ordinary import takes a name
given earlier with `"ref"`:

```json
{"format": "openshores-ai-import", "version": 1,
 "refs": {
   "lounge":   {"id": 4, "expect": {"type": "Room", "min": [-16,-12,0.5], "max": [16,12,11]}},
   "quarters": {"id": 6, "expect": {"type": "Room", "min": [-16,-34,0.5], "max": [16,-12,11]}}
 },
 "parts": [
   {"type": "door", "walls": ["lounge", "quarters"], "min": [6,-15,0.5], "max": [12,-11,9.5], "automatic": true}
 ]}
```

* `id` and `expect` follow the same rules as in `changes`. A file may use `refs`, `changes` or both; changes are made
  first, so a ref quotes the part as exported but the new parts see it as changed.
* Rooms and meshes serve as walls for doors, hull doors, windows and wall panels; hulls for hull doors and windows;
  room voids, berths, weapon parts and doors wherever a part asks for one by name. Other types cannot be referred to.
* Mind the order in `walls`: they are the two walls the box actually passes through, as in an ordinary import. A door
  between the wrong pair of rooms is refused as "could not be cut".
* A new opening may not overlap an existing door, hull door, window, wall panel, screen or decal.
* Give new doors and windows a `"group"` (the export shows each room's). It is not taken from the existing room, and
  without it the designer warns that the new void or window has no group.
* An existing wall that gets an opening keeps its id and the textures and paint of untouched faces. The faces the cut
  creates are mapped to the grid. The summary lists each wall cut, and the same single Undo restores it.
* As with any new door, add walk paths in the rooms ending where the door's own path ends, leading from the
  existing paths. Importing the same file twice is refused, because the new door would overlap the first.

## What does not follow a change

Apart from `removeOpening`, the importer changes only the parts named. Work out the rest from the export.

| Changing | Also deal with |
|---|---|
| Any part with linked parts (`associatedPart`) | Move or delete the linked parts too: a door's voids and walk path, a hull door's hull void, a berth's name plate |
| A door, hull door or window | The openings in the walls. Use `removeOpening`; see below |
| A room or hull | Its doors, windows, wall panels, decals and lights, and the room void inside it |
| Furniture | Whatever stands on or against it: station screens, berths, stools |
| A walk path, room void, ladder, stairs or lift | Crew routes. Paths join only where ends meet exactly |
| A hull's shape, or deleting it | Hull volume and system volumes |
| A station | The helm must face front; each berth, engineer position and bay has its own requirements |

New walk paths in a change file may join the paths already in the design (copy an end exactly from the export's
`segments`; ends within 2 ft are snapped). Every group of new paths must lead from an existing one. The importer does
not check routes broken by moving or deleting.

## Doors and windows

A door or window is a part set into a **hole cut in the walls**. `delete` and `move` leave the walls as they are, so
use `removeOpening` instead.

**Removing a door or window**

```json
{"op": "removeOpening", "id": 57, "expect": {"type": "Automatic Door", "min": [0,-14,0], "max": [12,0,9.5]}}
```

* The part goes, with everything linked to it (a door's voids and walk path, a hull door's hull void). Do not list those.
* Linings are removed and each hole is covered by a new face with the paint and texture of the wall beside it, the
  texture carried straight across. Seams may show as extra edges in the designer.
* Openings square to the axes in flat walls, and openings at a slant or with a ragged outline (a shuttle bay hull door
  in a sloping hull skin, a window in a slanted canopy, an airlock door) can be filled: the importer follows the way
  through, which is the normal of the fitting's biggest surface, takes out the wall faces that run along it and covers
  what is left. Where the old faces around a hole are not joined to each other (a pocket at the edge of a hull, or
  doubled faces), it may still refuse with "do not leave a clean ring of edges": then use Undo if the cut was the last
  change, or rebuild the walls (see below), which for a hull exported from the designer can simply replace it with its
  own exported faces. A `windowPane` is refused. Turbolift doors are removed with `removeStop` instead.
* Where two panes share one opening between two rooms, remove both in the same file.
* **Walk paths in the rooms that led to the door stay.** `delete` them or leave them only if they still lead somewhere.

**Moving a door or window**

One file does it: `removeOpening` the old one, name the walls in `"refs"` (quoting them as exported), add the new
`door`, `hullDoor` or `window` in `parts`, `delete` the walk paths that led to the old doorway and add paths to the
new one. A moved door is a new part: set its `group`, `texture` and `automatic` again, and redo any change made to
the old one, such as paint or animation.

```json
{"format": "openshores-ai-import", "version": 1,
 "changes": [
   {"op": "removeOpening", "id": 57, "expect": {"type": "Automatic Door", "min": [0,-14,0], "max": [12,0,9.5]}},
   {"op": "delete", "id": 52, "expect": {"type": "Walk Path", "min": [0,-9,2.14], "max": [9,-9,2.14]}}
 ],
 "refs": {"lounge": {"id": 36, "expect": {...}}, "quarters": {"id": 38, "expect": {...}}},
 "parts": [
   {"type": "door", "group": "Lounge", "walls": ["lounge","quarters"], "min": [-12,-15,0.5], "max": [-6,-11,9.5]},
   {"type": "walkPath", "from": [0,-9,2.14], "to": [-9,-9,2.14]}
 ]}
```

**When a hole cannot be filled automatically**, delete the door or window, its linked parts and each wall part it is
set in, then add replacement walls and every opening they need, as in an ordinary import. Tell the user this rebuilds
walls, and propose it before writing the file.

## Animating a swinging door

```json
{"op": "animateDoor", "id": 55, "expect": {"type": "Hull Door", "min": [...], "max": [...]}, "steps": 4}
```

* For a door or hull door that **already has surfaces in both its Closed and Open states**, where the open shape is the
  closed one swung about a hinge parallel to x, y or z: a drop ramp, a hatch lid, a hinged door.
* The importer finds the hinge and angle and adds `steps` shapes in between (1 to 9, 4 if left out), keeping paint and
  textures. The Closed and Open states, voids, walk paths and barriers are left as they are.
* It is refused if the open state is empty (as for a newly imported door), the door slides or changes shape, or it
  already has in-between steps with surfaces.
* `expect` quotes the door as exported, in whatever state it was showing.

## Turbo lift stops

A lift part in the export lists its `stops` (each a `name` and the car's `offset` from where it was drawn, and a `turn` if the car turns there) and `atStop`.
Each landing door shows its stop as `door.stop`.

**Removing a stop**

```json
{"op": "removeStop", "id": 28, "expect": {"type": "Turbo Lift", "min": [7.6,-4,0.5], "max": [17,6,10]}, "stop": "Deck 2"}
```

The lift loses the stop, and its landing door goes with that door's void and path. The hole in the landing wall is
filled as for `removeOpening`; the car keeps its doorway.

**Adding a stop**: name the lift and the landing room in `"refs"`, and add to `parts`:

```json
{"type": "liftStop", "lift": "lift", "name": "Deck 3", "offset": [0,0,21], "landing": "loft", "group": "Loft"}
```

* `offset` is measured like those in the export. The car's doorway at that offset must pass into the landing room's
  wall, with the room's floor level with the bottom of the doorway, exactly as for a stop of a new `turboLift`.
* `"turn": 90` (0, 90, 180 or 270, counterclockwise seen from above) turns the car about the middle of where it was drawn
  before the move, so its doorway can face another way at that stop. The doorway and landing wall are checked where the
  opening ends up. To change an existing stop's turn, `removeStop` it and add it again with `liftStop`.
* `texture` and `automatic` set the landing door, as for a new lift.
* Add walk paths on that deck ending where the landing door's path ends; the lift joins that path to the rest.

**Moving, renaming or rebuilding a stop**: `removeStop` and `liftStop` in one file. A lift must keep at least two stops.
The landing door is a new part, so its paint and other hand edits are redone. If the lift was showing the removed stop,
it shows another afterwards.

## Replacing a shape

```json
{"op": "replace", "id": 15, "expect": {"type": "Mesh", "min": [...], "max": [...]},
 "shape": {"vertices": [...], "faces": [{"v": [0,1,2,3], "texture": 2, "paint": "#8a2a2a"}]}}
```

* `shape` is written like an imported `room`, `mesh`, `hull` or `roomVoid` (the kind of the part), with the same winding rules.
  A room void keeps its gravity and its link to the room or door it belongs to, so widening one needs no new association.
  The part keeps its id, name, group and links. All old faces, paint and openings are lost, so give them again.
* A door or window set in the old shape may stay if the new shape keeps its hole: the surfaces around the opening
  (95% of their area within half a foot of the fitting) must still be there, as when `shape` is the exported faces
  with `"asExported": true`. Slanted and shaped openings are fine this way. A shape that closes the hole is refused;
  take that door or window out with `removeOpening` in the same file, and cut a new one into the new shape by naming it
  in `"refs"` (quoting it as exported).
* Give each face its exported `uv` to keep its texture positions. A `retexture` of the same part in the same file is
  applied to the new shape after the replacement.
* A cut that cannot be made says which rule failed (the box does not pass through a wall, reaches an end of the box,
  swallows another part, leaves too thin a piece).
* A console, berth, screen, panel or decal must keep the surface it lies against, or be deleted in the same file.
* Voids, walk paths, lights, furniture and hull volume do not follow. Check them.

## When an edit is refused

Nothing is applied when a file is refused, and only the first problem is reported, so expect to fix and retry. Do not
work around a lock or seal. Tell the user before using any workaround that rebuilds walls or deletes something.

| The message says | Workaround |
|---|---|
| does not match where the part is now / expects a "…" but the part is a "…" / not in the design | Export again and take every id, type and extent from the new export. A file already applied is refused this way |
| is linked to … Delete it as well | `delete` the linked part too, or use `removeOpening` for a door, which takes them itself |
| goes with a removed opening, but is locked, hidden or also changed | Drop your other change to that part, or ask the user to unlock or show it |
| names a locked or hidden part / is set in … which is locked or hidden | Ask the user to unlock and show it, then export again |
| sealed by another architect | Leave it alone. Design around it |
| has linings … that do not leave a clean ring of edges / has no hole in any wall that this can recognize | Rebuild the walls: see "Rebuilding around an opening that cannot be filled" |
| shares its opening with … remove that as well | Add a `removeOpening` for that part in the same file. If that one is refused too, rebuild the walls |
| has linings running further than a doorway should | Rebuild the walls |
| has no surfaces to show where its opening is | Ask the user to set the door to its closed state, then export again |
| names a turbolift door; use removeStop on its lift | `removeStop` the stop the door belongs to (`door.stop` in the export) |
| would be left with fewer than two stops | Add a `liftStop` in the same file, or `delete` the lift, its landing doors and their linked parts |
| closes the opening that … is set in | Keep the hole in `shape` (copy the exported faces around it), or `removeOpening` that door or window in the same file (or rebuild as below) and cut it again in `parts` |
| would leave … without the surface it is on | Keep a face where the fitting touches, or `delete` the fitting and add it again against the new shape (berth names, panels and decals through `refs`) |
| replaces a part that the file also changes or deletes | Put everything into `shape` (position, textures, paint) and drop the other change |
| open shape is not its closed shape swung about one hinge / slides, or does not move | Only swinging doors can be animated. Ask the user to add the in-between states in the designer |
| needs a door with shapes in both its closed and its open state | The user must first give the open state its shape in the designer |
| already has in-between steps | Leave it, or ask the user to delete those states first |
| can only replace the shape of a room, mesh, hull or room void | `delete` the part and its linked parts, and add a new one |
| has a bad "shape" | Fix it by the rules for imported shapes: flat convex faces of 3 or 4 corners, closed solid for a hull |
| would cut into the existing … | Move the new opening, or `removeOpening` / `delete` what is in the way in the same file |
| could not be cut | Check that `walls` names the two walls the box really passes through, that it goes completely through both, starts at floor level (doors) and stays clear of floor, ceiling and corners |
| "refs" cannot name a … | Only rooms, meshes, hulls, room voids, berths, weapon stations and doors can be referred to. Add a new part instead |
| walk paths are not one network | Make each group of new paths start exactly on an end of an existing path (copy it from the export) |
| changes nothing | The part is already so, or cannot be changed that way. Remove that change |
| cannot repaint a void or a path | Remove that change; players never see them |
| only available in the offline designer | Ask the user to open the design offline |

### Rebuilding around an opening that cannot be filled

For a slanted canopy window and the like. The walls it sits in get their shapes again without the hole, keeping their
ids. In one file:

1. List the walls the opening passes through, and every other door and window in those walls.
2. `delete` the opening that cannot be filled, and its linked parts.
3. `removeOpening` every other door and window in those walls. This also closes their holes in neighboring walls,
   which is needed before they can be cut again.
4. `replace` each wall from step 1 with its whole shape, without any holes or linings. The export shows the cut faces:
   work out the plain shape from them, or use the file the ship was first imported from if it still matches.
5. Name those walls, and the neighbors, in `"refs"` (quoting them as exported). In `parts`, cut every door and window
   again, including the one you wanted to change. Restore their groups, textures and settings.
6. Check walk paths, then fittings, voids and lights on the rebuilt walls.

This was tested on the Linux harness with `examples/canopy-ship.json`, cutting every opening including the canopy
window again after replacing the bridge room and hull, with one Undo reversing it. If the plain
shape cannot be worked out reliably from the export, ask the user to make the change in the designer instead.

## Not yet possible

* Filling openings whose surrounding faces are not joined to one another (a pocket at the edge of a hull).
* Replacing the shape of anything but rooms, meshes and hulls.

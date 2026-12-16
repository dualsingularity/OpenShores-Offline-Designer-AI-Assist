# AI assistance in the spacecraft designer

* **File → Export for AI** writes the open design as JSON. Hull volume is current in the export without refreshing obstructions first.
  `performance` holds the designer's own figures and its errors and warnings (see Sizing system volumes).
  The format is described in `export-format.md`.
* **File → Import AI Changes** (offline designer only) adds new parts, and repaints, moves, retextures or deletes existing ones.
  One Undo reverses all the part changes of an import. Read `editing.md` before writing changes.

Changes to original OpenShores files are listed in `core-edits.md`.

## Beta kit for a chat assistant

`python3 docs/ai/beta-kit/make-kit.py` builds a zip to use with any chat assistant that accepts uploads; see
`beta-kit/START-HERE.md`. The kit's reference is built from this file and others, so rebuild it after changing them.

## Import format, version 1

```json
{"format": "openshores-ai-import", "version": 1,
 "parts": [{"type": "hull", "group": "optional",
            "vertices": [[0,0,0], [10,0,0], [0,10,0], [0,0,10]],
            "faces": [{"v": [0,2,1], "texture": 0}, {"v": [0,1,3], "texture": 0},
                      {"v": [1,2,3], "texture": 0}, {"v": [2,0,3], "texture": 0}]}]}
```

* Coordinates are design coordinates in feet: +x right (starboard), +y front, +z up.
* Faces are flat, convex triangles or quads.
* `hull` and `roomVoid`: one closed solid with consistently wound faces (a room void has at most 64).
* `mesh`: visible geometry such as floors and walls. Wind each face counter-clockwise as seen from its visible side.
* Room voids are never textured. They get artificial gravity with real +Z up unless the part sets
  `"gravity"` (`artificial`, `natural` or `zero`) or `"up": [x,y,z]`.
  A room void also takes `"holdAccess"` (which hold a person inside it can reach: `inaccessible`, `armory`, `bar`, `feeder`,
  `fuelCoupling`, `garage` (also written `vehicleBay`), `hold`, `pantry`, `pharmacy` or `wardrobe`; default `inaccessible`) and `"personnelAccess"`
  (`"everyone"`, the default, or a list of `officers` (also written `command`), `crew`, `troops` and `passengers` who may enter it; the captain always may, as the designer says). The voids a door,
  hatch or lift makes take the same options from their own part. Export for AI shows both on every room void.
* **Room roles and hold access.** The game decides what kind of room an avatar is standing in from the room void's
  `holdAccess`, so a room only counts as a sick bay, armory and so on if its void is set to match. Set `holdAccess` on
  the room void of every room with one of these roles, and leave `inaccessible` (a corridor or ordinary room) for the rest:

  | The room is a | `holdAccess` | The game treats the room as |
  |---|---|---|
  | corridor, or any room with no special role | `inaccessible` | corridor |
  | armory, weapons locker | `armory` | barracks |
  | bar, lounge | `bar` | lounge |
  | brig, prison cells | `feeder` | brig |
  | engine room, fuel coupling | `fuelCoupling` | engine room |
  | garage, vehicle bay, hangar for vehicles | `garage` | vehicle bay |
  | cargo hold | `hold` | hold |
  | pantry, galley, kitchen | `pantry` | galley |
  | sick bay, medical bay, pharmacy | `pharmacy` | sick bay |
  | stateroom, cabin with a wardrobe | `wardrobe` | stateroom |

  The mapping is from the game's code. Rooms with no hold access of their own (bridge, sensor room, shield room,
  transporter room, weapon bay, crew cabin) stay `inaccessible`. The game does not set `personnelAccess` from a room's
  role; leave it at `everyone` unless the person asks to restrict a room (for example officers only), and then say what
  you restricted. A door's passage void is not a room: leave the door's own `holdAccess` alone.
* `walkPath`: `{"type": "walkPath", "from": [x,y,z], "to": [x,y,z]}`. Put both ends inside a room void.
* Keep room voids about 1.64 ft (0.5 m) inside walls. The bottom of the void is what characters stand on, so make
  it level with the visible floor.
* Raised deck: a void's floor may ramp up to a higher level part (and the room floor with it). Stations may stand on
  any level part. Doors still need the bottom of both rooms level, so start the ramp inside the room, past the door,
  and keep windows in wall segments the ramp's breaks do not split. See `examples/fitted-bridge-ship.json`.
* Walk paths are used by NPCs only. Put them 1.64 ft (0.5 m) above the floor.
* `room`: interior walls that a door can cut. (A `hull` takes a `"ref"` too, for hull doors.) Wound like a `mesh`. Give it a `"ref"` name.
* `door`: `{"type": "door", "walls": ["Aft", "Fore"], "min": [-3,-0.5,0.5], "max": [3,0.5,8.5], "automatic": true}`.
  `walls` names two rooms listed earlier. The box covers the doorway through both walls, with its bottom level with
  both floors. It is at least 5 ft wide, 6 ft high, and 4 ft thick at most. A box 8 ft high gives comfortable headroom. The importer leaves a 0.2 ft sill, cuts the
  rooms with the designer's jig cut, and links a room void and walk path to the door's open state. Rooms are new
  parts in the same file, or existing parts named in `"refs"` (see [editing.md](editing.md)).
* The door's open state is empty, as the jig cut leaves it, so an open door disappears. Animate it in the designer; once a
  swinging door has an open shape, an `animateDoor` change ([editing.md](editing.md)) can add the steps between.
* `hullDoor`: like `door`, but `walls` names a room and then a hull that has a `"ref"`:
  `{"type": "hullDoor", "walls": ["Aft", "Hull"], "min": [7.5,-11,0.5], "max": [10.5,-5,8.5]}`. The box starts inside
  the room wall and ends outside the hull. The importer adds a room void, hull void and walk path linked to the open
  state, and marks the door as a hull door. The room's NPC path should end 3 ft inside the middle of the door (less
  half its depth). See `examples/hull-door.json`.
  `door` and `hullDoor` also take `"through": "x"|"y"` with an `"outline": [[across,z], ...]`: 3 to 64 corners in order round
  the doorway, either way, for any doorway shape, including inward corners (it may not cross itself). `min` and `max` then
  only matter along the way through. The bottom edge must be level, at floor height; the door starts 0.2 ft above it, as
  a plain door does. The jig, the room void, the hull void and the walk path follow the shape; the voids are drawn in from the
  sides by the usual amount. See `examples/hull-door-tapered.json`.
* `window`: `{"type": "window", "walls": ["Fore", "Hull"], "through": "x", "min": [-10.5,4,3.5], "max": [-7.5,10,7]}`.
  `walls` names a room, then a hull or another room. The box is a window jig passing along `through` (`x`, `y` or `z`),
  cut with the designer's jig cut. Keep it inside the room's wall, clear of floor, ceiling and corners. A room and hull
  get one pane at the hull; two rooms get a pane each. See `examples/windows.json`.
  Optional `"outline": [[a,b],[a,b],[a,b],[a,b]]` makes a four-cornered opening instead of a rectangle, for tapered
  faces such as the angled strips beside a canopy. The pairs go round the opening along the two axes other than
  `through` (for `z`: x,y); `min` and `max` then only matter along `through`. See `examples/fitted-bridge-ship.json`.
* `window` with an outline of any shape: `{"type": "window", "walls": ["Cockpit", "Hull"], "corners": [[x,y,z], ...]}`,
  in place of `through`, `min`, `max` and `outline`. Give 3 to 64 corners in order round the opening, either way,
  all in one plane, which may be slanted any way; usually the plane of the hull face. The outline may have inward
  corners but may not cross itself. The jig reaches `"depth"` feet behind the plane, into the ship (default 2.5), and
  `"out"` feet in front (default 0.5), each at most 12. Both walls must lie within that reach behind the whole outline,
  so keep it inside both. Which way is into the ship is taken from the middle of the first wall's room. The result is
  cut like any other window: one pane at the hull, or one in each of two rooms.
* `windowPane`: window glass given face by face, for shapes a jig cannot make, such as domes and wrapped canopies:
  `{"type": "windowPane", "vertices": [...], "faces": [...]}`, written like a `mesh`. `"opacity"` defaults to 0.25.
  The glass is seen from both sides unless `"oneSided": true`. **It cuts nothing.** The walls behind it need their
  openings already: give the hull and room as faces with the openings left out, with `"open": true` on the hull,
  which lets a hull have open edges. Fill each gap exactly, sharing its corners, and close the space between the room
  opening and the hull opening with lining faces on the hull part, as the jig does. A gap left unfilled is a hole in
  the ship, and the importer does not look for one; ask the user to inspect it in the designer.
* Shapes copied from an export: add `"asExported": true` to a `hull`, `room`, `mesh` or `windowPane` whose
  `vertices` and `faces` are copied from an export file (also in a `replace` `shape`). The importer turns the winding
  round, splits long faces into their triangles, merges points less than 0.05 ft apart and drops faces without area.
  It also splits a quad that is not flat, drops a face that only repeats part of a larger one in the same plane, and
  splits a quad along its other diagonal where its edges clash with a neighbor's, so a design the designer itself
  made (which can hold such faces) imports as it was exported.
  Keep each face's `v`, `texture`, `paint` and `uv` (a `[u, v]` pair per corner, in the order of `v`): with `uv` the
  texture positions are kept, as they are when a door or window cut makes new faces on that part; without it the
  faces get the default 8 ft mapping. A cut hull also needs
  `"open": true`.
* NPC walk paths in the two rooms should end 3 ft beyond the middle of the wall (plus half its thickness), where the
  door's own path ends. See `examples/two-rooms-door.json`.
* `console`: `{"type": "console", "station": "helm", "at": [0,7,0.5], "look": [0,1,0]}`: a swivel console with its
  chair. `station` is `helm`, `navigator`, `command` or `engineer` (`"ftl": "none"` for a spacecraft that is not a starship). An engineer console
  provides a level 1 warp FTL drive. `at` is the swivel point on the floor (the room void's bottom).
  `look` is level, default front; a helm must face front. The footprint, about 3.3 ft wide, 2 ft behind `at` and 3.6 ft
  ahead of it, must fit inside a room void listed earlier. See `examples/helm.json`.
* `station`: a desk station on furniture of **any design**. Make the desk, console bank, stool and so on from `mesh`
  parts in any shape and color, listed first, then say where the operator sits and where the screen goes:
  `{"type": "station", "station": "helm", "at": [0,5,0.5], "look": [0,1,0],
  "screen": {"bottom": [0,7.95,3.4], "top": [0,7.95,4.85], "width": 2.8}}`.
  `bottom` and `top` are the middles of the screen's near and far edges; it may be upright, sloped or flat.
  Requirements: a mesh face lies parallel, up to 0.3 ft behind the whole screen; the screen is square to `look`, its
  middle 1 to 5 ft ahead of the seat, at most 1 ft to a side, 0.8 to 5.5 ft up, and visible from the seat; the seat
  and screen stand on a room floor clear of other stations. The shape of the furniture is not checked, so leave room
  for the operator's legs. See `examples/custom-desk.json`.
* `deskStation`: a ready-made sample desk for when the user has no design in mind. Same fields as `console`. Makes a screen laid on a sloped desk (4 ft wide, 3 ft high) with a stool.
  `at` is the stool, on the floor; the desk's back is 3.2 ft ahead of it. See `examples/desk-station.json`.
  Mesh and hull faces may also take `"paint": "#rrggbb"`.
* `panel`: a service panel on a wall: `{"type": "panel", "system": "powerPlant", "center": [3,-14,4.9],
  "facing": [0,1,0]}`. `system` is `ftlDrive` (needs an engineer console or station listed earlier),
  `maneuverDrive`, `powerPlant`, `capacitor` or `lifeSupport`. `center` is on a room
  or mesh face listed earlier, usually about 4.4 ft above the floor; `facing` points out of the wall. `width` and
  `height` default to 3 ft. The panel must be wholly on the wall, with room to stand 2 ft in front and clear of doors.
* `systems` (top level, beside `parts`): hull volumes in cubic meters for `maneuverDrive`, `powerPlant`, `capacitor`,
  `fuel`, `lifeSupport`, `hold` and `ftlDrive`. Unnamed volumes are kept and the rest of the hull goes to skeleton. Propose figures
  to the user before using them. Undo removes imported parts but not these volumes; change them in design properties.
  Give the design a name in the designer. See `examples/engine-room.json`.
* `structure` (top level): `starship` or `spacecraft`. A starship needs an engineer console, FTL drive volume and a
  big enough capacitor, and so a big enough hull: FTL needs grow slowly with hull size, so small hulls cannot carry
  them. At about 1,650 cubic meters, FTL 390 and capacitor 460 work. See `examples/starship.json`.
* How the ship looks is up to the user. The techniques below are for when their design calls for them.
* Openings: keep walls flat where doors and windows pass through. Hull parts may be added to one another, and each
  adds volume.
* Windows in a stepped or flat-fronted bridge need flat, upright faces, with anything outside below the sill. Preview
  starts at the helm. Example: `examples/bridge-ship.json`.
* Sloped windows: slope the room's front wall parallel to the hull face, about 1 ft inside it, and cut with a window
  `"through": "z"` that passes through both slopes. The pane takes the hull's shape. Keep the rear and side walls the
  door or window cuts as single faces, and keep anything ahead below the seated eye. Examples:
  `examples/canopy-ship.json`, `examples/full-canopy-ship.json` (several panes with frames between).
* Other examples of technique: `examples/refit-ship.json` moves a room aft and adds a section between rooms;
  `examples/nacelle-ship.json` adds extra hull parts; `examples/fitted-bridge-ship.json` fits a room and windows
  inside an unchanged hull.
* A ship with no helm starts preview at the design origin, as in `main`, which may leave the player below the floor.
* `texture` is a palette slot, 0 to 14. Textures repeat every 8 ft, upright on walls and aligned front to back on floors and ceilings. After doors and windows are cut, the importer maps
  every visible face again, so cut pieces and linings are not smeared; linings use slot 0. Window panes get a plain
  tint with no pattern unless `glassTexture` is set.

See `examples/simple-hull.json`, and `examples/cockpit.json` for a hull with a room inside.

See `build-notes.md` for cautions and finishing details a particular ship may need.

## Inside and outside the hull

* A `mesh` must be inside a `hull`. The designer allows a small margin, so detail within about 1 ft of the hull
  usually passes; anything standing farther out does not. The importer refuses such a file and lists the parts.
* Anything solid that stands out (trim, bumpers, fins, mirrors, signs, roof boxes) is a `hull` part: closed, one
  solid, at least 1 cubic foot. Thicken thin pieces, preferably into the hull where it cannot be seen. They add hull
  volume.
* +x is the ship's right (starboard) and -x its left (port), seen facing forward, as the designer's grid labels them. Check anything the user calls left
  or right.

## Other parts

Every part may take `"group"`. "Listed earlier" means earlier in `parts`, or already in the design and named in
`"refs"` where a name is asked for.

### Faces, textures and colors

* A face of a `hull`, `mesh` or `room` takes `v`, `texture` (palette slot 0 to 14), `paint` (`"#rrggbb"`),
  `selfIllumination` (0 to 1), `fit` (`true`: one copy of the texture covers the face) and `effect`: `ftl1` to `ftl4`,
  `lifeSupport`, `maneuverDrive`, `powerPlant`, `sensor`, `shield`, `capacitor`, `hullFtl`, `transporterPad1` to
  `transporterPad10`, `weapon1` to `weapon10`.
* Texture transparency is all or nothing: a pixel of a `png` is either fully opaque (alpha 255) or fully clear (0).
  Partial alpha does not work.
* Top level `palette`: `{"3": {"library": "Wall Metal"}, "4": {"name": "deck", "png": "<base64>"}}`. Pictures are PNG,
  up to 2048 x 2048 (the build's limit; larger pictures are refused, and a design's compressed size is limited to 14 MB). `glassTexture` (a slot) gives window panes that texture. `"hullWrap": "long"` runs hull textures
  in rows along the ship.
* Library texture names: Construction Zone, Concrete Heavy, Tarmac, Dirt Smooth, Cobblestone Light,
  Dirt Cracked Smooth, Rock Tan, Snow, Ice Moderate, Concrete Dark Moderate, Dirt Coarse, Dirt Gray, Dirt Heavy,
  Dirt Moderate, Pebbles, Rock Brown, Rock Brown Moderate, Rock Gray Coarse, Rock Gray Heavy, Rock Gray Moderate,
  Rock Gray Smooth, Rock Red Heavy, Rock Red Moderate, Rock Red Smooth, Sand, Lava, Sea Water, Supercooled Liquid,
  Tile White Diagonal, Tile White Square, Black Round Dots, Black Round Dots Big, Black Techno Gothic Tile,
  Wall Blue White, Brick Light, Brick Wall, Gold, Ceiling Metal, Concrete, Wall Concrete, Copper Tubes,
  Dirt Cracked Moderate, Dirt Rocky, Wall Gypsum, Tile Metal, Grass, Ice Smooth, Logs, Logs Rough, Marble Green Gold,
  Marble, Tile White Black, Magmium, Ceiling Gold, Ceiling Silver, Vulcium, Grill Metal Holes, Plate Metal Box,
  Plate Metal Squares, Plate Metal X, Metal Scratch Bumps, Metal Scratch Rust, Metal Tread, Marble Obsidian, OSB,
  Popcorn Ceiling Heavy, Popcorn Ceiling Light, Wall Red White, Sea Dark, Sea Light, Sea Medium, Shingles Shake,
  Shingles Asphalt, Stained Glass Abstract, Stained Glass Angels, Stained Glass Animals, Stained Glass Deity,
  Stained Glass Laborers, Stained Glass Sun Moon, Tile Stone, Tile Green Tan Triangles, Stucco Light, Stucco Heavy,
  Marble Tan, Shingles Terra Cotta, Artwork Thomas Cole 1.Savage, Artwork Thomas Cole 2.Pastoral,
  Artwork Thomas Cole 3.Consummation, Artwork Thomas Cole 4.Destruction, Artwork Thomas Cole 5.Desolation, Tile Jade,
  Grill Black, Grill Copper, Grill White, Wall Cargo, Knockdown, Wall Metal, Wall Pipes, Wood Bare, Tile Wood,
  Wood Lattice, Wood Planks Beams, Wood Siding Painted, Wood Siding, Tile Wood Rustic, Wall Wood Studs, Metal Brushed,
  Grill Black Oblong Holes, Plate Magmium Box, Plate Magmium Squares, Plate Magmium X, Plate Vulcium Box,
  Plate Vulcium Squares, Plate Vulcium X, Decals and Signs, Fabric, Stone, Plate Adamantine Box,
  Plate Adamantine Squares, Plate Adamantine X, Chain Link Fence, Sand Bags, Old Spacecraft, Old Building Wood,
  Old Building Lumber, Old Building Stone, Old Building Metal, Old Building Magmium, Old Building Vulcium.

### Stations

* `console` stations: `helm`, `navigator`, `command`, `engineer`, `sensor`, `shield`, `weapon`, `medic`,
  `transporter`, `powerRelay`. `station` and `deskStation` take all of them.
* `weapon` also needs `bay` (`energy`, `ballistic`, `launcher`, `deployment`, `tractorBeam`, `atmosphereCondenser`,
  `particleCollector`, `prospector`, `siphon`, `wildcatter`), `emit` (a point outside the hull it fires from), `volume`
  (whole cubic meters of its bay) and optionally `effect` (1 to 10) and a `ref` for its panel.
* `medic` also needs `patient`: `{"pose": "lie", "at": [x,y,z], "look": [0,1,0]}` (`lie`, `sit` or `stand`; `look` is
  toward the head). `unit` is `surgery`, `genetics` or `cybernetics`.
* `transporter` also needs `pads`, a list of floor points; `carries` is `personnel` or `vehicle`; `effect` 1 to 10.
* `panel` `system` may also be `sensor`, `shield`, or `weapon` with `"station": "<ref of the weapon station>"`.
* `systems` also takes `sensor`, `shield` and `cryoBerth`.

### People

* `{"type": "berth", "berth": "crew", "at": [x,y,z], "look": [0,1,0], "ref": "b1"}`: `captain`, `officer`, `crew`,
  `passenger` or `troop`. A flat marker: draw the bed as a `mesh`. Wholly inside a room void; stacked bunks need 2 ft.
* `{"type": "troopPost", "at", "look", "stance": "stand"}` (or `sit`) and `{"type": "podBay", "at", "look"}`: inside a
  room void. The game does not use pod bays yet.

### Fixed sizes

Berths, troop posts and pod bays cannot be resized, and each must lie wholly inside a room void. Width x length,
length along `look`: berth 3.3 x 6.6 ft; troop post 3.3 x 3.3 ft; pod bay 16.4 x 16.4 ft. Two berths end to end across
a cabin need 13.2 ft of room void plus any aisle.

### Moving between decks

Rooms named in `walls` and `landing` are room `ref`s. See `examples/stage2-decks-ship.json`.

* `{"type": "turboLift", "group": "Lift", "car": {"vertices": [...], "faces": [...]}, "void": {"vertices": [...],
  "faces": [...]}, "door": {"min", "max"}, "stops": [{"name": "Deck 1", "offset": [0,0,0], "landing": "Engineering"},
  {"name": "Deck 2", "offset": [0,0,10.5], "landing": "Quarters"}]}`: `car` is written like a `room` and `void` like a
  `roomVoid`, both where the car is drawn. The `door` box passes through the car wall and the landing wall, at least
  5 ft wide and 6 ft high. 2 to 16 stops; each landing floor is level with the bottom of the door at that offset.
  A stop may also have `"turn": 90` (0, 90, 180 or 270, counterclockwise seen from above): the car turns about the middle
  of where it was drawn, then moves by `offset`, so its door can face another way at that stop. The `door` box and the
  landing wall are where the opening ends up after that. Export shows `turn` on a stop that has one.
* `{"type": "stairs", "from": [x,y,z], "to": [x,y,z], "width": 5.4, "stepHeight": 0.75, "paint": "#7d838c"}`: visible
  steps and their walk path. The room void's floor must itself ramp from `from` to `to`; the steps do not carry anyone.
* `{"type": "hatch", "ref": "hatch", "walls": ["Below", "Above"], "min", "max", "switches": [[above], [below]]}`: a flat
  door through a ceiling and the floor above. At least 3 x 3 ft, the box no more than 4 ft thick.
* `{"type": "ladder", "bottom": [x,y,z], "top": [x,y,z], "facing": [0,-1,0], "hatch": "hatch"}`: for players. Crew often
  hang up on ladders, so give them stairs or a lift; `"crew": true` lets crew paths use it anyway.

### Barriers and hull voids

* `{"type": "barrier", "min", "max", "opacity": 0.35, "color": "#4fd0ff", "door": "<ref>", "when": "open"}`: an
  invisible blocker whose faces can also be walked on. `vertices` and `faces` may replace the box; `door` is optional.
  A barrier linked to a door may not keep the link after saving, so do not rely on one to block a doorway.
* `{"type": "hullVoid", "min", "max"}`: empty space outside or through the hull; takes `vertices`, `faces`, `door` and
  `when` as a barrier does.

### Outside

* `{"type": "turret", "weapon": "energy", "pivot", "gunPivot", "muzzle", "sight", "base": {"vertices", "faces"},
  "gun": {"vertices", "faces"}, "gunner": {"at": [seat on the floor], "screen": [point on a wall], "facing": [out of the
  wall], "width": 3, "height": 2}}`: `weapon` is `energy`, `ballistic` or `launcher`. `base` and `gun` are meshes
  outside the hull, the gun drawn pointing forward (+y). List the gunner's wall earlier. Optional `"axis": [x,y,z]`
  tilts the turret: the base swivels about that direction (default straight up `[0,0,1]`; `[0,0,-1]` hangs it under the
  hull; a slope's normal sits it on the slope), and the gun elevates toward it. Optional `"aim": [x,y,z]` is the way the
  gun points at rest, drawn that way in `gun` (default the bow `[0,1,0]`, taken across the axis); give one when the axis
  is nearly along the bow. Draw `base` and `gun` in their tilted places. Without `axis` the turret is as before.
* `{"type": "decal", "decal": "shipName", "center", "facing", "width": 16, "height": 2.4}`: `shipName`, `empireName`,
  `empireFlag` or `captainName`, flat on one surface listed earlier.
* `{"type": "lens", "lens": "nav", "color": "#ff2020", "vertices", "faces"}`: a lamp shaped like a mesh: `nav`,
  `strobe`, `beacon` or `light`.
* `{"type": "light", "at", "color": "#f4f8ff", "range": 600, "aim": [0,1,0]}`: a real light source; `range` 3 to 700,
  `aim` makes it a spot. A design holds only one.
* `{"type": "contrail", "at": [x,y,z]}`: where an exhaust trail comes from.

## Flight operations

Footprints are width x length along `look`. Every spot and launch pad must lie wholly inside one room void, and
parking spots, vehicle spots and launch pads must not overlap.

* `{"type": "parkingSpot", "vehicles": "space", "at": [x,y,z], "look": [0,1,0]}`: `at` is the middle, on the floor.
  space 39 x 56 ft, rocket 33 x 33 ft, ground 20 x 39 ft, water 39 x 79 ft. Rockets can also use space spots. The
  designer's spacecraft parking spot is not imported: it is about 238 ft square, and the code that uses it is for
  buildings.
* `{"type": "vehicleSpot", "vehicle": "Space Fighter F1", ...}`: about 5.4 ft square, for one kind of vehicle.
* `{"type": "itemSpot", "item": "Bread", "switch": "none", ...}`: about 2.2 ft square; `switch` none, on or off.
  Names are those in the designer's spot list.
* `{"type": "launcher", "at": [x,y,z], "look": [1,0,0], "exit": [x,y,z]}`: a 39 x 56 ft pad and the point outside
  the ship that vehicles are thrown to. A `hullDoor` that the straight line from the pad to `exit` passes through
  becomes its launch tube door, which opens for a launch. When closed it must block that line, so put `exit` high
  enough that the line clears the 0.2 ft door sill.
* `{"type": "landingSystem", "at": [x,y,z], "look": [0,-1,0], "length": 40, "width": 20}`: a recovery runway. `at` is
  its terminating end, usually inside the hangar, and it runs toward `look`. The game uses only that end and the
  direction, and its runway is always 1640 ft (500 m) long, so the part is drawn small; `length` and `width` change
  only how big it is in the designer. If you resize one by hand, keep the middle of the terminating edge where it is:
  scaling about the center moves where vehicles are caught.
* `{"type": "landingGear", "boxes": [{"min", "max", "paint"}], "pivot": [x,y,z], "axis": [1,0,0], "fold": -90,
  "steps": 4}`: one leg made of boxes, drawn extended. It swings `fold` degrees about the hinge to retract, with
  `steps` (0 to 9) shapes in between. The retracted shape is empty unless `"showRetracted": true`. Make one entry
  per leg. The extended legs set how high the ship sits.
  Every box is a solid of its own and needs at least 1 cubic foot. Boxes are the only shapes. Any outside detail that
  should swing with the gear, such as a sign or an arm, can be written as another `landingGear` entry with its own
  hinge and `"showRetracted": true`.

**Hangar and launch tube doors:** size them for the vehicles. Model sizes (width x length x height, ft):
Space Fighter F1 28 x 30 x 8, F2 26 x 28 x 8, Space Transport 37 x 27 x 8, Helicopter 17 x 24 x 8, Space Rocket
20 x 40 x 20. A door box 52 ft wide reaching 25 ft above the floor leaves about 7 ft each side of a transport and
clears a rocket.

See `examples/stage3-hangar-ship.json`.

## Sizing system volumes

Starting targets for quality 1 components, drawn from the stock spacecraft. Propose volumes to the user, who can
override any target.

| System | Target |
|---|---|
| Maneuver drive | Vertical acceleration of at least 30 m/s² (the designer warns below 10; stock ships have 25 to 65) |
| Power plant | Output covers idle draw with shields up; add an engineer station if power plant plus drive exceeds 100 m³ |
| FTL drive | About 5% above the volume needed to engage |
| Capacitor | At least 5% above the energy to engage FTL, two full shots of any energy weapon, and no designer warning |
| Fuel | About 7 days at idle, as the stock small ships; more for long range if the user wants it |
| Life support | At least 1 m³ per berth, with some spare |
| Sensor | Only with its station; size for the ship's role |
| Shield | At least 145 m³ or no shield station; more is recommended, especially with volume to spare (see below) |
| Hold | The cargo the user asks for |
| Framework (`skeleton`) | Whatever is left; tell the user when it is more than about 20% |

**Shields.** Each of the six sides must absorb at least one full bundle from the smallest worthwhile energy bay, two
beams (180 to 450 hp at quality 1). A quality 1 shield absorbs about 1.24 hp per side per m³:

* 145 m³ is the absolute minimum (180 hp). If it does not fit, recommend no shield and no shield station.
* 363 m³ absorbs that bundle's best hit; recommend it or more for combat ships and wherever volume is spare. A three
  beam bundle's best hit takes 544 m³, four beams 725 m³. A better powered attacker lands more shots in a row.
* The power plant should replace an emptied side (`shieldSideRefillTerajoules`) within 60 seconds on top of idle draw
  with shields up, and the capacitor should hold that much beyond what FTL and weapons need.

Check `shieldHpPerSide` in `performance`. These figures compare energy beams only.

Results depend on the ship's mass, so fixed percentages do not work: import, then **Export for AI** and read
`performance`, adjust, and show the user the final volumes and figures. `examples/stage3-hangar-ship.json` is a worked
example. The other test ships exercise features and are not tuned.

## Fittings

* `{"type": "statusPanel", "panel": "alert", "center": [x,y,z], "facing": [1,0,0]}`: a wall screen placed like a
  service `panel`. `panel` is alert (has the siren), lifeSupport (3 x 2 ft), mission or worldMap (8 x 4).
  * alert is just an indicator light, so shape it to suit the ship: `width` and `height` of 0.1 to 60 and 30 ft, such
    as a thin strip, or instead of `center`, `width` and `height` give four `corners` on the wall of any convex
    four-cornered shape, counter-clockwise from the front starting bottom left. Use as many as you like.
  * mission is filled with text laid out for a picture four times as wide as it is tall: 8 x 2 by default, and the
    height defaults to a quarter of the `width`. Keep that shape.
  * Others take `width` and `height` of 0.5 to 16 ft.
  * lifeSupport also needs `"room"`: the `ref` of a `roomVoid` listed earlier that has a `group`, which names the room
    it reports on.
* `{"type": "berthName", "berth": "b1", "center", "facing", "width": 2, "height": 0.5}`: the name plate of the
  `berth` with that `ref`.
* `{"type": "customDecal", "center", "facing", "width", "height", "texture": 10}`: one upright copy of a palette
  texture just off a wall or hull. Supply your own picture (up to 2048 x 2048 (the build's limit; larger pictures are refused, and a design's compressed size is limited to 14 MB)) in `palette`.
* `{"type": "camera", "at": [x,y,z]}`: a remote camera. The viewer looks around freely from that point, so keep it
  about 3 ft clear of surfaces. The controls are Remote Camera On/Off (Home) and Next (Page Up) at stations that offer
  them, such as the command station.
* `{"type": "gameTable", "at": [x,y,z], "look": [0,1,0]}`: the game draws the table and its four chairs itself, so add
  no furniture for it. Keep a 13 ft square clear around `at`, inside a room void.

See `examples/stage4-fittings-ship.json`.

## Examples

| File in `examples/` | Shows |
|---|---|
| `simple-hull`, `cockpit` | A bare hull; a hull with a room |
| `two-rooms-door`, `hull-door`, `windows` | Doors and windows |
| `helm`, `desk-station`, `custom-desk`, `engine-room`, `starship` | Consoles, desks, service panels, system volumes, FTL |
| `bridge-ship`, `canopy-ship`, `full-canopy-ship`, `fitted-bridge-ship` | Bridges and canopies |
| `refit-ship`, `nacelle-ship` | Reworking a layout; nacelles |
| `systems-ship`, `crew-ship`, `turret-ship` | Sensors and shields; berths; a turret |
| `finished-ship`, `textured-ship` | Paint, lamps, decals, contrails; textures |
| `stage1-stations-ship` | Weapon, medic, transporter and power relay stations, troop posts, pod bay |
| `stage3-hangar-ship` | Parking spots, vehicle and item spots, launcher and launch tube door, recovery runway, landing gear |
| `stage4-fittings-ship` | Status panels, game table, berth name plates, custom decals, remote cameras |
| `stage2-lift-only-ship`, `stage2-stairs-only-ship`, `stage2-ladder-only-ship`, `stage2-decks-ship` | Moving between decks, hatches, barriers, hull voids |

## Not imported yet

Changing existing parts, including replacing shapes and turbo lift stops, is covered in `editing.md`. Building parts, environment
voids, editing aids, the designer station and the spacecraft parking spot are left out.

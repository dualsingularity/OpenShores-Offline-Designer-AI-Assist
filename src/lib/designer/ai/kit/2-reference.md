# Reference

Contents: the import format, changing existing parts, the export format, and where stations go. Only some of the example files named here are included in `3-examples.md`: simple-hull, cockpit, two-rooms-door, hull-door, windows, custom-desk, engine-room, bridge-ship, stage1-stations-ship, stage2-decks-ship, stage3-hangar-ship, stage4-fittings-ship.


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
* A ship with no helm starts preview at the design origin, which may leave the player below the floor.
* `texture` is a palette slot, 0 to 14. Textures repeat every 8 ft, upright on walls and aligned front to back on floors and ceilings. After doors and windows are cut, the importer maps
  every visible face again, so cut pieces and linings are not smeared; linings use slot 0. Window panes get a plain
  tint with no pattern unless `glassTexture` is set.

See `examples/simple-hull.json`, and `examples/cockpit.json` for a hull with a room inside.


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

If the plain shape cannot be worked out reliably from the export, ask the person to make the change in the designer instead.

## Not yet possible

* Filling openings whose surrounding faces are not joined to one another (a pocket at the edge of a hull).
* Replacing the shape of anything but rooms, meshes and hulls.


# Export for AI: file format (version 2)

**File → Export for AI** writes the open design as JSON for an AI to read. It changes nothing in the design, and it
is **not** an import file. Units are feet; +x is right (starboard), +y front, +z up. Hull volume and related figures are worked out
on a temporary copy, so there is no need to use Refresh Obstructions first.

Custom palette pictures are embedded, so anyone given the file gets them too. A part sealed by another architect
appears only as `{"id", "sealed": true}`; ship totals in `volumes` and `performance` still count it.

## Ship

| Field | Meaning |
|---|---|
| `name`, `state` | Design name and state number |
| `structure` | hull, starship, spaceship (a spacecraft without FTL) or station |
| `landingOrientation`, `streamline` | As the designer words them |
| `extents` | `min` and `max` of the design |
| `volumes` | Cubic meters for each system; `skeleton` is unallocated framework |
| `performance` | The designer's figures: mass, acceleration, power, capacitor, fuel days, framework, FTL needs, shield strength, errors and warnings |
| `textures` | By palette slot (a face's `texture`): `library` name, or `width`, `height`, base64 `png`. Slots not listed show the hull material's standard texture |

## Parts

Every part has `id`, `type` (name), `typeId`, `name`, `group`, `omitted`, and `min`/`max` where it has extents. Fields
below appear only where they apply.

| Field | Meaning |
|---|---|
| `vertices`, `faces` | Shared points; each face has `v` (point numbers), `uv` (texture position of each), `texture`, and optionally `paint`, `opacity`, `selfIllumination`, `effect` (names as in import). A face with more than four points whose count divides by three is a run of triangles, three points each. Winding is the reverse of an import file's; see `asExported` in the import format |
| `gravity`, `up` | Room voids |
| `associatedPart`, `associatedState`, `associatedStateName` | A link to another part, such as a hull void to a door's Open state |
| `at`, `forward`, `up` | Where a floor or wall marker (console, berth, spot, camera and so on) stands and faces |
| `operator` | Stations and consoles: `at`, `facing`, and for desk stations `position` |
| `module` | Installed module |
| `servesSystem` | Service panels |
| `ftlDriveVolume` | The engineer position that owns an FTL drive |
| `bayVolume` | Weapon and similar bays. Energy bays add `beams`, `bundleDamage` [low, high] and `consecutiveFullShots` from this ship's capacitor |
| `emitPoint`, `pads` | Fire control emit point, transporter pads |
| `turret` | Pivots, axes, limits, muzzle and sight |
| `vehiclePark`, `vehicleExit` | Launchers |
| `terminatingEnd`, `direction` | Recovery systems: all that the game uses of the strip |
| `vehicle`, `item`, `switch` | Vehicle and item spots |
| `light` | `color`; bulbs add `at`, falloffs, `spot`, and for spots `direction` and cone cosines |
| `segments`, `joins` | Walk and ladder paths: each segment's `from` and `to` (`ladder`, `lift` and stops where used), and the ids of paths sharing an end point |
| `door` | `automatic`, `hullDoor`, `turboLiftDoor`, `initiallyLocked`, remote door kinds |
| `currentState`, `states` | Doors, lifts, landing gear, turrets: `faces` show the current state; each state lists its extents, if it has faces |
* A turbo lift also lists `stops` (`name`, the car's `offset` from where it was drawn, and `turn` in degrees when the car turns there) and `atStop`; a landing door's
  `door.stop` names its stop.


# Station placement

Stations go where the user wants them. This page covers only what a station needs in order to work.

## The bridge

A bridge can be practically anywhere in the hull. **It always faces forward** (+y in designer coordinates). Do not
turn it to suit the room's shape.

If the user has not said where the bridge goes, ask. For a helm, use `"look": [0, 1, 0]`.

## Two kinds of station

* **Swivel console** (with its own chair): can simply stand on the floor.
* **Desk station** (a screen and operator position): needs a desk mesh designed to carry it. The desk's shape, size
  and colors are the user's choice; what matters is the layout: seat on the floor, screen ahead of it and lying on the
  furniture. Ready-made desks and samples are not templates to copy. Placed alone it is only a small panel floating in
  the air.

## What is generally expected where

| Room | Stations generally expected |
|---|---|
| Bridge, CIC or cockpit, anywhere in the hull | Helm, navigator, sensor and command stations or consoles; fire control; shield station on a large ship |
| Engine room | Service panels: power plant, capacitor, maneuver drive, FTL drive, life support, sensor, shield, weapon; engineer station; power relay console |
| Captain's cabin | Captain berth |
| Crew, officer and troop quarters or cabins | Matching berths |
| Staterooms | Passenger berths |
| Sick bay | Medic station |
| Transporter room | Transporter console or station |

This is about function, not appearance, and the user's own layout comes first.

* **Helm and navigator:** placing these correctly matters. Put them in the bridge or cockpit, wherever that is, facing
  forward (+y), on the room floor with a clear screen and a way to walk to them. If the user wants them elsewhere,
  confirm that first.
* **Engineer:** an engineer *console* often sits on the bridge and an engineer *station* in the engine room. A large
  ship can have both.
* **Service panels:** keep them together where practical.
* **Small ships** need not have separate rooms; nearly everything can share the bridge.

## Before placing a station

1. Identify the room by its group name or the user's description.
2. If the room it is generally expected in does not exist, or it is not clear where it belongs, say so and ask.
3. Check that the operator stands inside a room void, clear of doors, doorways and other stations, and can walk there.
4. Leave room to stand in front of each service panel.

## What the importer checks

`README.md` lists the stations and panels it can make. It checks that a station stands on a room floor, inside the
room, without overlapping another station, and that a helm faces forward. It does **not** check clearance from doors
or furniture.

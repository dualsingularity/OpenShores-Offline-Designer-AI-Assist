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

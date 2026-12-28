# Changing a class or an array

For anyone building a fork on this source. Adding a member to a class, resizing an array or
reordering members is safe in most of the code: it uses member names, `sizeof`, `offsetof` and
`ARRAY_SIZE`, so it follows the change when you rebuild. This page lists what doesn't.

None of these is a fault in the game as shipped. They are left as they are because the
natural form changes another function's bytes, because the layout is part of a format, or
because the original was written that way.

A build with changed classes has been played. It had extra members in 14 of the main
classes, among them `ObjectClass`, `TechnoClass`, `BuildingClass`, `HouseClass`, `CellClass`
and `RulesClass`, and a third entry in `DoInfoStruct`'s `Sounds`. The only other change it
needed was a new `ExpectedGameVersion`. Under Proton it played two skirmishes to the score
screen, and a game saved partway through one of them loaded again. The campaign,
multiplayer and a third sound actually playing haven't been tested.

## Formats that follow the class

These compile and run after a change, but stop working with files or players from before it.

- **Saved games.** `AbstractClass::Save` and `Load` write and read each object as raw memory,
  `Fetch_Object_Size()` bytes at a time. `RulesClass`, `ScenarioClass`, the map and the
  sidebar are stored whole too. Any new, removed, resized or moved member changes the save
  format. A new member that holds a pointer also needs a `Swizzle_Pointer` call in its class's
  `Load`. Change `ExpectedGameVersion` (`src/saveload.cpp`) with the layout, so the load
  screen leaves older saves out of its list.
- **Network events.** `EventClass` is sent as raw bytes. `EventClass::EventLength`
  (`src/event.cpp`) gives each event's data length, by position:
  - a new event needs an entry in the same place as in the `EventType` enum;
  - add it just before `LAST_EVENT`, so the existing events keep their numbers;
  - `EventLength` holds an `unsigned char`, so no event can carry more than 255 bytes of
    fixed data;
  - `DataBuffer[104]` sets the size of the data union. An event larger than that makes every
    event bigger in memory.
- **Lobby packets.** `GlobalPacketType` (`include/session.h`) is sent whole, or as its header
  and one arm of its union. Everyone in a game needs the same version of it. Its commands
  are split between the `NetCommandType` enum and `include/ra2enums.h`, so give a new one a
  number that neither uses.
- **Map files.** `MapClass::Write_Binary_5` and `Read_Binary_5` store four `CellClass` members
  at their own size: `ITType`, `SubTile`, `Height` and `IsIceGrowthAllowed`. Resizing one of
  them makes every existing map unreadable.

## Members read as an array

Keep these members next to each other and in the same order.

| Where | Code that depends on it | What it assumes |
|---|---|---|
| `Rect` | `Tactical::Render_Tiles`, `Tactical::Render_Tile_Shadows`, `Draw_Interface_Borders` | `Width` and `Height` follow `X` and `Y`, so the pair can be set as one `Point2D`. |
| The nine `_Sym…` pointers, `src/facing.cpp` | `Dump_Exception_Info` | The linker keeps them in the order they are declared. |

## Offsets and sizes written as numbers

Change the number with the layout; the compiler won't warn you.

- **Packet-router events.** `MegaFrameInfo` and `PacketTiming` (`src/queue.cpp`) are laid over
  an event's data, up to eight at a time. Their totals are written as `104` and `64` in
  `EventLength`, and `104` again as the length of `DataBuffer`.
- **Owner-drawn windows.** `WinData`'s constructor (`src/ownrdraw.cpp`) clears the whole object
  with `memset`, so it can't take a member that has a constructor or virtual functions.
- **Dialog start-up data.** `OwnerDraw::Begin_Dialog` (`src/ownrdraw.cpp`) passes an unnamed struct,
  and the dialog procedures in `src/wonline.cpp` and `src/worlddom.cpp` read its second
  member as `((int *)lparam)[1]` or `((LONG *)lparam)[1]`.
- **Lobby check boxes.** `ReadinessDialogState` (`src/wonline.cpp`) reads bytes before its
  `Checked` array on purpose. Keep its three members together and in order.
- **Co-op map names.** `src/coopcamp.cpp` steps through its name table with `260`, `0x104` and
  `0x30c` (three names).
- **Assembly.** `src/ra2asm/cell.asm` holds offsets into `ABuffer` and `Rect`, and
  `src/ra2asm/convert.asm` holds offsets into `BlitTransLucent50`.

## One type, three descriptions

`AudioChannel` is described separately in `include/audchan.h`, `include/auddsnd.h` and
`src/wpaudio/audplay.cpp`. Make the same change in each.

## The player limit

`MAX_PLAYERS` is 8, but many loops and arrays still say `8`. Changing the constant alone is
not enough.

# Animation sets for the player

Give your character other animations with some weapons and not with others, in first person, third person or both. No
plugin or script is needed: the game picks the sets when your equipment changes.

A set is a folder in `Data\Meshes\Characters\PlayerAnims`, loose or in an MO2 mod:

    PlayerAnims\DualWield\set.ini
    PlayerAnims\DualWield\_Male\*.kf         third person
    PlayerAnims\DualWield\_1stPerson\*.kf    first person

The files have the game's own names (`onehandidle.kf`, `onehandattackleft.kf`). A replacer made for `_Male` or
`_1stPerson` can be moved in as it is. An action without a file keeps the game's own.

```ini
[Set]
Enabled=1
Priority=10
ReplaceVanilla=1

[Conditions]
WeaponType=OneHand
OffHandMesh=offhand, off-hand

[ThirdPerson]
Folder=Characters\_Male\NPCAcrobatic
Files=onehand*, !onehandcast*
```

- **Enabled**: 0 if left out, so a folder without a `set.ini` does nothing.
- **Priority**: when two sets fit and have the same action, the higher number wins.
- **ReplaceVanilla**: 1 (the default) plays only the set's files for the actions it has. 0 adds its attacks to the
  game's own, picked at random.

## Conditions

All that are given have to fit. Each is a list, and one entry of it is enough.

| | |
|---|---|
| `WeaponType` | `HandToHand`, `OneHandBlade`, `OneHandBlunt`, `TwoHandBlade`, `TwoHandBlunt`, `Staff`, `Bow`, or `OneHand`, `TwoHand` for both of a kind |
| `WeaponMesh` | words in the path of the weapon's mesh |
| `OffHandMesh` | words in the path of the mesh in the shield slot |
| `Weapon`, `OffHand` | forms, as `Plugin.esp:00ABCD` |

## Views

`[ThirdPerson]` and `[FirstPerson]` are optional:

- **Enabled**: 0 leaves the view alone.
- **Folder**: a folder in `Meshes` to use in place of the set's own. Archives count too.
- **Files**: which files, without `.kf`. `*` and `?` stand for anything, and `!` leaves files out. Later entries win.

## Trying things out

`player.RefreshAnimData` in the console reads the folders again, and lists the sets and whether each fits what you have
equipped. A change is applied once your character stands or walks with nothing else playing.

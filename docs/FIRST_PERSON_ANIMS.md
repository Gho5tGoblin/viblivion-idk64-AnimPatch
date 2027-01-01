# Special animations in first person

Mods that give weapons their own animations, such as CCAO, add files from `Characters\_Male\SpecialAnims` to your
character while you play (`ToggleSpecialAnim`). The original game only uses them in third person. idk64 can use
them on the first person arms too.

## Files made for first person

Put them in `Meshes\Characters\_1stPerson\SpecialAnims`, with the folder and file names of the third person ones:

    Meshes\Characters\_Male\SpecialAnims\CCAO\2H_Spear\twohandidle.kf       third person
    Meshes\Characters\_1stPerson\SpecialAnims\CCAO\2H_Spear\twohandidle.kf  first person

They are used whenever the third person file is on your character's list, and nothing else has to be set. An action
without a first person file keeps the game's own. They must be loose files, not in a BSA.

Like the game's first person files, they should key `Bip` for the height of the body, and hold `Bip01 NonAccum` and
`Camera01` still.

## Third person files in first person

For a folder without files of its own, `Data\OBSE\Plugins\FirstPersonAnims.ini` can have the third person files used. Each section is a folder of SpecialAnims:

```ini
[CCAO\2H_Spear]
bEnabled=1
fRight=15
fForward=0
fUp=40
```

- `bEnabled=1`: first person uses the files of this folder when your character has them.
- `fRight`, `fForward`, `fUp`: how far the arms are moved, in game units. Third person holds the hands lower than first
  person does, so most sets need some. The view and the aim don't move. Negative numbers go left, back and down.

After changing the file, use `player.RefreshAnimData` in the console to see it. A folder without a section keeps the
game's own first person animations. Files made for the first person skeleton (they have a `Bip` bone) are played as they
are, without the shift.

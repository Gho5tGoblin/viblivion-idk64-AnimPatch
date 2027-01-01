# Special animations in first person

Mods that give weapons their own animations, such as CCAO, add files from `Characters\_Male\SpecialAnims` to your
character while you play (`ToggleSpecialAnim`). The original game only uses them in third person. idk64 can play the same
files on the first person arms.

It is off until `Data\OBSE\Plugins\FirstPersonAnims.ini` turns it on for a folder. Each section is a folder of SpecialAnims:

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

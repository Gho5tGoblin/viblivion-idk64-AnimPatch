// Special animations (an NPC's Animations list, ToggleSpecialAnim) on the player's first person arms.
#ifndef OBLIVION_AI_FIRSTPERSONANIMS_H
#define OBLIVION_AI_FIRSTPERSONANIMS_H

#ifdef VIBLIVION
#include "Types.h"

class Animation;
class NiAVObject;
class TESNPC;

// They come from SpecialAnims beside the first person skeleton, or from the third person one for the folders that
// Data\OBSE\Plugins\FirstPersonAnims.ini names (docs/FIRST_PERSON_ANIMS.md). Without either nothing changes.
namespace FirstPersonAnims
{
    // The first person camera bone as its skeleton has it, before anything is animated.
    void SetCameraRest(const NiAVObject* apCamera);
    // Identifies the files of the player's list that first person uses; 0 for none.
    UInt32 GetSignature(TESNPC* apPlayerBase);
    // Adds those files to a new first person animation.
    void Add(TESNPC* apPlayerBase, Animation* apAnimation);
    // Reads the .ini again at the next use, and has the arms' animations loaded again.
    void Reload();
    // Whether Reload was called since the last time this was.
    bool TakeReload();
}
#endif

#endif

// Animation sets for the player, chosen by what is equipped (docs/PLAYER_ANIMS.md).
#ifndef OBLIVION_AI_PLAYERANIMS_H
#define OBLIVION_AI_PLAYERANIMS_H

#ifdef VIBLIVION
#include "Types.h"
#include <string>
#include <vector>

class Animation;

// Each folder of Data\Meshes\Characters\PlayerAnims is a set: its set.ini says when it applies, its _Male and
// _1stPerson folders hold the files for each view. Without any nothing changes.
namespace PlayerAnims
{
    // Whether the view's animations were loaded with other sets than apply now. True once: the caller loads them again.
    bool TakeStale(bool abFirstPerson);
    // Adds the files of the sets that apply now to a new animation of the player.
    void Add(Animation* apAnimation, bool abFirstPerson);
    // The set's file for a power attack the game has picked, or empty. Those load apart, by weapon skill.
    std::string FindPowerAttack(const char* apFile, bool abFirstPerson);
    // Reads the folders again, and has both views loaded again.
    void Reload();
    // A line for each set, for the console.
    std::vector<std::string> Describe();
}
#endif

#endif

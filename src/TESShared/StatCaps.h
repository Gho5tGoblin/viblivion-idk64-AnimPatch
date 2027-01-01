// How far attributes and skills go, and what they do past 100.
#ifndef TESSHARED_STATCAPS_H
#define TESSHARED_STATCAPS_H

#include "Types.h"

namespace StatCaps
{
#ifdef VIBLIVION
    SInt32 Attribute();   // [Leveling] iAttributeMax: what levelling up raises attributes to
    SInt32 Skill();       // [Leveling] iSkillMax: what using, training and reading raise skills to
    SInt32 Formula();     // [Leveling] iFormulaMax: the most of either that the formulas count
#else
    inline SInt32 Attribute() { return 100; }
    inline SInt32 Skill() { return 100; }
    inline SInt32 Formula() { return 100; }
#endif
    // afMult * afStat + afBase, made for stats up to 100. Past it a value that grows keeps growing on the same line. One
    // that shrinks would reach 0 and turn around (a spell that costs less than nothing), so it shrinks in proportion
    // instead: at 200 it is half of what it is at 100.
    inline float Linear(float afStat, float afMult, float afBase, float afHundred = 100.0f)
    {
        const float fValue = afStat * afMult + afBase;
        if (afStat <= afHundred || afMult == 0.0f)
            return fValue;
        const float fAtHundred = afHundred * afMult + afBase;
        return fAtHundred * afMult < 0.0f ? fAtHundred * afHundred / afStat : fAtHundred == 0.0f && afMult < 0.0f ? 0.0f : fValue;
    }
}

#endif

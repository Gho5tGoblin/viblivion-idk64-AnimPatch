// How far attributes and skills go, and what they do past 100.
#ifdef VIBLIVION
#include "TESShared/StatCaps.h"
#include "TESShared/Settings/Setting.h"

// Saves and the player's record hold each in a byte: 255 is the most there can be.
static SettingT<INISettingCollection> iAttributeMax("iAttributeMax:Leveling", 255);
static SettingT<INISettingCollection> iSkillMax("iSkillMax:Leveling", 255);
static SettingT<INISettingCollection> iFormulaMax("iFormulaMax:Leveling", 255);

static SInt32 Limit(SInt32 aiValue) { return aiValue < 100 ? 100 : aiValue > 255 ? 255 : aiValue; }

SInt32 StatCaps::Attribute() { return Limit(iAttributeMax.uValue.i); }
SInt32 StatCaps::Skill() { return Limit(iSkillMax.uValue.i); }
SInt32 StatCaps::Formula() { return Limit(iFormulaMax.uValue.i); }
#endif

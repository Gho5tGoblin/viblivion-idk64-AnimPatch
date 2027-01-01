// Animation sets for the player, chosen by what is equipped.
//
// The game loads one file for each action from the skeleton's folder, and the special animations of an NPC's list over
// them, whatever the NPC holds. Mods made the player's list follow the weapon with scripts, and only third person uses it.
// Here the engine picks: when the weapon or what is in the shield slot changes, the sets whose conditions fit are added to
// each view's animations after the game's own.
#ifdef VIBLIVION
#include "Oblivion/AI/PlayerAnims.h"
#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include "Oblivion/AI/BaseProcess.h"
#include "Oblivion/AI/PlayerCharacter.h"
#include "TESShared/Animation.h"
#include "TESShared/FileIO/FileFinder.h"
#include "TESShared/TESFile.h"
#include "TESShared/InventoryChanges.h"
#include "TESShared/ModelLoader.h"
#include "TESShared/TESAnimGroup.h"
#include "TESShared/TESBipedModelForm.h"
#include "TESShared/TESObjectWEAP.h"

namespace
{
    const char kRoot[] = "Characters\\PlayerAnims";

    typedef std::vector<std::string> Strings;

    struct Set
    {
        std::string kName;
        int iPriority;
        bool bReplace;          // the game's own files for the same actions are left out, not picked at random with these
        UInt32 uiWeaponTypes;   // a bit for each, bare hands first; 0 for any
        Strings kWeaponMesh, kOffHandMesh, kWeapons, kOffHands;   // lower case; empty for any
        Strings kFiles[2];      // third person, first person: paths in Meshes
    };

    std::vector<Set> s_kSets;
    bool s_bRead = false;
    // What the sets were last chosen for, and the ones that fit.
    TESForm* s_pWeapon;
    TESForm* s_pOffHand;
    std::vector<const Set*> s_kFit;
    bool s_bChosen = false;
    UInt32 s_auiLoaded[2];   // the GetSignature each view was loaded with

    std::string Lower(std::string akText)
    {
        for (char& c : akText)
            c = (char)tolower((UInt8)c);
        return akText;
    }

    Strings Split(const std::string& akText)
    {
        Strings kList;
        size_t uiStart = 0;
        while (uiStart <= akText.size())
        {
            size_t uiEnd = akText.find(',', uiStart);
            if (uiEnd == std::string::npos)
                uiEnd = akText.size();
            size_t a = uiStart, b = uiEnd;
            while (a < b && isspace((UInt8)akText[a]))
                a++;
            while (b > a && isspace((UInt8)akText[b - 1]))
                b--;
            if (b > a)
                kList.push_back(Lower(akText.substr(a, b - a)));
            uiStart = uiEnd + 1;
        }
        return kList;
    }

    std::string Read(const std::string& akIni, const char* apSection, const char* apKey, const char* apDefault)
    {
        char buf[2048];
        GetPrivateProfileStringA(apSection, apKey, apDefault, buf, sizeof(buf), akIni.c_str());
        return buf;
    }

    bool Matches(const char* apPattern, const char* apText)   // * and ?
    {
        for (; *apPattern; apPattern++, apText++)
        {
            if (*apPattern == '*')
            {
                for (;; apText++)
                {
                    if (Matches(apPattern + 1, apText))
                        return true;
                    if (!*apText)
                        return false;
                }
            }
            if (!*apText || (*apPattern != '?' && *apPattern != *apText))
                return false;
        }
        return !*apText;
    }

    // The name of a file without its folder and .kf, in lower case.
    std::string FileName(const std::string& akPath)
    {
        std::string kName = Lower(akPath.substr(akPath.rfind('\\') + 1));
        return kName.size() > 3 ? kName.substr(0, kName.size() - 3) : kName;
    }

    // Files of a folder in Meshes, loose or in archives. akPatterns: with ! in front, files to leave out.
    Strings ListFiles(std::string akFolder, const Strings& akPatterns)
    {
        Strings kFiles;
        while (!akFolder.empty() && (akFolder.back() == '\\' || akFolder.back() == '/'))
            akFolder.pop_back();
        std::replace(akFolder.begin(), akFolder.end(), '/', '\\');
        const std::string kSearch = "Data\\Meshes\\" + akFolder + "\\*.KF";
        const std::string kBase = akFolder + "\\x";
        if (kSearch.size() >= MAX_PATH)
            return kFiles;
        BSSimpleList<const char*>* pList = FileFinder::BuildFileList(kSearch.c_str(), kBase.c_str(), 1, 0);
        if (!pList)
            return kFiles;
        while (!pList->IsEmpty())
        {
            const std::string kPath = pList->m_item;
            delete (void*)pList->m_item;
            pList->RemoveHead();
            const std::string kName = FileName(kPath);
            bool bTake = false;
            for (const std::string& kPattern : akPatterns)
            {
                const bool bNot = kPattern[0] == '!';
                if (Matches(kPattern.c_str() + bNot, kName.c_str()))
                    bTake = !bNot;
            }
            if (bTake)
                kFiles.push_back(Lower(kPath));
        }
        delete pList;
        std::sort(kFiles.begin(), kFiles.end());
        kFiles.erase(std::unique(kFiles.begin(), kFiles.end()), kFiles.end());   // loose and in an archive
        return kFiles;
    }

    UInt32 ReadWeaponTypes(const std::string& akText)
    {
        static const struct { const char* pName; UInt32 uiTypes; } s_akTypes[] = {
            {"handtohand", 1}, {"onehandblade", 2}, {"twohandblade", 4}, {"onehandblunt", 8}, {"twohandblunt", 16},
            {"staff", 32}, {"bow", 64}, {"onehand", 2 | 8}, {"twohand", 4 | 16},
        };
        UInt32 uiTypes = 0;
        for (const std::string& kName : Split(akText))
            for (const auto& rType : s_akTypes)
                if (kName == rType.pName)
                    uiTypes |= rType.uiTypes;
        return uiTypes;
    }

    void ReadSets()
    {
        s_bRead = true;
        WIN32_FIND_DATAA data;
        HANDLE hFind = FindFirstFileA((std::string("Data\\Meshes\\") + kRoot + "\\*").c_str(), &data);
        if (hFind == INVALID_HANDLE_VALUE)
            return;
        Strings kNames;
        do
        {
            if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && data.cFileName[0] != '.')
                kNames.push_back(data.cFileName);
        } while (FindNextFileA(hFind, &data));
        FindClose(hFind);
        std::sort(kNames.begin(), kNames.end());
        for (const std::string& kName : kNames)
        {
            const std::string kFolder = std::string(kRoot) + "\\" + kName;
            const std::string kIni = "Data\\Meshes\\" + kFolder + "\\set.ini";
            Set kSet;
            kSet.kName = kName;
            if (!atoi(Read(kIni, "Set", "Enabled", "0").c_str()))   // no set.ini: not finished
                continue;
            kSet.iPriority = atoi(Read(kIni, "Set", "Priority", "0").c_str());
            kSet.bReplace = atoi(Read(kIni, "Set", "ReplaceVanilla", "1").c_str()) != 0;
            kSet.uiWeaponTypes = ReadWeaponTypes(Read(kIni, "Conditions", "WeaponType", ""));
            kSet.kWeaponMesh = Split(Read(kIni, "Conditions", "WeaponMesh", ""));
            kSet.kOffHandMesh = Split(Read(kIni, "Conditions", "OffHandMesh", ""));
            kSet.kWeapons = Split(Read(kIni, "Conditions", "Weapon", ""));
            kSet.kOffHands = Split(Read(kIni, "Conditions", "OffHand", ""));
            static const char* const s_apView[2] = {"ThirdPerson", "FirstPerson"};
            static const char* const s_apFolder[2] = {"\\_Male", "\\_1stPerson"};
            for (int i = 0; i < 2; i++)
                if (atoi(Read(kIni, s_apView[i], "Enabled", "1").c_str()))
                    kSet.kFiles[i] = ListFiles(Read(kIni, s_apView[i], "Folder", (kFolder + s_apFolder[i]).c_str()),
                        Split(Read(kIni, s_apView[i], "Files", "*")));
            s_kSets.push_back(kSet);
        }
        std::stable_sort(s_kSets.begin(), s_kSets.end(),
            [](const Set& a, const Set& b) { return a.iPriority < b.iPriority; });   // the highest is added last
    }

    bool HasWord(const Strings& akWords, const std::string& akText)
    {
        for (const std::string& kWord : akWords)
            if (akText.find(kWord) != std::string::npos)
                return true;
        return false;
    }

    // "Plugin.esp:00ABCD", as other lists of forms have it, without the load order.
    bool IsListed(const Strings& akList, TESForm* apForm)
    {
        TESFile* pFile = apForm ? apForm->GetFile(0) : 0;
        if (!pFile)
            return false;
        for (const std::string& kItem : akList)
        {
            const size_t uiColon = kItem.rfind(':');
            if (uiColon != std::string::npos && kItem.substr(0, uiColon) == Lower(pFile->GetFilename())
                && (strtoul(kItem.c_str() + uiColon + 1, 0, 16) & 0xFFFFFF) == (apForm->GetFormID() & 0xFFFFFF))
                return true;
        }
        return false;
    }

    TESForm* GetForm(ItemChange* apItem) { return apItem ? (TESForm*)apItem->GetContainerObject() : 0; }

    void Choose()
    {
        if (!s_bRead)
            ReadSets();
        BaseProcess* pProcess = pPlayer && !s_kSets.empty() ? (BaseProcess*)pPlayer->GetCurrentAIProcess() : 0;
        TESForm* pWeapon = pProcess ? GetForm(pProcess->GetCurrentWeapon(true)) : 0;
        TESForm* pOffHand = pProcess ? GetForm(pProcess->GetCurrentShield(true)) : 0;
        if (s_bChosen && pWeapon == s_pWeapon && pOffHand == s_pOffHand)
            return;
        s_bChosen = true;
        s_pWeapon = pWeapon;
        s_pOffHand = pOffHand;
        s_kFit.clear();
        UInt32 uiType = 1;
        std::string kWeaponMesh, kOffHandMesh;
        if (pWeapon && pWeapon->GetFormType() == WEAP_ID)
        {
            TESObjectWEAP* pWeap = (TESObjectWEAP*)pWeapon;
            uiType = 2u << (UInt8)pWeap->GetWeaponType();
            if (const char* pModel = pWeap->GetModel())
                kWeaponMesh = Lower(pModel);
        }
        if (pOffHand)
            if (TESBipedModelForm* pModel = TESBipedModelForm::GetFormAsBipedModel(pOffHand))
                for (SEX eSex : {SEX_MALE, SEX_FEMALE})
                    if (const char* pPath = pModel->GetBipedModel(eSex))
                        kOffHandMesh += Lower(pPath) + "\n";
        for (const Set& rSet : s_kSets)
            if ((!rSet.uiWeaponTypes || (rSet.uiWeaponTypes & uiType))
                && (rSet.kWeaponMesh.empty() || HasWord(rSet.kWeaponMesh, kWeaponMesh))
                && (rSet.kOffHandMesh.empty() || HasWord(rSet.kOffHandMesh, kOffHandMesh))
                && (rSet.kWeapons.empty() || IsListed(rSet.kWeapons, pWeapon))
                && (rSet.kOffHands.empty() || IsListed(rSet.kOffHands, pOffHand)))
                s_kFit.push_back(&rSet);
    }

    // Identifies the sets that apply now and have files for the view; 0 for none.
    UInt32 GetSignature(bool abFirstPerson)
    {
        Choose();
        UInt32 uiHash = 0;
        for (const Set* pSet : s_kFit)
            if (!pSet->kFiles[abFirstPerson].empty())
                uiHash = (uiHash ^ (UInt32)(pSet - s_kSets.data() + 1)) * 16777619u;
        return uiHash;
    }
}

bool PlayerAnims::TakeStale(bool abFirstPerson)
{
    const UInt32 uiSignature = GetSignature(abFirstPerson);
    if (uiSignature == s_auiLoaded[abFirstPerson])
        return false;
    s_auiLoaded[abFirstPerson] = uiSignature;
    return true;
}

void PlayerAnims::Add(Animation* apAnimation, bool abFirstPerson)
{
    s_auiLoaded[abFirstPerson] = GetSignature(abFirstPerson);
    for (const Set* pSet : s_kFit)
    {
        std::vector<UInt16> kReplaced;
        for (const std::string& kFile : pSet->kFiles[abFirstPerson])
        {
            KFModel* pModel = pModelLoader->LoadKF(kFile.c_str());
            if (!pModel)
                continue;
            TESAnimGroup* pGroup = (TESAnimGroup*)pModel->GetAnimGroup();
            if (!pGroup || pGroup->IsPowerAttack())   // FindPowerAttack's
            {
                pModel->DecRefCount();
                continue;
            }
            const UInt16 usGroup = pGroup->GetAnimGroupType();
            if (pSet->bReplace && std::find(kReplaced.begin(), kReplaced.end(), usGroup) == kReplaced.end())
            {
                apAnimation->RemoveSequences(usGroup);
                kReplaced.push_back(usGroup);
            }
            apAnimation->AddAnimation(pModel, false);
        }
    }
}

std::string PlayerAnims::FindPowerAttack(const char* apFile, bool abFirstPerson)
{
    Choose();
    if (s_kFit.empty())
        return std::string();
    // The name for the skill the game picked, then without it: a set may have one file for every level.
    Strings kNames(1, FileName(apFile));
    std::string kPlain = kNames[0];
    const size_t uiSkill = kPlain.find("skill");
    if (uiSkill != std::string::npos)
        kPlain.erase(uiSkill, 6);
    for (const char* pWord : {"blade", "blunt"})
    {
        const size_t uiWord = kPlain.find(pWord);
        if (uiWord != std::string::npos)
            kPlain.erase(uiWord, 5);
    }
    if (kPlain != kNames[0])
        kNames.push_back(kPlain);
    for (size_t i = s_kFit.size(); i-- > 0;)
        for (const std::string& kName : kNames)
            for (const std::string& kFile : s_kFit[i]->kFiles[abFirstPerson])
            {
                if (FileName(kFile) != kName)
                    continue;
                KFModel* pModel = pModelLoader->LoadKF(kFile.c_str());
                if (!pModel)
                    continue;
                TESAnimGroup* pGroup = (TESAnimGroup*)pModel->GetAnimGroup();
                const bool bGood = pGroup && pGroup->IsPowerAttack();
                pModel->DecRefCount();
                if (bGood)
                    return kFile;
            }
    return std::string();
}

void PlayerAnims::Reload()
{
    s_kFit.clear();
    s_kSets.clear();
    s_bRead = s_bChosen = false;
    s_auiLoaded[0] = s_auiLoaded[1] = 0xFFFFFFFF;
}

std::vector<std::string> PlayerAnims::Describe()
{
    Choose();
    Strings kLines;
    for (const Set& rSet : s_kSets)
    {
        char buf[256];
        snprintf(buf, sizeof(buf), "PlayerAnims: %s: %d third person files, %d first person, %s", rSet.kName.c_str(),
            (int)rSet.kFiles[0].size(), (int)rSet.kFiles[1].size(),
            std::find(s_kFit.begin(), s_kFit.end(), &rSet) != s_kFit.end() ? "in use" : "doesn't fit what is equipped");
        kLines.push_back(buf);
    }
    if (kLines.empty())
        kLines.push_back("PlayerAnims: no sets found in Data\\Meshes\\Characters\\PlayerAnims");
    return kLines;
}
#endif

// Special animations on the first person skeleton.
//
// Files made for it, in SpecialAnims beside the first person skeleton under the same folder and name, are played as they
// are. For a folder without any, FirstPersonAnims.ini can have the third person files used instead.
//
// Both skeletons have the same bones, but two things differ:
// - The height and heading of the body are on "Bip01 NonAccum" in third person files. In first person they are on "Bip",
//   a bone between that one and the pelvis, and "Camera01" hangs from "Bip01 NonAccum" beside it. Played as they are,
//   the files would lift the camera by the height of the body.
// - Some third person files key "Camera01", for a bone that is on the head there.
// So the copy of the sequence made for first person has its "Bip01 NonAccum" track on "Bip", and "Camera01" held still.
// Third person also holds the hands lower than first person does. "Bip01 NonAccum" moves the arms into view, and
// "Camera01" goes the other way, so the view and the aim stay where they are. As both are tracks, they blend like the
// rest when another animation takes over.
#ifdef VIBLIVION
#include "Oblivion/AI/FirstPersonAnims.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Gamebryo2.0/CORELIBS/NiAnimation/NiQuatTransform.h"
#include "Gamebryo2.0/CORELIBS/NiAnimation/NiStringPalette.h"
#include "Gamebryo2.0/CORELIBS/NiAnimation/NiTransformInterpolator.h"
#include "Gamebryo2.0/CORELIBS/NiMain/NiAVObject.h"
#include "TESShared/Animation.h"
#include "TESShared/BSAnimGroupSequence.h"
#include "TESShared/ModelLoader.h"
#include "TESShared/Settings/Setting.h"
#include "TESShared/TESNPC.h"

extern SettingT<GameSettingCollection> sFirstPersonSkeleton;

namespace
{
    const char* const kIni = "Data\\OBSE\\Plugins\\FirstPersonAnims.ini";

    struct Folder
    {
        char acName[128];
        bool bEnabled;
        bool bOwnFiles;   // has files made for first person
        NiPoint3 shift;   // right, forward, up
    };

    const int kMaxFolders = 64;
    Folder s_aFolders[kMaxFolders];
    int s_iFolders = 0;
    bool s_bReload = false;

    NiPoint3 s_cameraPos(0.0f, -3.7f, 118.0f);   // the vanilla skeleton's, until SetCameraRest
    NiMatrix3 s_cameraRot;
    bool s_bCameraRest = false;

    NiPoint3 s_shift;   // of the file being added

    float ReadFloat(const char* apSection, const char* apKey)
    {
        char buf[32];
        GetPrivateProfileStringA(apSection, apKey, "0", buf, sizeof(buf), kIni);
        return (float)atof(buf);
    }

    // The SpecialAnims folder beside a skeleton, for a file of the list.
    bool GetPath(char (&arOut)[2 * MAX_PATH], const char* apSkeleton, const char* apFile)
    {
        const char* pSlash = apSkeleton ? strrchr(apSkeleton, '\\') : 0;
        if (!pSlash || (size_t)(pSlash - apSkeleton) + strlen(apFile) + 16 > sizeof(arOut))
            return false;
        sprintf(arOut, "%.*s\\SpecialAnims\\%s", (int)(pSlash - apSkeleton), apSkeleton, apFile);
        return true;
    }

    // Loose files only. apFile: a file of the list, or a pattern.
    bool HasOwnFile(const char* apFile)
    {
        char file[2 * MAX_PATH];
        if (!GetPath(file, sFirstPersonSkeleton.uValue.str, apFile))
            return false;
        char path[2 * MAX_PATH + 16];
        sprintf(path, "Data\\Meshes\\%s", file);
        WIN32_FIND_DATAA data;
        HANDLE hFind = FindFirstFileA(path, &data);
        if (hFind == INVALID_HANDLE_VALUE)
            return false;
        FindClose(hFind);
        return true;
    }

    // The settings for the folder a file of SpecialAnims is in, or 0 when first person doesn't use it.
    const Folder* FindFolder(const char* apFile)
    {
        const char* pSlash = apFile ? strrchr(apFile, '\\') : 0;
        size_t uiLen = pSlash ? pSlash - apFile : 0;
        if (!uiLen || uiLen >= sizeof(s_aFolders[0].acName))
            return 0;
        for (int i = 0; i < s_iFolders; i++)
            if (!_strnicmp(s_aFolders[i].acName, apFile, uiLen) && !s_aFolders[i].acName[uiLen])
                return s_aFolders[i].bEnabled ? &s_aFolders[i] : 0;
        if (s_iFolders == kMaxFolders)
            return 0;
        Folder& folder = s_aFolders[s_iFolders++];
        memcpy(folder.acName, apFile, uiLen);
        folder.acName[uiLen] = 0;
        char pattern[sizeof(folder.acName) + 8];
        sprintf(pattern, "%s\\*.kf", folder.acName);
        folder.bOwnFiles = HasOwnFile(pattern);
        folder.bEnabled = folder.bOwnFiles || GetPrivateProfileIntA(folder.acName, "bEnabled", 0, kIni) != 0;
        folder.shift.x = ReadFloat(folder.acName, "fRight");
        folder.shift.y = ReadFloat(folder.acName, "fForward");
        folder.shift.z = ReadFloat(folder.acName, "fUp");
        return folder.bEnabled ? &folder : 0;
    }

    NiControllerSequence::IDTag MakeTag(const char* apBone)
    {
        return NiControllerSequence::IDTag(new NiStringPalette(64), apBone, 0, "NiTransformController");
    }

    void AddStill(NiControllerSequence* apSequence, const char* apBone, const NiPoint3& arPos, const NiMatrix3& arRot,
        UInt8 aucPriority)
    {
        NiQuaternion rot;
        rot.FromRotation(arRot);
        UInt32 uiIndex = apSequence->AddInterpolator(
            new NiTransformInterpolator(NiQuatTransform(arPos, rot, 1.0f)), MakeTag(apBone));
        if (uiIndex != (UInt32)-1)
            apSequence->SetPriority(uiIndex, aucPriority);
    }

    void FitFirstPerson(BSAnimGroupSequence* apAnimSequence)
    {
        NiControllerSequence* pSequence = apAnimSequence;
        UInt32 uiRoot = (UInt32)-1;
        for (UInt32 i = 0; i < pSequence->GetArraySize(); i++)
        {
            const char* pName = pSequence->GetInterpolatorAt(i) ? pSequence->GetIDTag(i)->GetAVObjectName() : 0;
            if (!pName)
                continue;
            if (!_stricmp(pName, "Bip"))
                return;   // made for first person already
            if (!_stricmp(pName, "Bip01 NonAccum"))
                uiRoot = i;
        }
        if (uiRoot == (UInt32)-1)
            return;
        for (UInt32 i = 0; i < pSequence->GetArraySize(); i++)
        {
            const char* pName = pSequence->GetInterpolatorAt(i) ? pSequence->GetIDTag(i)->GetAVObjectName() : 0;
            if (pName && !_stricmp(pName, "Camera01"))
                pSequence->RemoveInterpolator(i);
        }
        *pSequence->GetIDTag(uiRoot) = MakeTag("Bip");
        const UInt8 ucPriority = pSequence->GetPriority(uiRoot);
        pSequence->SetArrayGrowBy(2);
        AddStill(pSequence, "Bip01 NonAccum", s_shift, NiMatrix3::IDENTITY, ucPriority);
        AddStill(pSequence, "Camera01", s_cameraPos - s_shift, s_cameraRot, ucPriority);
    }
}

void FirstPersonAnims::SetCameraRest(const NiAVObject* apCamera)
{
    if (!apCamera)
        return;
    s_cameraPos = apCamera->GetLocalTransform().m_Translate;
    s_cameraRot = apCamera->GetLocalTransform().m_Rotate;
    s_bCameraRest = true;
}

UInt32 FirstPersonAnims::GetSignature(TESNPC* apPlayerBase)
{
    if (!apPlayerBase || !apPlayerBase->HasKFFiles() || !s_bCameraRest)
        return 0;
    UInt32 uiHash = 0;
    for (BSSimpleList<const char*>* p = apPlayerBase->GetKFFiles(); p && p->m_item; p = p->m_pkNext)
    {
        if (!FindFolder(p->m_item))
            continue;
        if (!uiHash)
            uiHash = 2166136261u;
        for (const char* c = p->m_item; *c; c++)
            uiHash = (uiHash ^ (UInt8)tolower((UInt8)*c)) * 16777619u;
    }
    return uiHash;
}

void FirstPersonAnims::Add(TESNPC* apPlayerBase, Animation* apAnimation)
{
    if (!GetSignature(apPlayerBase))
        return;
    for (BSSimpleList<const char*>* p = apPlayerBase->GetKFFiles(); p && p->m_item; p = p->m_pkNext)
    {
        const Folder* pFolder = FindFolder(p->m_item);
        if (!pFolder)
            continue;
        s_shift = pFolder->shift;
        char file[2 * MAX_PATH];
        if (pFolder->bOwnFiles ? !HasOwnFile(p->m_item) || !GetPath(file, sFirstPersonSkeleton.uValue.str, p->m_item)
                               : !GetPath(file, apPlayerBase->GetModel(), p->m_item))
            continue;   // not made for first person: the game's own stays
        if (KFModel* pModel = pModelLoader->LoadKF(file))
            apAnimation->AddAnimation(pModel, false, FitFirstPerson);
    }
}

void FirstPersonAnims::Reload()
{
    s_iFolders = 0;
    s_bReload = true;
}

bool FirstPersonAnims::TakeReload()
{
    const bool bReload = s_bReload;
    s_bReload = false;
    return bReload;
}
#endif

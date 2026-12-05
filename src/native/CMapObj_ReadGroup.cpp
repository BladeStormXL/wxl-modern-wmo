// SPDX-License-Identifier: GPL-3.0-or-later
// CMapObj::ReadGroup, wrapped: a newer root's group left out, or not in the archives, is not read again but kept loaded
// and empty (counted once, the first few logged); one its GFID names is read by the client under that name
// (ReadGroupFileName, given to CMap::SafeOpen by the client's call redirected to OpenGroupFile); every other group is
// the client's read.


#include "client/Types.hpp"
#include "bind/EmptyGroup.hpp"
#include "bind/Counts.hpp"
#include "bind/Features.hpp"
#include "bind/FileCheck.hpp"
#include "bind/Names.hpp"
#include "bind/RootSide.hpp"
#include "native/ClientPatches.hpp"
#include "native/Natives.hpp"

#include "wxl/Log.hpp"

#include <cstdio>
#include <cstring>

#include "wxl/offsets/CMap.hpp"
#include "wxl/offsets/CMapObj.hpp"

namespace wxl_modern_wmo::native
{
    using namespace wxl_modern_wmo::client;

    decltype(&native::CMapObj_ReadGroup) original::CMapObj_ReadGroup =
        reinterpret_cast<decltype(&native::CMapObj_ReadGroup)>(::wxl::offsets::CMapObj::ReadGroup_7D85E0);

    namespace
    {
        /// The size of the client's name buffer for a group file.
        constexpr size_t kClientNameSize = 256;

        uint32_t g_toldAbsent = 0;

        // The client's read in progress on this thread under a GFID name: the client's own name for the group, and the
        // name opened in its place (both null outside it, or once the open has taken it).
        thread_local const char* t_clientName = nullptr;
        thread_local const char* t_byId = nullptr;

        /// The name the client opens a group under: the root's name, from its last '.', replaced by "_NNN.wmo". False
        /// when the root's name has no '.' or the result does not fit.
        bool ClientName(const CMapObj* root, uint32_t index, char (&out)[kClientNameSize])
        {
            const char* dot = std::strrchr(root->m_wmoName, '.');
            if (!dot)
                return false;
            const int stem = static_cast<int>(dot - root->m_wmoName);
            const int n = std::snprintf(out, sizeof out, "%.*s_%03u.wmo", stem, root->m_wmoName, index);
            return n > 0 && static_cast<size_t>(n) < sizeof out;
        }

        /// What the client's ReadGroup calls in place of CMap::SafeOpen (cdecl, the client's three arguments): its open
        /// under the name ReadGroupFileName gives for its own.
        int32_t __cdecl OpenGroupFile(const char* name, SFileImpl** file, int32_t flag)
        {
            using SafeOpen = int32_t(__cdecl*)(const char*, SFileImpl**, int32_t);
            return reinterpret_cast<SafeOpen>(::wxl::offsets::CMap::SafeOpen)(ReadGroupFileName(name), file, flag);
        }

        /// The client's read of the group with its open under `byId` (ReadGroupFileName), the rest as the client has it.
        void ReadByFileId(CMapObj* root, void* edx, uint32_t index, bool preLoad, const char* clientName, const char* byId)
        {
            t_clientName = clientName;
            t_byId = byId;
            original::CMapObj_ReadGroup(root, edx, index, preLoad);
            t_clientName = nullptr;
            t_byId = nullptr;
        }
    }

    // The GFID name of the group the client is reading, for the one open whose name is the client's own for it. The
    // single point where a group's file name is replaced.
    const char* ReadGroupFileName(const char* name)
    {
        if (!t_byId || !t_clientName || !name || std::strcmp(name, t_clientName) != 0)
            return name;
        const char* byId = t_byId;
        t_byId = nullptr;
        return byId;
    }

    // CMapObj::ReadGroup (wxl::offsets::CMapObj::ReadGroup_7D85E0, thiscall).
    void __fastcall CMapObj_ReadGroup(CMapObj* self, void* edx, uint32_t index, bool preLoad)
    {
        bind::RootSide* side = bind::SideOf(self);
        if (!side) {
            original::CMapObj_ReadGroup(self, edx, index, preLoad);
            return;
        }
        CMapObjGroup* group = self->m_mapObjGroupArray[index];
        if (side->Refused(index)) {
            bind::MakeEmptyGroup(group, self, index);
            return;
        }
        char clientName[kClientNameSize];
        if (!ClientName(self, index, clientName)) {
            original::CMapObj_ReadGroup(self, edx, index, preLoad);
            return;
        }
        // The group's GFID name; the client's own name when nothing names it or no file has that name.
        char byId[bind::kNameSize];
        bool firstMiss = false;
        if (bind::g_features.groupFileIds && index < side->groupIdCount && side->groupIds[index] &&
            bind::NameOf(side->groupIds[index], "wmo", byId) && std::strlen(byId) < kClientNameSize && bind::FileThere(byId, firstMiss)) {
            ReadByFileId(self, edx, index, preLoad, clientName, byId);
            return;
        }
        if (!bind::FileThere(clientName, firstMiss)) {
            side->Refuse(index);
            ++bind::GetCounts().absentGroups;
            if (firstMiss && bind::LogFew(g_toldAbsent))
                wxl::Log::Warn("map objects: group {} of {} is not in the archives: left out", index, self->m_wmoName);
            bind::MakeEmptyGroup(group, self, index);
            return;
        }
        original::CMapObj_ReadGroup(self, edx, index, preLoad);
    }
}

namespace wxl_modern_wmo::patch
{
    Site ReadGroupOpenSite()
    {
        // 0x007D866F: call CMap::SafeOpen (name buffer, &handle, 1).
        return Redirect("CMapObj::ReadGroup: open", ::wxl::offsets::CMapObj::ReadGroup_7D85E0 + 0x8F, ::wxl::offsets::CMap::SafeOpen,
                        reinterpret_cast<uintptr_t>(&native::OpenGroupFile));
    }
}

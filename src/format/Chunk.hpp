// SPDX-License-Identifier: GPL-3.0-or-later
// A map object file chunk's handler: which file and scope it lives in, its layout, and what takes its data.

#pragma once

#include <cstdint>
#include <span>

namespace wxl_modern_wmo::format
{
    /// The files of a map object.
    enum class FileKind : uint8_t
    {
        Root,  ///< name.wmo: materials, groups, portals, doodads, lights, fogs
        Group, ///< name_NNN.wmo: one group's geometry, batches, BSP, liquid
        Lod,   ///< name_NNN_lodN.wmo: a group's distance geometry (never asked by the client)
        Count,
    };

    /// A chunk at the top of its file, or inside a group file's MOGP after its header.
    enum class Scope : uint8_t
    {
        Top,
        Mogp,
    };

    /// What the chunk's data goes to.
    enum class Destination : uint8_t
    {
        Client,    ///< the client's own structures (its loaders, replaced natively)
        Extension, ///< a system this extension adds (new lights, ambient volumes, distance groups...)
    };

    /// One chunk id of one file kind and version: its layout and its destination.
    struct Handler
    {
        FileKind kind;
        Scope scope;
        uint32_t tag;
        uint32_t version;
        uint32_t recordSize; ///< a chunk is whole records of this size (0: no records)
        uint32_t fixedSize;  ///< a chunk is exactly this size (0: any)
        Destination destination;
        const char* name;    ///< the handler's name, as the coverage report and /wxl show it
    };

    /// Why a chunk does not match its handler's layout, or null.
    inline const char* LayoutProblem(const Handler& h, size_t size)
    {
        if (h.fixedSize && size != h.fixedSize)
            return "size is not the fixed size";
        if (h.recordSize && size % h.recordSize != 0)
            return "size is not whole records";
        return nullptr;
    }

    const char* KindName(FileKind kind);
}

// SPDX-License-Identifier: GPL-3.0-or-later
// A renderer's own checks of wxl.gxbuilding, compiled from its sources: its side of the game over a stream nobody reads.

#include "BuildingRules.hpp"

#ifdef WXL_GXBUILDING_SOURCES

#include "wxl/host/capture/Writer.hpp"
#include "wxl/vulkan/protocol/building/Caller.hpp"

#include <cstring>

namespace building_rules
{
    namespace
    {
        namespace own = wxl::vulkan::protocol;

        struct Nobody final : own::building::Port
        {
            own::building::Page page = {};
            wxl::host::capture::Writer out;

            Nobody() { page.hostLayout = own::building::kLayout, page.clientStream = 1, page.session = 1; }
            bool OnThread() override { return true; }
            own::building::Page* Stream() override { return &page; }
            bool InFrame() override { return true; }
            bool InWorldPicture() override { return true; }
            uint64_t Unread() override { return 0; }
            bool Write(WriteFn write, void* user) override { return out.Clear(), write(user, out), true; }
        };

        class Own final : public Rules
        {
        public:
            Own() { m_caller.Session(); }
            // Each call in a frame of its own: the bytes of a frame are not what is checked here.
            void Forget() override { ++m_frame, m_caller.Clear(); }
            uint32_t Building(const WXL_GxBuilding& b, std::string& why) override { return Say(m_caller.BuildingMade(&b), why); }
            uint32_t Group(const WXL_GxBuildingGroup& g, std::string& why) override { return Say(m_caller.GroupMade(&g), why); }
            uint32_t Place(const WXL_GxBuildingPlace& p, std::string& why) override { return Say(m_caller.PlaceMade(&p), why); }
            uint32_t Frame(const WXL_GxBuildingFrame& f, std::string& why) override
            {
                WXL_GxBuildingFrame lit = f;
                const WXL_GxBuildingLight dark = wxl::GxBuilding::Light();
                if (!lit.light)
                    lit.light = &dark;
                return Say(m_caller.Frame(&lit), why);
            }
            void Gone(int kind, uint32_t number) override
            {
                ++m_frame;
                kind == 0 ? m_caller.BuildingGone(number) : kind == 1 ? m_caller.GroupGone(number) : m_caller.PlaceGone(number);
            }

            void Ready(const std::set<uint32_t>& groups) override
            {
                own::building::Page& page = m_port.page;
                std::memset(page.ready, 0, sizeof page.ready);
                for (const uint32_t number : groups)
                    page.ready[number / 32] |= 1u << (number % 32);
                page.applied = 1u << 30;   // every change is read
            }

        private:
            uint32_t Say(uint32_t answer, std::string& why)
            {
                ++m_frame;
                if (answer == WXL_GX_BUILDING_INVALID)
                    why = m_caller.LastError();
                return answer;
            }

            uint32_t m_frame = 1;
            Nobody m_port;
            own::FrameShare m_share{[this] { return m_frame; }};
            own::building::Caller m_caller{m_port, m_share};
        };
    }

    Rules* Real()
    {
        static Own own;
        return &own;
    }
}

#else

building_rules::Rules* building_rules::Real() { return nullptr; }

#endif

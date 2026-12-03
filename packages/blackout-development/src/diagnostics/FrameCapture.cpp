#include "FrameCapture.hpp"
#include "FrameImage.hpp"
#include "ThreadReport.hpp"
#include <blackout/KeyboardShortcut.hpp>
#include <blackout/ServiceRef.hpp>
#include <cstdlib>
#include <windows.h>

namespace development
{
    FrameCapture FrameCapture::s_Instance;

    bool FrameCapture::begin(std::uint64_t frame, bool requested)
    {
        if (!requested && (!m_Frame || m_Frame != frame))
            return false;
        if (m_Root.empty())
        {
            m_API->log("Set XBE_CAPTURE_DIR to save a frame capture.");
            return false;
        }
        SYSTEMTIME time;
        GetLocalTime(&time);
        char name[80];
        std::snprintf(name, sizeof(name), "%04u%02u%02u-%02u%02u%02u-%03u-%lu-%llu", time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute, time.wSecond, time.wMilliseconds, GetCurrentProcessId(), static_cast<unsigned long long>(frame));
        m_Directory = m_Root / name;
        std::error_code error;
        if (!std::filesystem::create_directories(m_Directory, error) || !m_Report.open(m_Directory))
        {
            m_API->log("Could not create the frame capture directory or report.");
            return false;
        }
        m_Target = 0;
        return true;
    }

    void FrameCapture::image(const blackout::TraceReadback& reader, const blackout::TraceTarget& target, const char* label, float scale)
    {
        char name[96];
        std::snprintf(name, sizeof(name), "%04u_%s_%08X.bmp", m_Report.position(), label, target.Address);
        FrameImage::save(m_Directory / name, reader, target, scale);
    }

    void FrameCapture::target(const blackout::TraceReadback& reader, std::uint32_t address)
    {
        if (address == m_Target)
            return;
        if (m_Target)
        {
            for (bool depth : { false, true })
            {
                auto surface = reader.find(m_Target, depth);
                if (!surface.Resource)
                    continue;
                char name[64];
                std::snprintf(name, sizeof(name), "%04u_%08X%s.bmp", m_Report.position(), m_Target, depth ? "_z" : "");
                FrameImage::save(m_Directory / name, reader, surface, depth ? 1.f : surface.Range);
            }
        }
        m_Target = address;
    }

    void FrameCapture::end(const blackout::TraceReadback& reader, const blackout::TraceTarget& presented)
    {
        target(reader, 0);
        if (presented.Resource)
        {
            m_Report.presenting(presented);
            FrameImage::save(m_Directory / "final.bmp", reader, presented, presented.Range);
        }
        m_Report.close();
        const auto directory = m_Directory.u8string();
        m_API->log((std::string("Frame captured to ") + reinterpret_cast<const char*>(directory.c_str())).c_str());
    }

    bool FrameCapture::publish(const blackout::ModAPI& api)
    {
        auto& self = s_Instance;
        self.m_API = &api;
        if (const auto* value = _wgetenv(L"XBE_CAPTURE_DIR"); value && *value)
        {
            std::wstring executable(32768, L'\0');
            const auto size = GetModuleFileNameW(nullptr, executable.data(), static_cast<DWORD>(executable.size()));
            if (size && size < executable.size())
            {
                executable.resize(size);
                self.m_Root = std::filesystem::path(executable).parent_path() / value;
            }
        }
        if (const auto* value = std::getenv("BLACK_CAPTURE_FRAME"))
            self.m_Frame = std::strtoull(value, nullptr, 10);
        static constexpr blackout::RenderTrace s_Trace{
            [](std::uint64_t frame, bool requested)
        {
            return s_Instance.begin(frame, requested);
        },
            [](const blackout::TraceReadback& r, std::uint32_t address)
        {
            s_Instance.target(r, address);
        },
            [](const blackout::TraceEvent& e)
        {
            s_Instance.m_Report.event(e);
        },
            [](const blackout::TraceDraw& d)
        {
            s_Instance.m_Report.draw(d);
        },
            [](bool vs, std::uint64_t key)
        {
            return s_Instance.m_Report.wantsShader(vs, key);
        },
            [](bool vs, std::uint64_t key, const char* s, std::size_t size)
        {
            s_Instance.m_Report.shader(vs, key, s, size);
        },
            [](const blackout::TraceReadback& r, const blackout::TraceTarget& t, const char* tag, float scale)
        {
            s_Instance.image(r, t, tag, scale);
        },
            [](const blackout::TraceReadback& r, const blackout::TraceTarget& t)
        {
            s_Instance.end(r, t);
        }
        };
        static constexpr blackout::KeyboardShortcut s_Shortcut{ [](int key)
        {
            if (key != VK_F3)
                return false;
            const auto& api = *s_Instance.m_API;
            blackout::ServiceRef<blackout::RenderTraceControl> control(api, blackout::RenderTraceControlService);
            if (!control)
                return false;
            control->request();
            ThreadReport::write(api);
            return true;
        } };
        return api.publishService(blackout::RenderTraceService, &s_Trace) &&
               api.publishService("input.keyboard.shortcut.blackout-development", &s_Shortcut);
    }
}

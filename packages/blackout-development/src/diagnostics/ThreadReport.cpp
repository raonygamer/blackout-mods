#include "ThreadReport.hpp"
#include <algorithm>
#include <array>
#include <blackout/GuestInspection.hpp>
#include <blackout/ServiceRef.hpp>
#include <cstdio>

namespace development
{
    void ThreadReport::write(const blackout::ModAPI& api)
    {
        blackout::ServiceRef<blackout::GuestInspection> inspection(api, blackout::GuestInspectionService);
        if (!inspection)
            return;

        struct Report
        {
            const blackout::ModAPI& API;
            const blackout::GuestInspection& Inspection;
        } report{ api, *inspection };

        inspection->visitThreads(&report, [](void* context, const blackout::GuestThreadSample& thread)
        {
            const auto& report = *static_cast<const Report*>(context);
            char line[192];
            std::snprintf(line, sizeof(line), "Guest thread %X: eax %08X ecx %08X edx %08X ebx %08X esp %08X ebp %08X esi %08X edi %08X", thread.ID, thread.EAX, thread.ECX, thread.EDX, thread.EBX, thread.ESP, thread.EBP, thread.ESI, thread.EDI);
            report.API.log(line);
            if (thread.ESP < thread.StackLimit || thread.ESP >= thread.StackTop)
                return;
            std::array<std::uint32_t, 32> words;
            const auto count = std::min(words.size(), (thread.StackTop - thread.ESP) / sizeof(words[0]));
            if (!count || !report.API.readGuest(thread.ESP, words.data(), count * sizeof(words[0])))
                return;
            for (std::size_t i = 0; i < count; ++i)
                if (report.Inspection.isCodeAddress(words[i]))
                {
                    std::snprintf(line, sizeof(line), "  [esp+%03X] %08X", static_cast<unsigned>(i * sizeof(words[0])), words[i]);
                    report.API.log(line);
                }
        });
    }
}

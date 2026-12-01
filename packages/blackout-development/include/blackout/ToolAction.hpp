#pragma once
#include <cstdint>

namespace blackout
{
    // A tool with a fixed set of choices. All text and choices live with the service.
    struct ToolAction
    {
        const char *Label, *Button, *Description;
        const char* const* Choices;
        std::uint32_t Count, DefaultChoice;
        bool (*Available)();
        bool (*Request)(std::uint32_t choice);
    };

    inline constexpr char ToolActionPrefix[] = "development.tool.action.";
}

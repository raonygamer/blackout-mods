#include "RealisticRounds.hpp"
#include "settings/Settings.hpp"
#include <blackout/Context.hpp>
#include <cstdio>
#include <string_view>

namespace gameplay
{
    RealisticRounds RealisticRounds::s_Instance;

    const MuzzleVelocity* RealisticRounds::velocity(std::uint32_t shot)
    {
        if (!Settings::enabled(SettingRow::RealisticSpeeds) || !shot)
            return nullptr;
        const auto definition = blackout::GPointer<Shot>(shot)->Definition;
        const auto arsenal = *Arsenal::Current;
        if (!definition || !arsenal || !arsenal->Weapons)
            return nullptr;
        const auto& weapons = *arsenal->Weapons;
        for (unsigned i = 0; i < weapons.Count; ++i)
        {
            if (weapons.Entries[i].Definition != definition)
                continue;
            for (std::size_t known = 0; known < s_MuzzleVelocities.size(); ++known)
            {
                const auto& entry = s_MuzzleVelocities[known];
                if (entry.Weapon != weapons.Entries[i].ID)
                    continue;
                // once per weapon, so the log shows which speeds took effect
                if (!(m_Reported.fetch_or(1u << known) & (1u << known)))
                {
                    char line[96];
                    std::snprintf(line, sizeof(line), "Realistic rounds: %s at %.0f m/s", entry.Name, entry.Speed);
                    m_API->log(line);
                }
                return &entry;
            }
            break;
        }
        return nullptr;
    }

    void RealisticRounds::launchBullet(X86Context& cpu, std::uint8_t* base)
    {
        const auto shot = *blackout::GPointer<std::uint32_t>(cpu.esp + Ballistics::LaunchShot);
        if (const auto* weapon = velocity(shot))
            *blackout::GPointer<float>(cpu.esp + Ballistics::LaunchSpeed) = weapon->Speed;
        m_LaunchBullet(&cpu, base);
    }

    void RealisticRounds::delayImpact(X86Context& cpu, std::uint8_t* base)
    {
        const auto shot = *blackout::GPointer<std::uint32_t>(cpu.esp + Ballistics::DelayShot);
        // The routine only uses this distance to time the hit, so stretching it sets the speed.
        if (const auto* weapon = velocity(shot))
            *blackout::GPointer<float>(cpu.esp + Ballistics::DelayDistance) *= Ballistics::BulletSpeed / weapon->Speed;
        m_DelayImpact(&cpu, base);
    }

    bool RealisticRounds::publish(const blackout::ModAPI& api)
    {
        constexpr std::string_view supported = "c5bfed25449c8212d7a976f15246e87ead57713f";
        if (!api.ImageSHA1 || supported != api.ImageSHA1 || !blackout::bindGuestMemory(api))
            return false;
        auto& self = s_Instance;
        self.m_API = &api;
        return api.registerHook(Ballistics::LaunchBullet, [](X86Context* cpu, std::uint8_t* base)
        {
            s_Instance.launchBullet(*cpu, base);
        }, &self.m_LaunchBullet) &&
               api.registerHook(Ballistics::DelayImpact, [](X86Context* cpu, std::uint8_t* base)
        {
            s_Instance.delayImpact(*cpu, base);
        }, &self.m_DelayImpact);
    }
}

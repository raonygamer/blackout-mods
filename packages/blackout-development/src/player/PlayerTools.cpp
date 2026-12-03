#include "PlayerTools.hpp"
#include "game/Placement.hpp"
#include "game/Viewpoint.hpp"
#include <algorithm>

namespace development
{
    PlayerTools PlayerTools::s_Instance;

    bool PlayerTools::initialize(const blackout::ModAPI& api)
    {
        if (!api.ImageSHA1 || s_ActorImage != api.ImageSHA1)
            return true;
        s_Instance.m_Available = blackout::bindGuestMemory(api) && Placement::initialize(api);
        return s_Instance.m_Available;
    }

    bool PlayerTools::available()
    {
        return s_Instance.m_Available;
    }

    void PlayerTools::protect(Actor& player)
    {
        if (m_Invulnerable)
        {
            player.Invulnerable = 1;
            m_Protecting = true;
        }
        else if (m_Protecting)
        {
            player.Invulnerable = 0;
            m_Protecting = false;
        }
    }

    // keeps the count of the weapon in hand from falling below the most it has held
    void PlayerTools::supply(Actor& player)
    {
        const auto weapon = player.Weapon;
        const auto slot = weapon ? weapon->Slot : blackout::GPointer<WeaponSlot>{};
        if (!m_Ammunition || !slot)
        {
            m_Slot = 0;
            return;
        }
        if (m_Slot != slot.address() || slot->Ammo > m_Held)
        {
            m_Slot = slot.address();
            m_Held = slot->Ammo;
        }
        else
            slot->Ammo = m_Held;
    }

    void PlayerTools::update(bool gameplay)
    {
        auto& self = s_Instance;
        if (!self.m_Available)
            return;
        const auto player = gameplay ? playerActor() : blackout::GPointer<Actor>{};
        PlayerView view;
        if (player)
        {
            self.protect(*player);
            self.supply(*player);
            self.m_MaximumHealth = std::max(self.m_MaximumHealth, player->Health);
            if (self.m_Heal.exchange(false) && player->LifeState == Actor::Alive)
                player->Health = self.m_MaximumHealth;
            Viewpoint camera;
            if (self.m_Travel.exchange(false) && Viewpoint::read(camera))
            {
                FreeCamera::setFlying(false);
                Placement::move(player, { camera.Position[0], camera.Position[1] - 1.7f, camera.Position[2] }, camera.heading());
            }
            view = { true, player->Health, self.m_MaximumHealth, { player->Position[0], player->Position[1], player->Position[2] } };
        }
        std::lock_guard lock(self.m_Mutex);
        self.m_View = view;
    }

    void PlayerTools::clear()
    {
        auto& self = s_Instance;
        self.m_Heal = self.m_Travel = false;
        self.m_Protecting = false;
        self.m_Slot = 0;
        self.m_MaximumHealth = 0;
        std::lock_guard lock(self.m_Mutex);
        self.m_View = {};
    }

    PlayerView PlayerTools::view()
    {
        std::lock_guard lock(s_Instance.m_Mutex);
        return s_Instance.m_View;
    }

    bool PlayerTools::invulnerable()
    {
        return s_Instance.m_Invulnerable;
    }

    void PlayerTools::setInvulnerable(bool enabled)
    {
        s_Instance.m_Invulnerable = enabled;
    }

    bool PlayerTools::endlessAmmunition()
    {
        return s_Instance.m_Ammunition;
    }

    void PlayerTools::setEndlessAmmunition(bool enabled)
    {
        s_Instance.m_Ammunition = enabled;
    }

    void PlayerTools::heal()
    {
        s_Instance.m_Heal = true;
    }

    void PlayerTools::travelToCamera()
    {
        s_Instance.m_Travel = true;
    }
}

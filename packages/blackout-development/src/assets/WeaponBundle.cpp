#include "WeaponBundle.hpp"
#include <cstring>
namespace development
{
    namespace
    {
        template <class T>
        bool Read(std::span<const std::uint8_t> bytes, std::size_t offset, T& value)
        {
            static_assert(std::is_trivially_copyable_v<T>);
            if (offset > bytes.size() || sizeof(value) > bytes.size() - offset)
                return false;
            std::memcpy(&value, bytes.data() + offset, sizeof(value));
            return true;
        }
        bool ValidDictionary(std::span<const std::uint8_t> bytes)
        {
            WeaponDictionary dictionary;
            if (!Read(bytes, 0, dictionary) || dictionary.Count > 4096)
                return false;
            const auto offset = dictionary.Entries.address();
            if (offset > bytes.size() || dictionary.Count > (bytes.size() - offset) / sizeof(WeaponAsset))
                return false;
            for (std::size_t i = 0; i < dictionary.Count; ++i)
            {
                WeaponAsset entry;
                if (!Read(bytes, offset + i * sizeof(entry), entry) || entry.Model.address() >= bytes.size())
                    return false;
            }
            return true;
        }
    }
    bool WeaponBundle::valid(std::span<const std::uint8_t> bytes)
    {
        WeaponBundle bundle;
        if (bytes.size() < 32 || !Read(bytes, 0, bundle))
            return false;
        for (auto offset : { bundle.Textures.address(), bundle.Geometry.address() })
            if (offset > bytes.size() || !ValidDictionary(bytes.subspan(offset)))
                return false;
        return true;
    }
}

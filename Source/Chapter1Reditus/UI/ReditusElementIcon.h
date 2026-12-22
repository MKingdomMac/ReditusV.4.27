#pragma once

#include "../Data/ReditusEnemyDefinition.h"
#include "Engine/Texture2D.h"

namespace ReditusElementIcon
{
    // The battle and core widgets share the native affinity order and texture names.
    inline UTexture2D* Load(int32 Element)
    {
        using E = EReditusElementAffinity;
        if (Element < 0 || Element > static_cast<int32>(E::Quickening)) return nullptr;
        if (Element == static_cast<int32>(E::Phys))
            return LoadObject<UTexture2D>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Textures/T_PhysicalAttack.T_PhysicalAttack"));

        const FString Name = StaticEnum<E>()->GetNameStringByValue(Element);
        const FString Path = FString::Printf(
            TEXT("/Game/MapSpriteAssets/UI_ICONS/ElementalIcons/T_ElementalIcons_%s.T_ElementalIcons_%s"), *Name, *Name);
        return LoadObject<UTexture2D>(nullptr, *Path);
    }
}

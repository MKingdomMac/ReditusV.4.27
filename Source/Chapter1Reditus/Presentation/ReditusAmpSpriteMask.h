#pragma once

#include "CoreMinimal.h"
#include "Components/PrimitiveComponent.h"

namespace ReditusAmpPresentation
{
    // Only change render state when the sprite enters or leaves an AMP effect.
    // Track this independently from the camera. AMP 1 has no orbit, and KO
    // sprites can remain on screen after leaving the live turn roster.
    class FSpriteMask
    {
        struct FPrevious
        {
            bool Enabled;
            int32 Value;
            ERendererStencilMask WriteMask;
        };
        TMap<TWeakObjectPtr<UPrimitiveComponent>, FPrevious> Previous;

    public:
        enum : int32 { Stencil = 241 };

        void Include(UPrimitiveComponent* Sprite)
        {
            if (!IsValid(Sprite) || Previous.Contains(Sprite)) return;
            Previous.Add(Sprite, FPrevious{bool(Sprite->bRenderCustomDepth), Sprite->CustomDepthStencilValue, Sprite->CustomDepthStencilWriteMask});
            Sprite->SetCustomDepthStencilWriteMask(ERendererStencilMask::ERSM_Default);
            Sprite->SetCustomDepthStencilValue(Stencil);
            Sprite->SetRenderCustomDepth(true);
        }

        bool HasSprites() const { return Previous.Num() > 0; }

        void Restore()
        {
            for (const auto& Pair : Previous)
            {
                auto* Sprite = Pair.Key.Get();
                if (!Sprite || Sprite->CustomDepthStencilValue != Stencil) continue;
                Sprite->SetRenderCustomDepth(Pair.Value.Enabled);
                Sprite->SetCustomDepthStencilValue(Pair.Value.Value);
                Sprite->SetCustomDepthStencilWriteMask(Pair.Value.WriteMask);
            }
            Previous.Reset();
        }
    };
}

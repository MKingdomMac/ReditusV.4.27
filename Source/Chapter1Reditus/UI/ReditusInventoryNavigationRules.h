#pragma once
#include "CoreMinimal.h"

namespace ReditusInventoryNavigation
{
    inline int32 Move(const TArray<bool>& Visible,int32 Current,int32 Direction)
    {
        if (Visible.Num()==0) return INDEX_NONE;
        const int32 Start=FMath::Clamp(Current,0,Visible.Num()-1);
        const int32 Step=Direction<0 ? -1 : 1;
        int32 Found=Visible[Start] ? Start : INDEX_NONE;
        for (int32 I=Found==INDEX_NONE ? Start : Start+Step; Visible.IsValidIndex(I); I+=Step)
            if (Visible[I]) return I;
        if (Found!=INDEX_NONE) return Found;
        for (int32 I=Start-Step; Visible.IsValidIndex(I); I-=Step)
            if (Visible[I]) return I;
        return INDEX_NONE;
    }
}

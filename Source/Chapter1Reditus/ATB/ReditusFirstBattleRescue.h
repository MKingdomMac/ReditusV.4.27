#pragma once

class UReditusATBComponent;

namespace ReditusFirstBattleRescue
{
    // The caller owns the ATB lane and invokes this only between completed work.
    bool TryBegin(UReditusATBComponent& Clock);
}

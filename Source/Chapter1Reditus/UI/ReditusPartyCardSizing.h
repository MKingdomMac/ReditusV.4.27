#pragma once

#include <algorithm>
#include "ReditusBattleHUDPolicy.h"

namespace ReditusPartyCardSizing
{
    constexpr float CardPadding = 5.f;
    constexpr float ScrollbarSpace = 14.f;
    constexpr float DestroyButtonWidth = 236.f;
    constexpr int ActiveSlots = ReditusHUDPolicy::MaxActiveUnits;
    constexpr int ReserveColumns = 4;

    struct FCardSize
    {
        float Width;
        float Height;
    };

    inline FCardSize ForColumns(float Width, int Columns, bool bReserve, float HeightLimit = 138.f)
    {
        const float Available = Width - (bReserve ? ScrollbarSpace : 2.f);
        const float CardWidth = std::max(1.f, (Available / std::max(1, Columns)) - 2.f * CardPadding);
        return {CardWidth, std::min(HeightLimit, CardWidth * 0.48f)};
    }

    struct FPartyLayout
    {
        float Left, Top, Width, Height, Inset, HeaderHeight, ActiveTop, ReserveHeader, ReserveTop, ReserveHeight;
        bool bReserveOverflows;
        FCardSize Card;
    };

    inline FPartyLayout LayoutForRoster(float Width, float Height, int Active, int Reserve, int Capacity, bool bNotice)
    {
        const float Left = Width * 0.075f;
        const float Top = Height * 0.125f;
        const float RosterWidth = Width * 0.56f;
        const float Inset = std::min(18.f, Width * 0.018f);
        const float Header = std::min(48.f, Height * 0.060f);
        const float InnerWidth = RosterWidth - 2.f * Inset;
        const FCardSize Card = ForColumns(InnerWidth, ReserveColumns, true, Height * 0.15f);
        const float CardRow = Card.Height + 2.f * CardPadding;
        const float ActiveTop = Header;
        const float ReserveHeader = ActiveTop + (Active > 0 ? CardRow : 0.f) + Inset;
        const float ReserveTop = ReserveHeader + Header * (bNotice ? 2.f : 1.f);
        const int Slots = std::max(Reserve, Capacity);
        const int Rows = Slots > 0 ? 1 + (Slots - 1) / ReserveColumns : 0;
        const float Limit = std::max(0.f, Height * 0.865f - Top - ReserveTop - Header - Inset);
        const float ReserveContentHeight = Rows * CardRow;
        const float ReserveHeight = std::min(ReserveContentHeight, Limit);
        return {Left, Top, RosterWidth, ReserveTop + ReserveHeight + Header + Inset, Inset, Header,
            ActiveTop, ReserveHeader, ReserveTop, ReserveHeight, ReserveContentHeight > ReserveHeight, Card};
    }
}

#pragma once

#include "ReditusBattleHUDSkin.h"

#include <cctype>
#include <string>

namespace ReditusPausePromptArt
{
    enum class EShape { Key, Xbox, Cross, Circle, Square, Triangle };

    struct FPrompt
    {
        EShape Shape;
        std::string Label;
    };

    inline bool Decode(std::string Name, FPrompt& Prompt)
    {
        for (char& C : Name) C = static_cast<char>(std::tolower(static_cast<unsigned char>(C)));
        if (Name.compare(0, 8, "xboxone_") == 0)
        {
            std::string Label = Name.substr(8);
            if (Label == "left_stick") Label = "ls";
            else if (Label == "right_stick") Label = "rs";
            else if (Label == "windows") Label = "view";
            if (!Label.empty() && Label.size() <= 5 &&
                Label.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789") == std::string::npos)
            {
                Prompt = {EShape::Xbox, Label};
                return true;
            }
        }
        if (Name == "ps4_cross" || Name == "t_xbutton") Prompt = {EShape::Cross, ""};
        else if (Name == "ps4_circle" || Name == "t_circlebutton") Prompt = {EShape::Circle, ""};
        else if (Name == "ps4_square" || Name == "t_squarebutton") Prompt = {EShape::Square, ""};
        else if (Name == "ps4_triangle" || Name == "t_trianglebutton") Prompt = {EShape::Triangle, ""};
        else
        {
            std::string Key;
            if (Name.compare(0, 13, "keyboard_key_") == 0) Key = Name.substr(13);
            else if (Name == "t_e_keyboardbutton" || Name == "t_pushkeyboard_e") Key = "e";
            else if (Name == "t_keyboardb_button") Key = "b";
            else if (Name == "t_zbutton") Key = "z";
            if (Key.empty() || Key.size() > 5 ||
                Key.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789") != std::string::npos) return false;
            Prompt = {EShape::Key, Key};
        }
        return true;
    }

    inline unsigned Letter(char C)
    {
        static constexpr unsigned Letters[] = {
            0x2BED, 0x6BAE, 0x3927, 0x6B6E, 0x79A7, 0x79A4, 0x396B, 0x5BED, 0x7497, 0x2496, 0x5BAD, 0x4927, 0x5FED,
            0x5F7D, 0x7B6F, 0x7BE4, 0x7B6D, 0x6BAD, 0x39CE, 0x7492, 0x5B6F, 0x5B6A, 0x5BFD, 0x5AAD, 0x5A92, 0x72A7
        };
        static constexpr unsigned Digits[] = {0x7B6F, 0x3497, 0x73E7, 0x73CF, 0x5BC9, 0x79CF, 0x79EF, 0x7249, 0x7BEF, 0x7BCF};
        if (C >= 'a' && C <= 'z') return Letters[C - 'a'];
        if (C >= '0' && C <= '9') return Digits[C - '0'];
        return 0;
    }

    inline const char* FullWidthKeyLetter(const std::string& Label)
    {
        if (Label == "q") return "01110" "10001" "10001" "10001" "10101" "10010" "01101";
        if (Label == "x") return "10001" "10001" "01010" "00100" "01010" "10001" "10001";
        if (Label == "z") return "11111" "00001" "00010" "00100" "01000" "10000" "11111";
        return nullptr;
    }

    inline ReditusHUDSkin::Image Render(const FPrompt& Prompt)
    {
        using namespace ReditusHUDSkin;
        constexpr int Size = 48;
        Image Badge(Size, Size);
        const bool bRound = Prompt.Shape != EShape::Key && Prompt.Label.size() <= 1;
        for (int Y = 0; Y < Size; ++Y)
            for (int X = 0; X < Size; ++X)
            {
                const float DX = X - 23.5f;
                const float DY = Y - 23.5f;
                const float Radius = DX * DX + DY * DY;
                const int H = std::min(X, 47 - X), V = std::min(Y, 47 - Y);
                if (bRound ? Radius > 21.f * 21.f : H < 3 || V < 3 || H + V < 10) continue;
                const bool bEdge = bRound ? Radius >= 19.5f * 19.5f : H < 5 || V < 5 || H + V < 13;
                Put(Badge, X, Y, bEdge ? Pixel(174, 128, 61) :
                    Mix(Pixel(42, 32, 25, 246), Pixel(13, 14, 19, 246), Y / 47.f));
            }
        const Pixel Mark(248, 230, 193);
        if (const char* Wide = FullWidthKeyLetter(Prompt.Label))
        {
            constexpr int Scale = 4;
            constexpr int Left = (Size - 5 * Scale) / 2;
            constexpr int Top = (Size - 7 * Scale) / 2;
            for (int Y = 0; Y < 7 * Scale; ++Y)
                for (int X = 0; X < 5 * Scale; ++X)
                    if (Wide[(Y / Scale) * 5 + X / Scale] == '1') Put(Badge, Left + X, Top + Y, Mark);
        }
        else if (!Prompt.Label.empty())
        {
            const auto Count = static_cast<int>(Prompt.Label.size());
            const int Scale = Count == 1 ? 5 : Count < 4 ? 3 : 2;
            const int Left = (Size - (Count * 4 - 1) * Scale) / 2;
            const int Top = (Size - 5 * Scale) / 2;
            for (int Index = 0; Index < Count; ++Index)
            {
                const unsigned Bits = Letter(Prompt.Label[Index]);
                for (int Row = 0; Row < 5; ++Row)
                    for (int Column = 0; Column < 3; ++Column)
                        if ((Bits >> (14 - 3 * Row - Column)) & 1u)
                            for (int DY = 0; DY < Scale; ++DY)
                                for (int DX = 0; DX < Scale; ++DX)
                                    Put(Badge, Left + (4 * Index + Column) * Scale + DX, Top + Row * Scale + DY, Mark);
            }
        }
        else if (Prompt.Shape == EShape::Circle)
        {
            for (int Y = 12; Y <= 35; ++Y)
                for (int X = 12; X <= 35; ++X)
                {
                    const float DX = X - 23.5f, DY = Y - 23.5f;
                    const float Radius = DX * DX + DY * DY;
                    if (Radius >= 8.f * 8.f && Radius <= 11.f * 11.f) Put(Badge, X, Y, Mark);
                }
        }
        else
        {
            for (int D = -1; D <= 1; ++D)
            {
                if (Prompt.Shape == EShape::Cross)
                {
                    Line(Badge, 14, 14 + D, 33, 33 + D, Mark);
                    Line(Badge, 14, 33 + D, 33, 14 + D, Mark);
                }
                else if (Prompt.Shape == EShape::Square)
                {
                    Line(Badge, 15, 15 + D, 32, 15 + D, Mark);
                    Line(Badge, 15, 32 + D, 32, 32 + D, Mark);
                    Line(Badge, 15 + D, 15, 15 + D, 32, Mark);
                    Line(Badge, 32 + D, 15, 32 + D, 32, Mark);
                }
                else if (Prompt.Shape == EShape::Triangle)
                {
                    Line(Badge, 24 + D, 12, 13 + D, 32, Mark);
                    Line(Badge, 24 + D, 12, 34 + D, 32, Mark);
                    Line(Badge, 13, 32 + D, 34, 32 + D, Mark);
                }
            }
        }
        return Badge;
    }
}

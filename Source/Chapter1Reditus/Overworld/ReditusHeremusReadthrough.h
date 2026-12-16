#pragma once

#if WITH_EDITOR
#include "CoreMinimal.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace ReditusReadthrough
{
    struct FPage
    {
        FString Shot, Speaker, First, Second;
        bool bDirection=false;
    };

    // Only the editor reads the manuscript. Nothing here writes to the story save.
    struct FScene
    {
        TArray<FPage> Pages;
        int32 Index=0;
        const FPage* Current() const {return Pages.IsValidIndex(Index) ? &Pages[Index] : nullptr;}
        bool Next() {if(!Current())return false; ++Index; return !Current();}
        void Back() {Index=FMath::Max(0,Index-1);}
        bool Load()
        {
            TArray<FString> Lines;
            FFileHelper::LoadFileToStringArray(Lines,*(FPaths::ProjectDir()/TEXT("ArtSource/Heremus/AfterTheQuicksand.md")));
            return Parse(Lines);
        }
        bool Parse(const TArray<FString>& Lines)
        {
            Index=0; Pages.Reset();
            FString Shot;
            TArray<FPage> Draft;
            for(const auto& Raw:Lines)
            {
                FString Body=Raw.TrimStartAndEnd();
                if(Body==TEXT("## Staging notes"))break;
                if(Body.RemoveFromStart(TEXT("## "))){Shot=Body;continue;}
                if(Shot.IsEmpty() || Body.IsEmpty())continue;
                const bool Cue=Body.RemoveFromStart(TEXT("> "));
                FString Who=TEXT("Direction");
                if(!Cue)
                {
                    FString Dialogue;
                    if(!Body.RemoveFromStart(TEXT("**")) || !Body.Split(TEXT("** "),&Who,&Dialogue))return false;
                    Body=MoveTemp(Dialogue);
                }
                if(Body.IsEmpty() || Who.IsEmpty())return false;
                TArray<FString> Words;
                Body.ParseIntoArrayWS(Words);
                FPage Page{Shot,Who,FString(),FString(),Cue};
                for(const auto& Word:Words)
                {
                    if(Word.Len()>50)return false;
                    if(Page.First.Len()+1+Word.Len()>50 && Page.Second.IsEmpty())Page.Second=Word;
                    else if(!Page.Second.IsEmpty() && Page.Second.Len()+1+Word.Len()>50)
                    {
                        Draft.Add(Page);
                        Page.First=Word; Page.Second.Reset();
                    }
                    else
                    {
                        FString& Line=Page.Second.IsEmpty()?Page.First:Page.Second;
                        if(!Line.IsEmpty())Line+=TEXT(" ");
                        Line+=Word;
                    }
                }
                if(!Page.First.IsEmpty())Draft.Add(MoveTemp(Page));
            }
            Pages=MoveTemp(Draft);
            return Current()!=nullptr;
        }
    };
}
#endif


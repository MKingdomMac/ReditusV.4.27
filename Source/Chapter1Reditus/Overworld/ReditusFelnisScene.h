#pragma once
#include "ReditusRescueLine.h"

namespace ReditusRescue
{
    enum class EGesture : uint8 { Idle, Sink, Hug, Robot, Farewell };
    struct FBeat
    {
        const TCHAR* Speaker;
        const TCHAR* First;
        const TCHAR* Second;
        EGesture Gesture;
    };

    // The two conversations share the rescue panel. Dialogue never advances
    // the sand clock, and a retry resets the line without replaying the intro.
    struct FRescueScene : FLine
    {
        bool bShowDialogue=false;
        bool bFinishSent=false;
        int32 OpeningIndex=0, EndingIndex=0;
        float BeatTime=0;
        const FBeat* Current() const
        {
            if(!bShowDialogue) return nullptr;
            using G=EGesture;
            static const FBeat Opening[]={
                {TEXT("Caesar"),TEXT("I thought Felnis were extinct!"),TEXT("Look! One of them is sinking!"),G::Idle},
                {TEXT("Augustus"),TEXT("It seems they managed to escape from the Reditus."),TEXT(""),G::Idle},
                {TEXT("Caesar"),TEXT("Let's help them. They might be able to show us"),TEXT("the way to Vehere."),G::Idle},
                {TEXT("Augustus"),TEXT("Airloft! You know what to do."),TEXT(""),G::Idle},
                {TEXT("Airloft"),TEXT("Please specify a command."),TEXT(""),G::Idle},
                {TEXT("Augustus"),TEXT("Save the Felnis!"),TEXT(""),G::Sink},
                {TEXT("Airloft"),TEXT("Please define Felnis."),TEXT(""),G::Sink},
                {TEXT("Caesar"),TEXT("Half dog, half cat. The one sinking in the sand"),TEXT("right in front of us!"),G::Sink},
                {TEXT("Airloft"),TEXT("Definition understood."),TEXT("Proceeding to extract the Felnis from the quicksand."),G::Sink}
            };
            static const FBeat Ending[]={
                {TEXT("Augustus"),TEXT("Get it off my leg! What is it doing?!"),TEXT(""),G::Hug},
                {TEXT("Caesar"),TEXT("I believe it's showing you appreciation."),TEXT(""),G::Hug},
                {TEXT("Augustus"),TEXT("The High Priest told us they once spoke our tongue."),TEXT("It's sad they've forgotten how."),G::Hug},
                {TEXT("Airloft"),TEXT("Permission to shock the organic being"),TEXT("restricting my movement?"),G::Hug},
                {TEXT("Caesar"),TEXT("Airloft, do not shock it. It's showing you love."),TEXT(""),G::Hug},
                {TEXT("Airloft"),TEXT("Please define love."),TEXT(""),G::Hug},
                {TEXT("Augustus"),TEXT("When Corydon Deus defeated the Reditus"),TEXT("and exalted the Rediit."),G::Hug},
                {TEXT("Caesar"),TEXT("I want to save the camp so Teresa and I can have"),TEXT("a better life. That's love, too."),G::Hug},
                {TEXT("Caesar"),TEXT("It's when you stop thinking about yourself"),TEXT("and start caring about others."),G::Hug},
                {TEXT("Airloft"),TEXT("The Felnis is preventing me from performing my"),TEXT("duties for you. Therefore, I will shock it."),G::Hug},
                {TEXT("Caesar"),TEXT("Airloft, desist."),TEXT(""),G::Hug},
                {TEXT("Airloft"),TEXT("Desisting."),TEXT(""),G::Hug},
                {TEXT("Augustus"),TEXT("Can you show us the way to Vehere?"),TEXT("Can you understand us?"),G::Idle},
                {TEXT("Felnis"),TEXT("Po!"),TEXT(""),G::Idle},
                {TEXT("The two Felnis"),TEXT("One marches stiffly, clicking like a machine."),TEXT("The other lurches after it, arms outstretched."),G::Robot},
                {TEXT("Augustus"),TEXT("I think they're talking about the Guardian"),TEXT("of the Heremus."),G::Robot},
                {TEXT("Caesar"),TEXT("Maybe that's why they can't show us the way"),TEXT("to Vehere right now."),G::Robot},
                {TEXT("Augustus"),TEXT("The Guardian of the Heremus must be near."),TEXT(""),G::Farewell},
                {TEXT("Caesar"),TEXT("That robot will meet a fierce end to my blade."),TEXT(""),G::Farewell},
                {TEXT("Augustus"),TEXT("It has killed and enslaved many Rediit, Caesar."),TEXT("Brave warriors like you. We should avoid it."),G::Farewell}
            };
            if(State==Stage::Safe)
                return EndingIndex<int32(UE_ARRAY_COUNT(Ending)) ? &Ending[EndingIndex] : nullptr;
            return OpeningIndex<int32(UE_ARRAY_COUNT(Opening)) ? &Opening[OpeningIndex] : nullptr;
        }
        void AdvanceTime(float Dt,float Axis)
        {
            if(Current()){BeatTime+=Dt;return;}
            FLine::Step(Dt,Axis);
        }
        // Only a completed rescue may dismiss the scene as successful.
        bool Confirm(bool bSkip=false)
        {
            if(!Current())
            {
                if(State==Stage::Safe && !bSkip && !bFinishSent)
                {
                    bFinishSent=true;
                    return true;
                }
                if(!bSkip && State!=Stage::Safe) Press();
                return false;
            }
            auto& Index=State==Stage::Safe ? EndingIndex : OpeningIndex;
            EGesture Last=Current()->Gesture;
            do {++Index;} while(bSkip && Current());
            if(!Current() || Last!=Current()->Gesture) BeatTime=0;
            if(State!=Stage::Safe || Current() || bFinishSent) return false;
            bFinishSent=true;
            return true;
        }
    };
}


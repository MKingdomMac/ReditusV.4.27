#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"

class UEdGraphPin;
class UK2Node_CallFunction;

namespace ReditusStoryQuestReferences
{
    struct FReference
    {
        FDataTableRowHandle Quest;
        bool Valid=false;
        bool Dynamic=false;
        FString Error;
    };
    bool IsStoryQuestCall(const UK2Node_CallFunction* Call);
    FReference Inspect(UEdGraphPin* QuestPin);
    FDataTableRowHandle FindMigratedQuest(FName RowName);
    FDataTableRowHandle RecoverMigratedQuest(UEdGraphPin* QuestPin);
    /** Uses object pins for the table, so a saved reference is a real package dependency. */
    bool Write(UEdGraphPin* QuestPin,FDataTableRowHandle Quest,FString& Error);
}

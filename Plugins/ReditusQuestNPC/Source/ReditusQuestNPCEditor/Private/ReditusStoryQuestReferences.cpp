#include "ReditusStoryQuestReferences.h"
#include "ReditusStoryQuestLibrary.h"
#include "ReditusQuestCatalog.h"
#include "EdGraphSchema_K2.h"
#include "K2Node_CallFunction.h"
#include "K2Node_Knot.h"
#include "K2Node_MakeStruct.h"

namespace ReditusStoryQuestReferences
{
    namespace
    {
        UEdGraphPin* Member(UEdGraphPin* Parent,const TCHAR* Name)
        {
            for (auto* Child:Parent->SubPins)
                if (Child && Child->PinName.ToString().EndsWith(FString(TEXT("_"))+Name)) return Child;
            return nullptr;
        }
        FReference Fields(UEdGraphPin* Table,UEdGraphPin* Row)
        {
            FReference Result;
            if (!Table || !Row) { Result.Error=TEXT("Missing table/row member pins.");return Result; }
            if (Table->LinkedTo.Num() || Row->LinkedTo.Num())
            { Result.Valid=Result.Dynamic=true;return Result; }
            Result.Quest.DataTable=Cast<UDataTable>(Table->DefaultObject);
            Result.Quest.RowName=FName(*Row->DefaultValue);
            Result.Valid=ReditusQuestCatalog::Canonical(Result.Quest).DataTable!=nullptr;
            if (!Result.Valid) Result.Error=Result.Quest.DataTable ? TEXT("Missing or uncompiled quest row.") : TEXT("Quest table object pin is empty.");
            return Result;
        }
    }

    bool IsStoryQuestCall(const UK2Node_CallFunction* Call)
    {
        const UFunction* Function=Call ? Call->GetTargetFunction() : nullptr;
        return Function && Function->GetOuterUClass()==UReditusStoryQuestLibrary::StaticClass() && Call->FindPin(TEXT("Quest"),EGPD_Input);
    }

    FDataTableRowHandle FindMigratedQuest(FName RowName)
    {
        auto* Mapping=UReditusStoryQuestLibrary::Registry();
        if (Mapping) for (const auto& Pair:Mapping->GetRowMap())
        {
            const auto& Row=*reinterpret_cast<const FReditusStoryQuestMigrationRow*>(Pair.Value);
            if (Row.Quest.RowName==RowName && ReditusQuestCatalog::Canonical(Row.Quest).DataTable) return Row.Quest;
        }
        return FDataTableRowHandle();
    }

    FReference Inspect(UEdGraphPin* QuestPin)
    {
        FReference Result;
        if (!QuestPin) { Result.Error=TEXT("Missing Quest input.");return Result; }
        if (QuestPin->SubPins.Num()) return Fields(Member(QuestPin,TEXT("DataTable")),Member(QuestPin,TEXT("RowName")));
        if (QuestPin->LinkedTo.Num())
        {
            UEdGraphPin* Source=QuestPin->LinkedTo[0];
            for (int32 I=0;I<32;++I)
            {
                auto* Knot=Cast<UK2Node_Knot>(Source->GetOwningNode());
                if (!Knot || !Knot->GetInputPin()->LinkedTo.Num()) break;
                Source=Knot->GetInputPin()->LinkedTo[0];
            }
            if (auto* Make=Cast<UK2Node_MakeStruct>(Source->GetOwningNode()))
                if (Make->StructType==FDataTableRowHandle::StaticStruct())
                    return Fields(Make->FindPin(TEXT("DataTable")),Make->FindPin(TEXT("RowName")));
            if (auto* Resolve=Cast<UK2Node_CallFunction>(Source->GetOwningNode()))
                if (Resolve->GetTargetFunction() && Resolve->GetTargetFunction()->GetOuterUClass()==UReditusStoryQuestLibrary::StaticClass() &&
                    Resolve->GetFunctionName()==TEXT("ResolveStoryQuest"))
                {
                    auto* Original=Resolve->FindPin(TEXT("OriginalQuest"));
                    if (Original && !Original->LinkedTo.Num())
                    {
                        Result.Quest=UReditusStoryQuestLibrary::ResolveStoryQuest(Cast<UClass>(Original->DefaultObject));
                        Result.Valid=ReditusQuestCatalog::Canonical(Result.Quest).DataTable!=nullptr;
                        if (!Result.Valid) Result.Error=TEXT("Original quest class has no valid migration mapping.");
                        return Result;
                    }
                }
            // Connected caller data is validated at runtime. Report it separately
            // from validated constants; never invent a table for a dynamic input.
            Result.Valid=Result.Dynamic=true;return Result;
        }
        if (!QuestPin->DefaultValue.IsEmpty())
            FDataTableRowHandle::StaticStruct()->ImportText(*QuestPin->DefaultValue,&Result.Quest,nullptr,PPF_None,nullptr,TEXT("Story quest reference"));
        Result.Valid=ReditusQuestCatalog::Canonical(Result.Quest).DataTable!=nullptr;
        if (!Result.Valid) Result.Error=Result.Quest.DataTable ? TEXT("Missing or uncompiled quest row.") : TEXT("Quest literal has no data table.");
        return Result;
    }

    FDataTableRowHandle RecoverMigratedQuest(UEdGraphPin* QuestPin)
    {
        const auto Ref=Inspect(QuestPin);
        if (Ref.Dynamic) return FDataTableRowHandle();
        FName RowName=Ref.Quest.RowName;
        if (RowName.IsNone() && QuestPin && QuestPin->SubPins.Num())
        {
            // UE4 can reload a split row selector as None. Only recover its exact
            // original identity, retained in the hidden migrated parent literal.
            FDataTableRowHandle Original;
            FDataTableRowHandle::StaticStruct()->ImportText(*QuestPin->DefaultValue,&Original,nullptr,PPF_None,nullptr,TEXT("Original migrated quest"));
            RowName=Original.RowName;
        }
        const auto Target=FindMigratedQuest(RowName);
        if (Ref.Quest.DataTable && Ref.Quest.DataTable!=Target.DataTable) return FDataTableRowHandle();
        return Target;
    }

    bool Write(UEdGraphPin* QuestPin,FDataTableRowHandle Quest,FString& Error)
    {
        if (!QuestPin || !ReditusQuestCatalog::Canonical(Quest).DataTable)
        { Error=TEXT("Refusing to write an invalid quest reference.");return false; }
        auto* Graph=QuestPin->GetOwningNode()->GetGraph();
        const auto* Schema=Cast<UEdGraphSchema_K2>(Graph->GetSchema());
        if (!Schema) { Error=TEXT("Quest input is not a K2 graph.");return false; }
        UEdGraphPin* Table=nullptr;UEdGraphPin* Row=nullptr;
        if (QuestPin->SubPins.Num())
        {
            Table=Member(QuestPin,TEXT("DataTable"));Row=Member(QuestPin,TEXT("RowName"));
            if (!Table || !Row || Table->LinkedTo.Num() || Row->LinkedTo.Num())
            { Error=TEXT("Refusing to replace linked split-pin inputs.");return false; }
            // Keep the editable fields on an explicit Make node. The generic
            // split call-pin row selector did not retain its row after reload.
            Schema->RecombinePin(QuestPin);Table=nullptr;Row=nullptr;
        }
        if (QuestPin->LinkedTo.Num())
        {
            auto* Make=Cast<UK2Node_MakeStruct>(QuestPin->LinkedTo[0]->GetOwningNode());
            if (!Make || Make->StructType!=FDataTableRowHandle::StaticStruct())
            { Error=TEXT("Refusing to replace a dynamic quest input.");return false; }
            Table=Make->FindPin(TEXT("DataTable"));Row=Make->FindPin(TEXT("RowName"));
            if (!Table || !Row || Table->LinkedTo.Num() || Row->LinkedTo.Num())
            { Error=TEXT("Refusing to replace linked handle members.");return false; }
        }
        else
        {
            // A Make node owns a real DefaultObject reference to the catalogue.
            // An opaque struct string is not sufficient for Blueprint asset remapping.
            auto* Make=NewObject<UK2Node_MakeStruct>(Graph,NAME_None,RF_Transactional);
            Graph->AddNode(Make,false,false);Make->CreateNewGuid();Make->PostPlacedNewNode();
            Make->StructType=FDataTableRowHandle::StaticStruct();Make->bMadeAfterOverridePinRemoval=true;
            Make->NodePosX=QuestPin->GetOwningNode()->NodePosX-340;Make->NodePosY=QuestPin->GetOwningNode()->NodePosY+120;
            Make->AllocateDefaultPins();
            Table=Make->FindPin(TEXT("DataTable"));Row=Make->FindPin(TEXT("RowName"));
            UEdGraphPin* Output=nullptr;for (auto* Pin:Make->Pins) if (Pin && Pin->Direction==EGPD_Output) { Output=Pin;break; }
            if (!Output || !Table || !Row || !Schema->TryCreateConnection(Output,QuestPin))
            { Error=TEXT("Could not connect the explicit quest handle.");return false; }
            QuestPin->DefaultValue.Reset();
        }
        Table->Modify();Row->Modify();QuestPin->Modify();
        Schema->TrySetDefaultObject(*Table,const_cast<UDataTable*>(Quest.DataTable));
        Schema->TrySetDefaultValue(*Row,Quest.RowName.ToString());
        const auto Check=Inspect(QuestPin);
        if (!Check.Valid || Check.Dynamic || !(Check.Quest==Quest))
        { Error=TEXT("Written quest handle failed validation: ")+Check.Error;return false; }
        return true;
    }
}

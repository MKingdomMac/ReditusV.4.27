#include "DetailWidgetRow.h"
#include "IDetailChildrenBuilder.h"
#include "IPropertyTypeCustomization.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"
#include "ReditusRecipeLibrary.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
    class FRecipeRowPicker final : public IPropertyTypeCustomization
    {
        struct FItem
        {
            TWeakObjectPtr<UDataTable> Table;
            FName Row;
            FText Label;
        };
        using FChoice = TSharedPtr<FItem>;

    public:
        explicit FRecipeRowPicker(bool bInIngredient) : bIngredient(bInIngredient) {}

        void CustomizeHeader(TSharedRef<IPropertyHandle> Handle, FDetailWidgetRow& Header,
            IPropertyTypeCustomizationUtils&) override
        {
            Header.NameContent()[Handle->CreatePropertyNameWidget(bIngredient ? FText::GetEmpty()
                : NSLOCTEXT("ReditusCrafting", "RecipeItems", "Recipe Items"))];
            if (!bIngredient) return;
            const auto Item = Handle->GetChildHandle(TEXT("Item"));
            const auto Quantity = Handle->GetChildHandle(TEXT("Quantity"));
            if (!Item.IsValid() || !Quantity.IsValid()) return;

            Header.ValueContent().MinDesiredWidth(350)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1.f)
                [
                    MakePicker(Item.ToSharedRef())
                ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 5, 0)
                [
                    Quantity->CreatePropertyNameWidget()
                ]
                + SHorizontalBox::Slot().AutoWidth()
                [
                    SNew(SBox).WidthOverride(68)
                    [
                        Quantity->CreatePropertyValueWidget()
                    ]
                ]
            ];
        }

        void CustomizeChildren(TSharedRef<IPropertyHandle> Handle, IDetailChildrenBuilder& Children,
            IPropertyTypeCustomizationUtils&) override
        {
            if (bIngredient) return;
            const auto Item = Handle->GetChildHandle(TEXT("CraftedItem"));
            const auto Ingredients = Handle->GetChildHandle(TEXT("Ingredients"));
            if (!Item.IsValid() || !Ingredients.IsValid()) return;
            Children.AddCustomRow(Item->GetPropertyDisplayName())
                .NameContent()[Item->CreatePropertyNameWidget()]
                .ValueContent().MinDesiredWidth(260)[MakePicker(Item.ToSharedRef())];
            Children.AddProperty(Ingredients.ToSharedRef());
        }

    private:
        TSharedRef<SWidget> MakePicker(const TSharedRef<IPropertyHandle>& Item)
        {
            Choices.Reset();
            Choices.Add(MakeShared<FItem>(FItem{nullptr, NAME_None, NSLOCTEXT("ReditusCrafting", "NoItem", "None")}));
            for (const TCHAR* Name : {TEXT("DT_MiscItems"), TEXT("DT_UsableItems"), TEXT("DT_Equipment")})
            {
                if (bIngredient && FCString::Strcmp(Name, TEXT("DT_MiscItems")) != 0) continue;
                const FString Path = FString::Printf(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/%s.%s"), Name, Name);
                auto* Table = LoadObject<UDataTable>(nullptr, *Path);
                if (!Table) continue;
                auto Rows = Table->GetRowNames();
                Rows.Sort(FNameLexicalLess());
                for (FName Row : Rows)
                {
                    const FText Label = bIngredient ? FText::FromName(Row) :
                        FText::Format(NSLOCTEXT("ReditusCrafting", "ItemAndTable", "{0}   ({1})"),
                            FText::FromName(Row), FText::FromString(Name));
                    Choices.Add(MakeShared<FItem>(FItem{Table, Row, Label}));
                }
            }
            const auto RowName = Item->GetChildHandle(TEXT("RowName"));
            return SNew(SComboBox<FChoice>)
                .OptionsSource(&Choices)
                .OnGenerateWidget_Lambda([](FChoice Choice) -> TSharedRef<SWidget>
                {
                    return SNew(STextBlock).Text(Choice->Label);
                })
                .OnSelectionChanged_Lambda([Item](FChoice Choice, ESelectInfo::Type)
                {
                    if (!Choice) return;
                    FDataTableRowHandle Value;
                    Value.DataTable = Choice->Table.Get();
                    Value.RowName = Choice->Row;
                    FString Exported;
                    FDataTableRowHandle::StaticStruct()->ExportText(Exported, &Value, nullptr, nullptr, PPF_None, nullptr);
                    Item->SetValueFromFormattedString(Exported);
                })
                [
                    SNew(STextBlock).Text_Lambda([RowName]
                    {
                        FName Row;
                        if (RowName.IsValid()) RowName->GetValue(Row);
                        return FText::FromName(Row);
                    })
                ];
        }

        bool bIngredient;
        TArray<FChoice> Choices;
    };
}

void RegisterReditusRecipePicker()
{
    auto& Properties = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
    Properties.RegisterCustomPropertyTypeLayout(FReditusRecipeItems::StaticStruct()->GetFName(),
        FOnGetPropertyTypeCustomizationInstance::CreateLambda([]() -> TSharedRef<IPropertyTypeCustomization>
        {
            return MakeShared<FRecipeRowPicker>(false);
        }));
    Properties.RegisterCustomPropertyTypeLayout(FReditusRecipeIngredient::StaticStruct()->GetFName(),
        FOnGetPropertyTypeCustomizationInstance::CreateLambda([]() -> TSharedRef<IPropertyTypeCustomization>
        {
            return MakeShared<FRecipeRowPicker>(true);
        }));
}

void UnregisterReditusRecipePicker()
{
    auto* Properties = FModuleManager::GetModulePtr<FPropertyEditorModule>(TEXT("PropertyEditor"));
    if (!Properties) return;
    Properties->UnregisterCustomPropertyTypeLayout(FReditusRecipeItems::StaticStruct()->GetFName());
    Properties->UnregisterCustomPropertyTypeLayout(FReditusRecipeIngredient::StaticStruct()->GetFName());
}

#include "DetailWidgetRow.h"
#include "Engine/DataTable.h"
#include "IPropertyTypeCustomization.h"
#include "PropertyCustomizationHelpers.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"

namespace
{
    FString CatalogsFor(const IPropertyHandle& Handle)
    {
        static const FName Key(TEXT("ReditusEnemyCatalog"));
        const FString& Catalogs = Handle.GetMetaData(Key);
        if (!Catalogs.IsEmpty()) return Catalogs;
        const auto Parent = Handle.GetParentHandle();
        return Parent.IsValid() ? Parent->GetMetaData(Key) : FString();
    }

    class FEnemyRowIdentifier final : public IPropertyTypeIdentifier
    {
    public:
        bool IsPropertyTypeCustomized(const IPropertyHandle& Handle) const override
        {
            return !CatalogsFor(Handle).IsEmpty();
        }
    };

    FString RowLabel(const UDataTable* Table, FName Row, bool bShowCatalog)
    {
        if (Row.IsNone()) return TEXT("None");
        return bShowCatalog && Table ? FString::Printf(TEXT("%s (%s)"), *Row.ToString(), *Table->GetName()) : Row.ToString();
    }

    class FEnemyRowPicker final : public IPropertyTypeCustomization
    {
        struct FChoice
        {
            TSoftObjectPtr<UDataTable> Table;
            FName Row;
        };

    public:
        void CustomizeHeader(TSharedRef<IPropertyHandle> Handle, FDetailWidgetRow& Header,
            IPropertyTypeCustomizationUtils&) override
        {
            TArray<FString> Catalogs;
            CatalogsFor(*Handle).ParseIntoArray(Catalogs, TEXT(","), true);
            const bool bShowCatalog = Catalogs.Num() > 1;
            const auto Choices = MakeShared<TMap<FString, FChoice>>();
            FPropertyComboBoxArgs Combo;
            Combo.PropertyHandle = Handle;
            Combo.ShowSearchForItemCount = 2;
            Combo.OnGetStrings = FOnGetPropertyComboBoxStrings::CreateLambda(
                [Choices, Catalogs, bShowCatalog](TArray<TSharedPtr<FString>>& Strings, TArray<TSharedPtr<SToolTip>>&, TArray<bool>& Restricted)
                {
                    Choices->Reset();
                    Strings.Add(MakeShared<FString>(TEXT("None")));
                    Restricted.Add(false);
                    for (const FString& Name : Catalogs)
                    {
                        const FString Path = FString::Printf(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/%s.%s"), *Name, *Name);
                        auto* Table = LoadObject<UDataTable>(nullptr, *Path);
                        if (!Table) continue;
                        TArray<FName> Rows = Table->GetRowNames();
                        Rows.Sort(FNameLexicalLess());
                        for (FName Row : Rows)
                        {
                            const FString Label = RowLabel(Table, Row, bShowCatalog);
                            Choices->Add(Label, FChoice{Table, Row});
                            Strings.Add(MakeShared<FString>(Label));
                            Restricted.Add(false);
                        }
                    }
                });
            Combo.OnGetValue = FOnGetPropertyComboBoxValue::CreateLambda([Handle, bShowCatalog]() -> FString
            {
                const auto RowName = Handle->GetChildHandle(TEXT("RowName"));
                const auto Catalog = Handle->GetChildHandle(TEXT("DataTable"));
                FName Row;
                UObject* Table = nullptr;
                if (RowName && RowName->GetValue(Row) == FPropertyAccess::MultipleValues) return TEXT("Multiple Values");
                if (Catalog && Catalog->GetValue(Table) == FPropertyAccess::MultipleValues) return TEXT("Multiple Values");
                return RowLabel(Cast<UDataTable>(Table), Row, bShowCatalog);
            });
            Combo.OnValueSelected = FOnPropertyComboBoxValueSelected::CreateLambda([Handle, Choices](const FString& Label)
            {
                FDataTableRowHandle Value;
                if (Label != TEXT("None"))
                {
                    const FChoice* Selected = Choices->Find(Label);
                    if (!Selected) return;
                    Value.DataTable = Selected->Table.LoadSynchronous();
                    Value.RowName = Selected->Row;
                    if (!Value.DataTable || !Value.DataTable->FindRowUnchecked(Value.RowName)) return;
                }
                // The property combo re-selects its current value when it opens.
                // Only write an actual change to the row or the selected table.
                const auto RowName = Handle->GetChildHandle(TEXT("RowName"));
                const auto Catalog = Handle->GetChildHandle(TEXT("DataTable"));
                FName CurrentName;
                UObject* CurrentTable = nullptr;
                if (RowName && Catalog && RowName->GetValue(CurrentName) == FPropertyAccess::Success &&
                    Catalog->GetValue(CurrentTable) == FPropertyAccess::Success && CurrentName == Value.RowName &&
                    (CurrentName.IsNone() || CurrentTable == Value.DataTable)) return;

                FString Exported;
                FDataTableRowHandle::StaticStruct()->ExportText(Exported, &Value, nullptr, nullptr, PPF_None, nullptr);
                Handle->SetValueFromFormattedString(Exported);
            });
            Header.NameContent()[Handle->CreatePropertyNameWidget()]
                .ValueContent().MinDesiredWidth(260)[PropertyCustomizationHelpers::MakePropertyComboBox(Combo)];
        }

        void CustomizeChildren(TSharedRef<IPropertyHandle>, IDetailChildrenBuilder&, IPropertyTypeCustomizationUtils&) override {}
    };

    TSharedPtr<IPropertyTypeIdentifier> Identifier;
}

void RegisterReditusEnemyRowPickers()
{
    Identifier = MakeShared<FEnemyRowIdentifier>();
    auto& Properties = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
    Properties.RegisterCustomPropertyTypeLayout(FDataTableRowHandle::StaticStruct()->GetFName(),
        FOnGetPropertyTypeCustomizationInstance::CreateLambda([]() -> TSharedRef<IPropertyTypeCustomization>
        {
            return MakeShared<FEnemyRowPicker>();
        }), Identifier);
}

void UnregisterReditusEnemyRowPickers()
{
    if (auto* Properties = FModuleManager::GetModulePtr<FPropertyEditorModule>(TEXT("PropertyEditor")))
        Properties->UnregisterCustomPropertyTypeLayout(FDataTableRowHandle::StaticStruct()->GetFName(), Identifier);
    Identifier.Reset();
}

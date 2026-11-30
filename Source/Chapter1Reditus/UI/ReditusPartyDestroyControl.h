#pragma once

#include "Blueprint/UserWidget.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"
#include "ReditusPartyDestroyControl.generated.h"

class UHorizontalBox;
class UImage;

UCLASS()
class UReditusPartyDestroyControl : public UUserWidget
{
    GENERATED_BODY()

public:
    void Configure(UUserWidget* PartyView, const FSlateBrush& Normal, const FSlateBrush& Highlighted,
        const FSlateBrush& Keyboard, const FSlateBrush& Xbox, const FSlateBrush& PlayStation, FSlateFontInfo LabelFont);
    void Refresh();

    UFUNCTION()
    void OpenConfirmation();

private:
    void CloseConfirmation(bool bRestoreFocus);
    void NativeDestruct() override;

    UFUNCTION()
    void ConfirmDestroy();

    UFUNCTION()
    void CancelDestroy();

    TWeakObjectPtr<UUserWidget> Party;
    TWeakObjectPtr<UUserWidget> Confirmation;
    FName ConfirmedCharacter;
    bool bPartyWasEnabled = true;
    bool bPartyWasBlocked = false;
    bool bKeyboardGlyph = true;

    UPROPERTY(Transient)
    UImage* KeyboardShortcut = nullptr;

    UPROPERTY(Transient)
    UHorizontalBox* ControllerShortcuts = nullptr;
};

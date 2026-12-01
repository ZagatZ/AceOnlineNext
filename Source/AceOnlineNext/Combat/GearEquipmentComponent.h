#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/GearEquipmentTypes.h"
#include "GearEquipmentComponent.generated.h"

/**
 * Replicated AceOnline Equipment, Enchanting (+0 to +15), Prefix/Suffix Gamble,
 * and Instant Repair Kit (Shield / Energy / SP) component attached to AGearPawn.
 */
UCLASS(ClassGroup = (AceOnline), meta = (BlueprintSpawnableComponent))
class ACEONLINENEXT_API UGearEquipmentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGearEquipmentComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintPure, Category = "Equipment")
	const FAceLoadoutState& GetLoadout() const { return Loadout; }

	void RestoreLoadout(const FAceLoadoutState& SavedLoadout);

	/** Attempt AceOnline-style enchant on slot (0 = Standard, 1 = Advanced, 2 = Armor). */
	void TryEnchantSlot(int32 SlotIndex);

	/** Gamble prefix/suffix modifiers on Standard or Advanced weapon for 300 SPI. */
	void TryGambleWeapon(bool bAdvancedWeapon);

	/** Purchase a resupply bundle (+5 Shield/Energy/SP kits & +1 Protect Card) for 600 SPI. */
	void TryBuySupplyBundle();

	/** Consume instant repair kit (0 = Shield [Z], 1 = Energy [X], 2 = SP [V]). */
	void TryUseRepairKit(int32 KitType);

	/** Grant bonus kits & Protect Cards from PvE Boss drops. */
	void GrantBonusLoot(int32 ExtraKits, int32 ExtraProtectCards);

	UFUNCTION(BlueprintPure, Category = "Equipment|Kits")
	float GetKitCooldownRatio() const { return KitCooldown > 0.f ? FMath::Clamp(1.f - (KitCooldownRemaining / KitCooldown), 0.f, 1.f) : 1.f; }

protected:
	UPROPERTY(ReplicatedUsing = OnRep_Loadout)
	FAceLoadoutState Loadout;

	UFUNCTION()
	void OnRep_Loadout();

private:
	void NotifyOwnerChanged();

	float KitCooldown = 4.0f;
	float KitCooldownRemaining = 0.f;
};

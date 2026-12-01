#include "Combat/GearEquipmentComponent.h"
#include "Gear/GearPawn.h"
#include "Net/UnrealNetwork.h"

UGearEquipmentComponent::UGearEquipmentComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UGearEquipmentComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UGearEquipmentComponent, Loadout);
}

void UGearEquipmentComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (KitCooldownRemaining > 0.f)
	{
		KitCooldownRemaining = FMath::Max(0.f, KitCooldownRemaining - DeltaTime);
	}
}

void UGearEquipmentComponent::RestoreLoadout(const FAceLoadoutState& SavedLoadout)
{
	Loadout = SavedLoadout;
	NotifyOwnerChanged();
}

void UGearEquipmentComponent::OnRep_Loadout()
{
	NotifyOwnerChanged();
}

void UGearEquipmentComponent::NotifyOwnerChanged()
{
	if (AGearPawn* OwnerGear = Cast<AGearPawn>(GetOwner()))
	{
		OwnerGear->OnEquipmentChanged();
	}
}

void UGearEquipmentComponent::TryEnchantSlot(int32 SlotIndex)
{
	AGearPawn* OwnerGear = Cast<AGearPawn>(GetOwner());
	if (!OwnerGear || !OwnerGear->HasAuthority())
	{
		return;
	}

	int32* EnchantPtr = nullptr;
	FString SlotName;

	if (SlotIndex == 0)      { EnchantPtr = &Loadout.StandardEnchant; SlotName = TEXT("Standard Weapon"); }
	else if (SlotIndex == 1) { EnchantPtr = &Loadout.AdvancedEnchant; SlotName = TEXT("Advanced Missiles"); }
	else if (SlotIndex == 2) { EnchantPtr = &Loadout.ArmorEnchant;    SlotName = TEXT("Armor"); }
	else return;

	if (*EnchantPtr >= 15)
	{
		OwnerGear->ClientNotifyCombatEvent(SlotName + TEXT(" is already MAX +15!"), FLinearColor(1.f, 0.85f, 0.2f, 1.f));
		return;
	}

	const int32 Cost = AceEquipmentHelpers::GetEnchantSPICost(*EnchantPtr);
	if (!OwnerGear->TrySpendSPI(Cost))
	{
		OwnerGear->ClientNotifyCombatEvent(FString::Printf(TEXT("Need %d SPI to enchant %s!"), Cost, *SlotName), FLinearColor(1.f, 0.35f, 0.3f, 1.f));
		return;
	}

	const float Chance = AceEquipmentHelpers::GetEnchantSuccessChance(*EnchantPtr);
	const bool bRisky = (*EnchantPtr >= 5);

	if (FMath::FRand() <= Chance)
	{
		++(*EnchantPtr);
		NotifyOwnerChanged();
		OwnerGear->SavePilotProfile();
		OwnerGear->ClientNotifyCombatEvent(
			FString::Printf(TEXT("ENCHANT SUCCESS! %s -> +%d!"), *SlotName, *EnchantPtr),
			FLinearColor(0.3f, 1.f, 0.45f, 1.f)
		);
	}
	else
	{
		if (bRisky && Loadout.ProtectCards > 0)
		{
			--Loadout.ProtectCards;
			OwnerGear->SavePilotProfile();
			OwnerGear->ClientNotifyCombatEvent(
				FString::Printf(TEXT("ENCHANT FAILED — Protect Card SAVED %s (+%d)! (%d cards left)"), *SlotName, *EnchantPtr, Loadout.ProtectCards),
				FLinearColor(1.f, 0.78f, 0.2f, 1.f)
			);
		}
		else
		{
			// Classic AceOnline heartbreak: drops back to +5 if unprotected above +5!
			*EnchantPtr = FMath::Min(*EnchantPtr, 5);
			NotifyOwnerChanged();
			OwnerGear->SavePilotProfile();
			OwnerGear->ClientNotifyCombatEvent(
				FString::Printf(TEXT("ENCHANT FAILED! %s destabilized back to +%d!"), *SlotName, *EnchantPtr),
				FLinearColor(1.f, 0.25f, 0.25f, 1.f)
			);
		}
	}
}

void UGearEquipmentComponent::TryGambleWeapon(bool bAdvancedWeapon)
{
	AGearPawn* OwnerGear = Cast<AGearPawn>(GetOwner());
	if (!OwnerGear || !OwnerGear->HasAuthority())
	{
		return;
	}

	const int32 GambleCost = 300;
	if (!OwnerGear->TrySpendSPI(GambleCost))
	{
		OwnerGear->ClientNotifyCombatEvent(TEXT("Need 300 SPI for Gamble Card!"), FLinearColor(1.f, 0.35f, 0.3f, 1.f));
		return;
	}

	const EAceWeaponPrefix NewPre = static_cast<EAceWeaponPrefix>(FMath::RandRange(1, 4));
	const EAceWeaponSuffix NewSuf = static_cast<EAceWeaponSuffix>(FMath::RandRange(1, 4));

	if (bAdvancedWeapon)
	{
		Loadout.AdvancedPrefix = NewPre;
		Loadout.AdvancedSuffix = NewSuf;
	}
	else
	{
		Loadout.StandardPrefix = NewPre;
		Loadout.StandardSuffix = NewSuf;
	}

	NotifyOwnerChanged();
	OwnerGear->SavePilotProfile();

	const FString Title = bAdvancedWeapon
		? AceEquipmentHelpers::FormatWeaponTitle(TEXT("Bawoo"), Loadout.AdvancedEnchant, Loadout.AdvancedPrefix, Loadout.AdvancedSuffix)
		: AceEquipmentHelpers::FormatWeaponTitle(TEXT("Vulcan"), Loadout.StandardEnchant, Loadout.StandardPrefix, Loadout.StandardSuffix);

	OwnerGear->ClientNotifyCombatEvent(
		FString::Printf(TEXT("GAMBLE ROLL: %s!"), *Title),
		FLinearColor(0.85f, 0.45f, 1.f, 1.f)
	);
}

void UGearEquipmentComponent::TryBuySupplyBundle()
{
	AGearPawn* OwnerGear = Cast<AGearPawn>(GetOwner());
	if (!OwnerGear || !OwnerGear->HasAuthority())
	{
		return;
	}

	const int32 BundleCost = 600;
	if (!OwnerGear->TrySpendSPI(BundleCost))
	{
		OwnerGear->ClientNotifyCombatEvent(TEXT("Need 600 SPI for Hangar Supply Bundle!"), FLinearColor(1.f, 0.35f, 0.3f, 1.f));
		return;
	}

	Loadout.ShieldKits += 5;
	Loadout.EnergyKits += 5;
	Loadout.SPKits += 5;
	Loadout.ProtectCards += 1;
	OwnerGear->SavePilotProfile();

	OwnerGear->ClientNotifyCombatEvent(
		TEXT("BOUGHT: +5 Shield/Energy/SP Kits & +1 Enchant Protect Card (-600 SPI)"),
		FLinearColor(0.35f, 0.95f, 1.f, 1.f)
	);
}

void UGearEquipmentComponent::TryUseRepairKit(int32 KitType)
{
	AGearPawn* OwnerGear = Cast<AGearPawn>(GetOwner());
	if (!OwnerGear || !OwnerGear->HasAuthority() || OwnerGear->IsDead())
	{
		return;
	}

	if (KitCooldownRemaining > 0.f)
	{
		return;
	}

	if (KitType == 0 && Loadout.ShieldKits > 0)
	{
		--Loadout.ShieldKits;
		OwnerGear->ReceiveBaseDockRepair(OwnerGear->GetEffectiveMaxShield() * 0.45f, 0.f, 0.f, 0.f);
		KitCooldownRemaining = KitCooldown;
		OwnerGear->ClientNotifyCombatEvent(FString::Printf(TEXT("SHIELD KIT USED (+45%% Shield | %d left)"), Loadout.ShieldKits), FLinearColor(0.25f, 0.75f, 1.f, 1.f));
	}
	else if (KitType == 1 && Loadout.EnergyKits > 0)
	{
		--Loadout.EnergyKits;
		OwnerGear->ReceiveBaseDockRepair(0.f, OwnerGear->GetEffectiveMaxEnergy() * 0.45f, 0.f, 0.f);
		KitCooldownRemaining = KitCooldown;
		OwnerGear->ClientNotifyCombatEvent(FString::Printf(TEXT("ENERGY KIT USED (+45%% Energy | %d left)"), Loadout.EnergyKits), FLinearColor(0.3f, 1.f, 0.45f, 1.f));
	}
	else if (KitType == 2 && Loadout.SPKits > 0)
	{
		--Loadout.SPKits;
		OwnerGear->ReceiveBaseDockRepair(0.f, 0.f, OwnerGear->GetEffectiveMaxSP() * 0.55f, 35.f);
		KitCooldownRemaining = KitCooldown;
		OwnerGear->ClientNotifyCombatEvent(FString::Printf(TEXT("SP KIT USED (+55%% SP | %d left)"), Loadout.SPKits), FLinearColor(0.8f, 0.45f, 1.f, 1.f));
	}
	else
	{
		OwnerGear->ClientNotifyCombatEvent(TEXT("Out of Kits! Press [B] to buy Supply Bundle (600 SPI)"), FLinearColor(1.f, 0.6f, 0.25f, 1.f));
	}
}

void UGearEquipmentComponent::GrantBonusLoot(int32 ExtraKits, int32 ExtraProtectCards)
{
	AGearPawn* OwnerGear = Cast<AGearPawn>(GetOwner());
	if (!OwnerGear || !OwnerGear->HasAuthority())
	{
		return;
	}

	Loadout.ShieldKits += ExtraKits;
	Loadout.EnergyKits += ExtraKits;
	Loadout.SPKits += ExtraKits;
	Loadout.ProtectCards += ExtraProtectCards;
	OwnerGear->SavePilotProfile();
}

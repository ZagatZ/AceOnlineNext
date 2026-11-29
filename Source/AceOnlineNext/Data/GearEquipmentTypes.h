#pragma once

#include "CoreMinimal.h"
#include "GearEquipmentTypes.generated.h"

/**
 * Equipment slots modeled after AceOnline's 6 core Gear hardware bays.
 */
UENUM(BlueprintType)
enum class EAceEquipSlot : uint8
{
	StandardWeapon = 0 UMETA(DisplayName = "Standard Weapon"),
	AdvancedWeapon = 1 UMETA(DisplayName = "Advanced Weapon (Missiles)"),
	Armor          = 2 UMETA(DisplayName = "Armor / Binder"),
	Engine         = 3 UMETA(DisplayName = "Engine"),
	Radar          = 4 UMETA(DisplayName = "Radar"),
	CPU            = 5 UMETA(DisplayName = "CPU")
};

/**
 * Classic AceOnline-style Weapon Prefix modifiers (rolled via Gamble Cards).
 */
UENUM(BlueprintType)
enum class EAceWeaponPrefix : uint8
{
	None     UMETA(DisplayName = "Standard"),
	Hyper    UMETA(DisplayName = "Hyper (+18% Fire Rate)"),
	Vanguard UMETA(DisplayName = "Vanguard (+22% Damage)"),
	Hawkeye  UMETA(DisplayName = "Hawkeye (+25% Range & Speed)"),
	Sonic    UMETA(DisplayName = "Sonic (+12% Dmg, +12% Fire Rate)")
};

/**
 * Classic AceOnline-style Weapon Suffix modifiers (rolled via Gamble Cards).
 */
UENUM(BlueprintType)
enum class EAceWeaponSuffix : uint8
{
	None          UMETA(DisplayName = ""),
	OfDestruction UMETA(DisplayName = "of Destruction (+20% Dmg)"),
	OfReattack    UMETA(DisplayName = "of Reattack (+20% Fire Rate)"),
	OfSalvo       UMETA(DisplayName = "of Salvo (+1 Extra Missile)"),
	OfCooling     UMETA(DisplayName = "of Cooling (-30% Overheat)")
};

/**
 * Formation flight patterns from AceOnline squadron play.
 */
UENUM(BlueprintType)
enum class EAceFormationType : uint8
{
	None     = 0 UMETA(DisplayName = "Solo Flight"),
	Triangle = 1 UMETA(DisplayName = "Triangle Formation (+15% Attack)"),
	Arrow    = 2 UMETA(DisplayName = "Arrow Formation (+15% Speed & Boost)"),
	Diamond  = 3 UMETA(DisplayName = "Diamond Formation (+18% Defense)"),
	Star     = 4 UMETA(DisplayName = "Star Formation (+10% Evasion & Shield Regen)")
};

/**
 * Replicated player equipment & enchanting loadout (+0 to +15).
 */
USTRUCT(BlueprintType)
struct FAceLoadoutState
{
	GENERATED_BODY()

	// Enchant levels (+0 to +15; safe up to +5, risky gamble +6 to +15!)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enchant")
	int32 StandardEnchant = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enchant")
	int32 AdvancedEnchant = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enchant")
	int32 ArmorEnchant = 0;

	// Prefix / Suffix rolls
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifiers")
	EAceWeaponPrefix StandardPrefix = EAceWeaponPrefix::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifiers")
	EAceWeaponSuffix StandardSuffix = EAceWeaponSuffix::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifiers")
	EAceWeaponPrefix AdvancedPrefix = EAceWeaponPrefix::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifiers")
	EAceWeaponSuffix AdvancedSuffix = EAceWeaponSuffix::None;

	// Consumables (AceOnline Shield/Energy/SP Kits & Enchant Protect Cards)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Consumables")
	int32 ShieldKits = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Consumables")
	int32 EnergyKits = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Consumables")
	int32 SPKits = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Consumables")
	int32 ProtectCards = 2;

	float GetStandardDamageMultiplier() const
	{
		float Mult = 1.0f + StandardEnchant * 0.08f;
		if (StandardPrefix == EAceWeaponPrefix::Vanguard) Mult += 0.22f;
		if (StandardPrefix == EAceWeaponPrefix::Sonic)    Mult += 0.12f;
		if (StandardSuffix == EAceWeaponSuffix::OfDestruction) Mult += 0.20f;
		return Mult;
	}

	float GetStandardFireRateMultiplier() const
	{
		float Mult = 1.0f + StandardEnchant * 0.025f;
		if (StandardPrefix == EAceWeaponPrefix::Hyper) Mult += 0.18f;
		if (StandardPrefix == EAceWeaponPrefix::Sonic) Mult += 0.12f;
		if (StandardSuffix == EAceWeaponSuffix::OfReattack) Mult += 0.20f;
		return Mult;
	}

	float GetStandardHeatMultiplier() const
	{
		return (StandardSuffix == EAceWeaponSuffix::OfCooling) ? 0.70f : 1.0f;
	}

	float GetAdvancedDamageMultiplier() const
	{
		float Mult = 1.0f + AdvancedEnchant * 0.09f;
		if (AdvancedPrefix == EAceWeaponPrefix::Vanguard) Mult += 0.22f;
		if (AdvancedPrefix == EAceWeaponPrefix::Sonic)    Mult += 0.12f;
		if (AdvancedSuffix == EAceWeaponSuffix::OfDestruction) Mult += 0.20f;
		return Mult;
	}

	int32 GetBonusMissileSalvo() const
	{
		int32 Bonus = (AdvancedEnchant >= 10) ? 1 : 0;
		if (AdvancedSuffix == EAceWeaponSuffix::OfSalvo) Bonus += 1;
		return Bonus;
	}

	float GetLockRangeMultiplier() const
	{
		return (AdvancedPrefix == EAceWeaponPrefix::Hawkeye || StandardPrefix == EAceWeaponPrefix::Hawkeye) ? 1.25f : 1.0f;
	}

	float GetArmorBonusShield() const
	{
		return ArmorEnchant * 120.f;
	}

	float GetArmorBonusEnergy() const
	{
		return ArmorEnchant * 90.f;
	}
};

namespace AceEquipmentHelpers
{
	inline FString GetPrefixName(EAceWeaponPrefix Prefix)
	{
		switch (Prefix)
		{
		case EAceWeaponPrefix::Hyper:    return TEXT("Hyper");
		case EAceWeaponPrefix::Vanguard: return TEXT("Vanguard");
		case EAceWeaponPrefix::Hawkeye:  return TEXT("Hawkeye");
		case EAceWeaponPrefix::Sonic:    return TEXT("Sonic");
		default:                         return TEXT("");
		}
	}

	inline FString GetSuffixName(EAceWeaponSuffix Suffix)
	{
		switch (Suffix)
		{
		case EAceWeaponSuffix::OfDestruction: return TEXT("of Destruction");
		case EAceWeaponSuffix::OfReattack:    return TEXT("of Reattack");
		case EAceWeaponSuffix::OfSalvo:       return TEXT("of Salvo");
		case EAceWeaponSuffix::OfCooling:     return TEXT("of Cooling");
		default:                              return TEXT("");
		}
	}

	inline FString FormatWeaponTitle(const FString& BaseName, int32 Enchant, EAceWeaponPrefix Prefix, EAceWeaponSuffix Suffix)
	{
		FString Result;
		const FString Pre = GetPrefixName(Prefix);
		const FString Suf = GetSuffixName(Suffix);
		if (!Pre.IsEmpty()) Result += Pre + TEXT(" ");
		Result += BaseName;
		if (!Suf.IsEmpty()) Result += TEXT(" ") + Suf;
		if (Enchant > 0) Result += FString::Printf(TEXT(" +%d"), Enchant);
		return Result;
	}

	inline FString GetFormationName(EAceFormationType Formation)
	{
		switch (Formation)
		{
		case EAceFormationType::Triangle: return TEXT("TRIANGLE (+15% ATK)");
		case EAceFormationType::Arrow:    return TEXT("ARROW (+15% SPEED)");
		case EAceFormationType::Diamond:  return TEXT("DIAMOND (+18% DEF)");
		case EAceFormationType::Star:     return TEXT("STAR (+10% EVADE)");
		default:                          return TEXT("SOLO");
		}
	}

	/** Authentic AceOnline enchant success curve: 100% up to +5, progressively riskier up to +15. */
	inline float GetEnchantSuccessChance(int32 CurrentEnchant)
	{
		if (CurrentEnchant < 5)  return 1.00f;
		if (CurrentEnchant == 5) return 0.85f;
		if (CurrentEnchant == 6) return 0.72f;
		if (CurrentEnchant == 7) return 0.60f;
		if (CurrentEnchant == 8) return 0.48f;
		if (CurrentEnchant == 9) return 0.36f;
		if (CurrentEnchant == 10) return 0.28f;
		if (CurrentEnchant == 11) return 0.22f;
		if (CurrentEnchant == 12) return 0.16f;
		if (CurrentEnchant == 13) return 0.12f;
		return 0.08f;
	}

	inline int32 GetEnchantSPICost(int32 CurrentEnchant)
	{
		return 150 + CurrentEnchant * 120;
	}
}

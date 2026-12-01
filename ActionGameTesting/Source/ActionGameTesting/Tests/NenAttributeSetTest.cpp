// Fill out your copyright notice in the Description page of Project Settings.

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayEffect.h"
#include "Abilities/NenAbilitySystemComponent.h"
#include "Attributes/NenAttributeSet.h"
#include "Core/NenGameplayTags.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace NenAttributeSetTest
{
	/** A throwaway world with one actor carrying the project ASC and attribute set */
	struct FFixture
	{
		UWorld* World = nullptr;
		AActor* Actor = nullptr;
		UNenAbilitySystemComponent* ASC = nullptr;
		const UNenAttributeSet* Set = nullptr;

		FFixture()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
			Context.SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());

			Actor = World->SpawnActor<AActor>();
			ASC = NewObject<UNenAbilitySystemComponent>(Actor);
			ASC->RegisterComponent();
			ASC->AddAttributeSetSubobject(NewObject<UNenAttributeSet>(Actor));
			ASC->InitAbilityActorInfo(Actor, Actor);
			Set = ASC->GetSet<UNenAttributeSet>();
		}

		~FFixture()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		/** Applies an instant effect with one modifier per (attribute, op, value) entry, in order */
		void ApplyInstant(std::initializer_list<TTuple<FGameplayAttribute, EGameplayModOp::Type, float>> Mods) const
		{
			UGameplayEffect* Effect = NewObject<UGameplayEffect>(GetTransientPackage(), NAME_None, RF_Transient);
			Effect->DurationPolicy = EGameplayEffectDurationType::Instant;
			for (const TTuple<FGameplayAttribute, EGameplayModOp::Type, float>& Mod : Mods)
			{
				FGameplayModifierInfo& Info = Effect->Modifiers.AddDefaulted_GetRef();
				Info.Attribute = Mod.Get<0>();
				Info.ModifierOp = Mod.Get<1>();
				Info.ModifierMagnitude = FScalableFloat(Mod.Get<2>());
			}
			ASC->ApplyGameplayEffectToSelf(Effect, 1.0f, ASC->MakeEffectContext());
		}

		/** Stand-in for the loadout's startup effect. Maxes come first so current values aren't clamped to 0 */
		void ApplyStartup() const
		{
			ApplyInstant({
				{ UNenAttributeSet::GetMaxHealthAttribute(), EGameplayModOp::Override, 100.0f },
				{ UNenAttributeSet::GetHealthAttribute(), EGameplayModOp::Override, 100.0f },
				{ UNenAttributeSet::GetMaxEnergyAttribute(), EGameplayModOp::Override, 50.0f },
				{ UNenAttributeSet::GetEnergyAttribute(), EGameplayModOp::Override, 50.0f },
				{ UNenAttributeSet::GetMaxOutputAttribute(), EGameplayModOp::Override, 100.0f },
				{ UNenAttributeSet::GetOutputGearAttribute(), EGameplayModOp::Override, 1.0f },
			});
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNenAttributesStartupEffectTest, "ActionGameTesting.Attributes.StartupEffect",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FNenAttributesStartupEffectTest::RunTest(const FString& Parameters)
{
	NenAttributeSetTest::FFixture Fixture;
	if (!TestNotNull(TEXT("Attribute set registered"), Fixture.Set))
	{
		return false;
	}

	Fixture.ApplyStartup();
	TestEqual(TEXT("Health"), Fixture.Set->GetHealth(), 100.0f);
	TestEqual(TEXT("MaxHealth"), Fixture.Set->GetMaxHealth(), 100.0f);
	TestEqual(TEXT("Energy"), Fixture.Set->GetEnergy(), 50.0f);
	TestEqual(TEXT("MaxOutput"), Fixture.Set->GetMaxOutput(), 100.0f);
	TestEqual(TEXT("Output follows gear 1"), Fixture.Set->GetOutput(), 20.0f);
	TestFalse(TEXT("Not dead"), Fixture.ASC->HasMatchingGameplayTag(NenGameplayTags::Status_Dead));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNenAttributesIncomingDamageTest, "ActionGameTesting.Attributes.IncomingDamage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FNenAttributesIncomingDamageTest::RunTest(const FString& Parameters)
{
	NenAttributeSetTest::FFixture Fixture;
	Fixture.ApplyStartup();

	Fixture.ApplyInstant({ { UNenAttributeSet::GetIncomingDamageAttribute(), EGameplayModOp::AddBase, 50.0f } });
	TestEqual(TEXT("Health lowered by 50"), Fixture.Set->GetHealth(), 50.0f);
	TestEqual(TEXT("IncomingDamage reset"), Fixture.Set->GetIncomingDamage(), 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNenAttributesClampTest, "ActionGameTesting.Attributes.Clamping",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FNenAttributesClampTest::RunTest(const FString& Parameters)
{
	NenAttributeSetTest::FFixture Fixture;
	Fixture.ApplyStartup();

	Fixture.ApplyInstant({ { UNenAttributeSet::GetIncomingDamageAttribute(), EGameplayModOp::AddBase, 500.0f } });
	TestEqual(TEXT("Health stops at 0"), Fixture.Set->GetHealth(), 0.0f);
	TestTrue(TEXT("Status.Dead added at 0 Health"), Fixture.ASC->HasMatchingGameplayTag(NenGameplayTags::Status_Dead));

	Fixture.ApplyInstant({ { UNenAttributeSet::GetHealthAttribute(), EGameplayModOp::AddBase, 1000.0f } });
	TestEqual(TEXT("Health stops at MaxHealth"), Fixture.Set->GetHealth(), 100.0f);
	TestEqual(TEXT("Health base stops at MaxHealth"), Fixture.ASC->GetNumericAttributeBase(UNenAttributeSet::GetHealthAttribute()), 100.0f);
	TestFalse(TEXT("Status.Dead removed when Health rises"), Fixture.ASC->HasMatchingGameplayTag(NenGameplayTags::Status_Dead));

	Fixture.ApplyInstant({ { UNenAttributeSet::GetOutputAttribute(), EGameplayModOp::Override, 500.0f } });
	TestTrue(TEXT("Output never exceeds MaxOutput"), Fixture.Set->GetOutput() <= Fixture.Set->GetMaxOutput());

	Fixture.ApplyInstant({ { UNenAttributeSet::GetMaxHealthAttribute(), EGameplayModOp::Override, 40.0f } });
	TestEqual(TEXT("Lowering MaxHealth pulls Health down"), Fixture.Set->GetHealth(), 40.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNenAttributesOutputGearTest, "ActionGameTesting.Attributes.OutputGear",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FNenAttributesOutputGearTest::RunTest(const FString& Parameters)
{
	NenAttributeSetTest::FFixture Fixture;
	Fixture.ApplyStartup();

	Fixture.ApplyInstant({ { UNenAttributeSet::GetOutputGearAttribute(), EGameplayModOp::Override, 3.0f } });
	TestEqual(TEXT("Gear 3 of MaxOutput 100 gives 60"), Fixture.Set->GetOutput(), 60.0f);

	Fixture.ApplyInstant({ { UNenAttributeSet::GetOutputGearAttribute(), EGameplayModOp::Override, 9.0f } });
	TestEqual(TEXT("Gear clamps to 5"), Fixture.Set->GetOutputGear(), 5.0f);
	TestEqual(TEXT("Gear 5 gives MaxOutput"), Fixture.Set->GetOutput(), 100.0f);

	Fixture.ApplyInstant({ { UNenAttributeSet::GetOutputGearAttribute(), EGameplayModOp::Override, 2.4f } });
	TestEqual(TEXT("Gear rounds to a whole number"), Fixture.Set->GetOutputGear(), 2.0f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

// Fill out your copyright notice in the Description page of Project Settings.

#include "Characters/NenCharacter.h"
#include "Abilities/NenAbilitySystemComponent.h"
#include "Attributes/NenAttributeSet.h"
#include "Data/NenLoadout.h"
#include "GameplayEffect.h"

ANenCharacter::ANenCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	AbilitySystemComponent = CreateDefaultSubobject<UNenAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	// Mixed: the owning client gets full effect info for prediction, everyone else only tags and cues.
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	// Default subobject attribute sets are registered with the ASC automatically in its InitializeComponent.
	AttributeSet = CreateDefaultSubobject<UNenAttributeSet>(TEXT("AttributeSet"));
}

UAbilitySystemComponent* ANenCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ANenCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// Server: re-init so the actor info picks up the new controller.
	AbilitySystemComponent->InitAbilityActorInfo(this, this);
	ApplyLoadout();
}

void ANenCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();

	// Owning client: PawnClientRestart runs after the controller has acknowledged possession,
	// which is the pawn-side equivalent of the AcknowledgePossession init point for pawn-owned ASCs.
	AbilitySystemComponent->InitAbilityActorInfo(this, this);
}

void ANenCharacter::ApplyLoadout()
{
	if (!HasAuthority() || !Loadout || bLoadoutApplied)
	{
		return;
	}
	bLoadoutApplied = true;

	// TODO(task 04): grant each UNenAbilityData in Loadout->Abilities, adding its InputTag to the
	// spec's dynamic source tags. UNenAbilityData is an empty stub until spec 04 adds its fields.

	ApplyEffectToSelf(Loadout->StartupAttributesEffect);
	ApplyEffectToSelf(Loadout->EnergyRegenEffect);
}

void ANenCharacter::ApplyEffectToSelf(TSubclassOf<UGameplayEffect> EffectClass)
{
	if (!EffectClass)
	{
		return;
	}

	FGameplayEffectContextHandle Context = AbilitySystemComponent->MakeEffectContext();
	Context.AddSourceObject(this);

	const FGameplayEffectSpecHandle Spec = AbilitySystemComponent->MakeOutgoingSpec(EffectClass, 1.0f, Context);
	if (Spec.IsValid())
	{
		AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	}
}

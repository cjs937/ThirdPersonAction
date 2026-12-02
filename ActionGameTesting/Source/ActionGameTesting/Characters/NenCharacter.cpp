// Fill out your copyright notice in the Description page of Project Settings.

#include "Characters/NenCharacter.h"
#include "Abilities/NenAbilitySystemComponent.h"
#include "Attributes/NenAttributeSet.h"
#include "Data/NenLoadout.h"
#include "Input/NenInputBufferComponent.h"
#include "Input/NenInputConfig.h"
#include "EnhancedInputComponent.h"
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

	InputBuffer = CreateDefaultSubobject<UNenInputBufferComponent>(TEXT("InputBuffer"));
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

void ANenCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// Only ability inputs are bound here. Move, look, jump, dash, slide and lock-on stay on the controller.
	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EnhancedInput || !InputConfig)
	{
		return;
	}

	for (const FNenInputAction& Entry : InputConfig->AbilityInputActions)
	{
		if (Entry.InputAction && Entry.InputTag.IsValid())
		{
			EnhancedInput->BindAction(Entry.InputAction, ETriggerEvent::Started, this, &ANenCharacter::OnAbilityInputPressed, Entry.InputTag);
			EnhancedInput->BindAction(Entry.InputAction, ETriggerEvent::Completed, this, &ANenCharacter::OnAbilityInputReleased, Entry.InputTag);
		}
	}
}

void ANenCharacter::OnAbilityInputPressed(FGameplayTag InputTag)
{
	InputBuffer->BufferInput(InputTag, true);
}

void ANenCharacter::OnAbilityInputReleased(FGameplayTag InputTag)
{
	InputBuffer->BufferInput(InputTag, false);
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

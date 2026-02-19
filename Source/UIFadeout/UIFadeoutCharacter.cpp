// Copyright Epic Games, Inc. All Rights Reserved.

#include "UIFadeoutCharacter.h"
#include "Blueprint/UserWidget.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameViewportClient.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "UIFadeout.h"

AUIFadeoutCharacter::AUIFadeoutCharacter()
{
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	SceneCaptureComponent = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("SceneCaptureComponent"));
	SceneCaptureComponent->SetupAttachment(FollowCamera);

	SceneCaptureComponent->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_LegacySceneCapture;
	SceneCaptureComponent->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	SceneCaptureComponent->bCaptureEveryFrame = true;
	SceneCaptureComponent->bCaptureOnMovement = false;

	SceneCaptureComponent->bUseRayTracingIfEnabled = true;

	PrimaryActorTick.bCanEverTick = true;
}

void AUIFadeoutCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (SceneCaptureComponent && IngameRenderTarget)
	{
		SceneCaptureComponent->TextureTarget = IngameRenderTarget;

		if (FollowCamera)
		{
			SceneCaptureComponent->FOVAngle = FollowCamera->FieldOfView;
		}

		// 루멘, GI, 리플렉션 사용해야 인게임과 비슷해짐
		SceneCaptureComponent->PostProcessSettings.bOverride_DynamicGlobalIlluminationMethod = true;
		SceneCaptureComponent->PostProcessSettings.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::Lumen;
		SceneCaptureComponent->PostProcessSettings.bOverride_ReflectionMethod = true;
		SceneCaptureComponent->PostProcessSettings.ReflectionMethod = EReflectionMethod::Lumen;
		SceneCaptureComponent->PostProcessBlendWeight = 1.0f;
		
		SceneCaptureComponent->bMainViewCamera = true;
	}

	if (FadeoutWidgetClass)
	{
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			FadeoutWidgetInstance = CreateWidget<UUserWidget>(PC, FadeoutWidgetClass);
			if (FadeoutWidgetInstance)
			{
				FadeoutWidgetInstance->AddToViewport();
			}
		}
	}
}

void AUIFadeoutCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	SyncRenderTargetResolution();
}

void AUIFadeoutCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AUIFadeoutCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AUIFadeoutCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AUIFadeoutCharacter::Look);
	}
	else
	{
		UE_LOG(LogUIFadeout, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AUIFadeoutCharacter::SyncRenderTargetResolution() const
{
	if (!IngameRenderTarget) return;

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) return;

	UGameViewportClient* Viewport = PC->GetWorld()->GetGameViewport();
	if (!Viewport) return;

	FVector2D ViewportSize;
	Viewport->GetViewportSize(ViewportSize);
	if (ViewportSize.X <= 0 || ViewportSize.Y <= 0) return;

	const int32 CurrentWidth  = IngameRenderTarget->SizeX;
	const int32 CurrentHeight = IngameRenderTarget->SizeY;
	const int32 TargetWidth   = static_cast<int32>(ViewportSize.X);
	const int32 TargetHeight  = static_cast<int32>(ViewportSize.Y);

	if (CurrentWidth != TargetWidth || CurrentHeight != TargetHeight)
	{
		IngameRenderTarget->ResizeTarget(TargetWidth, TargetHeight);
		UE_LOG(LogTemp, Log, TEXT("Render Target resized to: %dx%d"), TargetWidth, TargetHeight);
	}
}

void AUIFadeoutCharacter::Move(const FInputActionValue& Value)
{
	// 별도의 이벤트 로 제거 하지 않고, 임의로 이동할때 뷰포트의 위젯을 제거
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UGameViewportClient* Viewport = PC->GetWorld()->GetGameViewport())
		{
			Viewport->RemoveAllViewportWidgets();
			UE_LOG(LogTemp, Log, TEXT("Removed all viewport widgets"));
		}
	}
	
	FVector2D MovementVector = Value.Get<FVector2D>();

	DoMove(MovementVector.X, MovementVector.Y);
}

void AUIFadeoutCharacter::Look(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void AUIFadeoutCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void AUIFadeoutCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AUIFadeoutCharacter::DoJumpStart()
{
	Jump();
}

void AUIFadeoutCharacter::DoJumpEnd()
{
	StopJumping();
}

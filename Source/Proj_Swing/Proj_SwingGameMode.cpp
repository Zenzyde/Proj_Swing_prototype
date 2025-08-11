// Copyright Epic Games, Inc. All Rights Reserved.

#include "Proj_SwingGameMode.h"
#include "Proj_SwingCharacter.h"
#include "UObject/ConstructorHelpers.h"

AProj_SwingGameMode::AProj_SwingGameMode()
	: Super()
{
	// set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnClassFinder(TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter"));
	DefaultPawnClass = PlayerPawnClassFinder.Class;

}

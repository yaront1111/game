// Copyright Epic Games, Inc. All Rights Reserved.

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "SntSimulationSubsystem.h"
#include "sentinal.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/OutputDevice.h"
#include "String/LexFromString.h"

namespace
{
// These strings are developer console/log output, not player-facing UI. PRD section 27.23's FText
// string-table requirement therefore does not apply.
USntSimulationSubsystem* ResolveSntSimConsoleSubsystem(
	UWorld* World,
	FOutputDevice& Output,
	const TCHAR* CommandName)
{
	UGameInstance* GameInstance = World != nullptr ? World->GetGameInstance() : nullptr;
	USntSimulationSubsystem* Simulation =
		GameInstance != nullptr ? GameInstance->GetSubsystem<USntSimulationSubsystem>() : nullptr;
	if (Simulation == nullptr)
	{
		Output.Logf(TEXT("%s failed: no simulation subsystem is available."), CommandName);
		UE_LOG(Logsentinal, Warning, TEXT("%s failed: no simulation subsystem is available."), CommandName);
	}
	return Simulation;
}

const TCHAR* SntSimConsoleSpeedText(ESntSimSpeed Speed)
{
	switch (Speed)
	{
	case ESntSimSpeed::Double: return TEXT("2");
	case ESntSimSpeed::Quadruple: return TEXT("4");
	case ESntSimSpeed::Normal:
	default: return TEXT("1");
	}
}

bool SntSimConsoleTryParseSpeed(const FString& Text, ESntSimSpeed& OutSpeed)
{
	if (Text == TEXT("1"))
	{
		OutSpeed = ESntSimSpeed::Normal;
		return true;
	}
	if (Text == TEXT("2"))
	{
		OutSpeed = ESntSimSpeed::Double;
		return true;
	}
	if (Text == TEXT("4"))
	{
		OutSpeed = ESntSimSpeed::Quadruple;
		return true;
	}
	return false;
}

void SntSimConsolePause(const TArray<FString>&, UWorld* World, FOutputDevice& Output)
{
	if (USntSimulationSubsystem* Simulation =
		ResolveSntSimConsoleSubsystem(World, Output, TEXT("Snt.Sim.Pause")))
	{
		Simulation->SetSimPaused(true);
		Output.Log(TEXT("Snt.Sim.Pause: simulation paused."));
	}
}

void SntSimConsoleResume(const TArray<FString>&, UWorld* World, FOutputDevice& Output)
{
	if (USntSimulationSubsystem* Simulation =
		ResolveSntSimConsoleSubsystem(World, Output, TEXT("Snt.Sim.Resume")))
	{
		Simulation->SetSimPaused(false);
		Output.Log(TEXT("Snt.Sim.Resume: simulation resumed."));
	}
}

void SntSimConsoleSpeed(const TArray<FString>& Args, UWorld* World, FOutputDevice& Output)
{
	USntSimulationSubsystem* Simulation =
		ResolveSntSimConsoleSubsystem(World, Output, TEXT("Snt.Sim.Speed"));
	if (Simulation == nullptr)
	{
		return;
	}
	if (Args.IsEmpty())
	{
		Output.Logf(TEXT("Snt.Sim.Speed: current speed is %sx."), SntSimConsoleSpeedText(Simulation->GetSimSpeed()));
		return;
	}

	ESntSimSpeed RequestedSpeed = ESntSimSpeed::Normal;
	if (Args.Num() != 1 || !SntSimConsoleTryParseSpeed(Args[0], RequestedSpeed))
	{
		Output.Log(TEXT("Snt.Sim.Speed rejected: expected one of 1, 2, or 4."));
		return;
	}

	Simulation->SetSimSpeed(RequestedSpeed);
	Output.Logf(TEXT("Snt.Sim.Speed: speed set to %sx."), SntSimConsoleSpeedText(RequestedSpeed));
}

void SntSimConsoleStep(const TArray<FString>& Args, UWorld* World, FOutputDevice& Output)
{
	USntSimulationSubsystem* Simulation =
		ResolveSntSimConsoleSubsystem(World, Output, TEXT("Snt.Sim.Step"));
	if (Simulation == nullptr)
	{
		return;
	}

	int32 RequestedTicks = 1;
	if (Args.Num() > 1 || (Args.Num() == 1 && !LexTryParseString(RequestedTicks, *Args[0])))
	{
		Output.Log(TEXT("Snt.Sim.Step rejected: expected one integer tick count."));
		return;
	}

	const int64 AppliedTicks = Simulation->StepTicks(RequestedTicks);
	Output.Logf(TEXT("Snt.Sim.Step: advanced %lld tick(s); simulation is paused."), AppliedTicks);
}

void SntSimConsoleTime(const TArray<FString>&, UWorld* World, FOutputDevice& Output)
{
	const USntSimulationSubsystem* Simulation =
		ResolveSntSimConsoleSubsystem(World, Output, TEXT("Snt.Sim.Time"));
	if (Simulation == nullptr)
	{
		return;
	}

	const FSntSimClock& Clock = Simulation->GetSimClock();
	Output.Logf(
		TEXT("Snt.Sim.Time: tick=%lld quantum_ms=%d elapsed_ms=%lld paused=%s speed=%sx."),
		Clock.GetCurrentTick(),
		Clock.GetTickQuantumMs(),
		Clock.GetElapsedMs(),
		Simulation->IsSimPaused() ? TEXT("true") : TEXT("false"),
		SntSimConsoleSpeedText(Simulation->GetSimSpeed()));
}

FAutoConsoleCommandWithWorldArgsAndOutputDevice GSntSimConsolePauseCommand(
	TEXT("Snt.Sim.Pause"),
	TEXT("Pause the authoritative simulation clock."),
	FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateStatic(&SntSimConsolePause));

FAutoConsoleCommandWithWorldArgsAndOutputDevice GSntSimConsoleResumeCommand(
	TEXT("Snt.Sim.Resume"),
	TEXT("Resume the authoritative simulation clock at its current speed."),
	FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateStatic(&SntSimConsoleResume));

FAutoConsoleCommandWithWorldArgsAndOutputDevice GSntSimConsoleSpeedCommand(
	TEXT("Snt.Sim.Speed"),
	TEXT("Print or set the authoritative simulation speed: Snt.Sim.Speed [1|2|4]."),
	FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateStatic(&SntSimConsoleSpeed));

FAutoConsoleCommandWithWorldArgsAndOutputDevice GSntSimConsoleStepCommand(
	TEXT("Snt.Sim.Step"),
	TEXT("Advance exact whole fixed ticks and remain paused: Snt.Sim.Step [N], default N=1."),
	FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateStatic(&SntSimConsoleStep));

FAutoConsoleCommandWithWorldArgsAndOutputDevice GSntSimConsoleTimeCommand(
	TEXT("Snt.Sim.Time"),
	TEXT("Print authoritative tick, quantum, elapsed time, pause state, and speed."),
	FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateStatic(&SntSimConsoleTime));
}

#endif // !UE_BUILD_SHIPPING

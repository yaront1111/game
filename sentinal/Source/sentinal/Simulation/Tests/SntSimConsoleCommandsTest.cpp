#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"
#include "SntSimulationSubsystem.h"
#include "Tests/AutomationCommon.h"

namespace
{
struct FSntSimConsoleCommandsFixture
{
	bool Initialize(FAutomationTestBase& Test)
	{
		if (!Test.TestTrue(TEXT("Create transient game world"), WorldWrapper.CreateTestWorld(EWorldType::Game)))
		{
			return false;
		}
		WorldWrapper.ForwardErrorMessages(&Test);

		World = WorldWrapper.GetTestWorld();
		UGameInstance* GameInstance = World != nullptr ? World->GetGameInstance() : nullptr;
		if (!Test.TestNotNull(TEXT("Test world has a GameInstance"), GameInstance))
		{
			return false;
		}

		Simulation = GameInstance->GetSubsystem<USntSimulationSubsystem>();
		return Test.TestNotNull(TEXT("USntSimulationSubsystem auto-created"), Simulation)
			&& Test.TestNotNull(TEXT("GEngine is available"), GEngine);
	}

	bool Exec(FAutomationTestBase& Test, const TCHAR* Command) const
	{
		const bool bExecuted = GEngine != nullptr && GEngine->Exec(World, Command);
		Test.TestTrue(FString::Printf(TEXT("Console executes '%s'"), Command), bExecuted);
		return bExecuted;
	}

	FTestWorldWrapper WorldWrapper;
	UWorld* World = nullptr;
	USntSimulationSubsystem* Simulation = nullptr;
};

bool CheckSntSimConsoleRegistration(FAutomationTestBase& Test)
{
	const TCHAR* CommandNames[] = {
		TEXT("Snt.Sim.Pause"),
		TEXT("Snt.Sim.Resume"),
		TEXT("Snt.Sim.Speed"),
		TEXT("Snt.Sim.Step"),
		TEXT("Snt.Sim.Time")
	};
	bool bAllRegistered = true;
	for (const TCHAR* CommandName : CommandNames)
	{
		IConsoleObject* Object = IConsoleManager::Get().FindConsoleObject(CommandName);
		bAllRegistered &= Test.TestNotNull(FString::Printf(TEXT("%s is registered"), CommandName), Object);
		IConsoleCommand* Command = Object != nullptr ? Object->AsCommand() : nullptr;
		bAllRegistered &= Test.TestNotNull(FString::Printf(TEXT("%s is a command"), CommandName), Command);
	}
	return bAllRegistered;
}

bool CheckSntSimConsoleExactStep(
	FAutomationTestBase& Test,
	const FSntSimConsoleCommandsFixture& Fixture)
{
	if (!Fixture.Exec(Test, TEXT("Snt.Sim.Pause")))
	{
		return false;
	}
	const int64 TickBefore = Fixture.Simulation->GetSimClock().GetCurrentTick();
	const int64 BodyCountBefore = Fixture.Simulation->GetStepBodyExecutionCount();
	if (!Fixture.Exec(Test, TEXT("Snt.Sim.Step 5")))
	{
		return false;
	}

	Test.TestEqual(TEXT("Step 5 advances exactly five ticks"),
		Fixture.Simulation->GetSimClock().GetCurrentTick() - TickBefore, int64(5));
	Test.TestEqual(TEXT("Step 5 runs the authoritative body exactly five times"),
		Fixture.Simulation->GetStepBodyExecutionCount() - BodyCountBefore, int64(5));
	return Test.TestTrue(TEXT("Step 5 leaves the simulation paused"), Fixture.Simulation->IsSimPaused());
}

bool CheckSntSimConsoleStepEdges(
	FAutomationTestBase& Test,
	const FSntSimConsoleCommandsFixture& Fixture)
{
	const int64 TickBeforeRejected = Fixture.Simulation->GetSimClock().GetCurrentTick();
	const int64 BodyBeforeRejected = Fixture.Simulation->GetStepBodyExecutionCount();
	const bool bExecuted = Fixture.Exec(Test, TEXT("Snt.Sim.Step 0"))
		&& Fixture.Exec(Test, TEXT("Snt.Sim.Step -4"))
		&& Fixture.Exec(Test, TEXT("Snt.Sim.Step invalid"));
	Test.TestEqual(TEXT("Rejected steps leave the tick unchanged"),
		Fixture.Simulation->GetSimClock().GetCurrentTick(), TickBeforeRejected);
	Test.TestEqual(TEXT("Rejected steps do not run the step body"),
		Fixture.Simulation->GetStepBodyExecutionCount(), BodyBeforeRejected);

	const int64 TickBeforeDefault = Fixture.Simulation->GetSimClock().GetCurrentTick();
	const int64 BodyBeforeDefault = Fixture.Simulation->GetStepBodyExecutionCount();
	const bool bDefaultExecuted = Fixture.Exec(Test, TEXT("Snt.Sim.Step"));
	Test.TestEqual(TEXT("Step with no argument defaults to one tick"),
		Fixture.Simulation->GetSimClock().GetCurrentTick() - TickBeforeDefault, int64(1));
	Test.TestEqual(TEXT("Default step runs the body once"),
		Fixture.Simulation->GetStepBodyExecutionCount() - BodyBeforeDefault, int64(1));
	return bExecuted && bDefaultExecuted;
}

bool CheckSntSimConsoleClamp(
	FAutomationTestBase& Test,
	const FSntSimConsoleCommandsFixture& Fixture)
{
	const int64 TickBefore = Fixture.Simulation->GetSimClock().GetCurrentTick();
	const int64 BodyBefore = Fixture.Simulation->GetStepBodyExecutionCount();
	Test.AddExpectedError(
		TEXT("Snt sim step request clamped from 10001 to 10000 ticks."),
		EAutomationExpectedErrorFlags::Contains,
		1);
	if (!Fixture.Exec(Test, TEXT("Snt.Sim.Step 10001")))
	{
		return false;
	}
	Test.TestEqual(TEXT("Oversized step is clamped to 10000 ticks"),
		Fixture.Simulation->GetSimClock().GetCurrentTick() - TickBefore, int64(10000));
	Test.TestEqual(TEXT("Clamped step runs the body once per applied tick"),
		Fixture.Simulation->GetStepBodyExecutionCount() - BodyBefore, int64(10000));
	return true;
}

bool CheckSntSimConsoleSpeedAndResume(
	FAutomationTestBase& Test,
	const FSntSimConsoleCommandsFixture& Fixture)
{
	const ESntSimSpeed SpeedBeforeInvalid = Fixture.Simulation->GetSimSpeed();
	bool bExecuted = Fixture.Exec(Test, TEXT("Snt.Sim.Speed 3"));
	Test.TestEqual(TEXT("Invalid speed preserves the current speed"),
		Fixture.Simulation->GetSimSpeed(), SpeedBeforeInvalid);

	bExecuted &= Fixture.Exec(Test, TEXT("Snt.Sim.Speed 2"));
	Test.TestEqual(TEXT("Speed 2 selects Double"),
		Fixture.Simulation->GetSimSpeed(), ESntSimSpeed::Double);
	bExecuted &= Fixture.Exec(Test, TEXT("Snt.Sim.Time"));
	bExecuted &= Fixture.Exec(Test, TEXT("Snt.Sim.Resume"));
	Test.TestFalse(TEXT("Resume clears the paused flag"), Fixture.Simulation->IsSimPaused());
	return bExecuted;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSntSimConsoleCommandsTest,
	"Sentinal.Simulation.SimConsoleCommands.StepAdvancesExactTicks",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSntSimConsoleCommandsTest::RunTest(const FString& Parameters)
{
	if (!CheckSntSimConsoleRegistration(*this))
	{
		return false;
	}

	FSntSimConsoleCommandsFixture Fixture;
	if (!Fixture.Initialize(*this))
	{
		return false;
	}

	return CheckSntSimConsoleExactStep(*this, Fixture)
		&& CheckSntSimConsoleStepEdges(*this, Fixture)
		&& CheckSntSimConsoleClamp(*this, Fixture)
		&& CheckSntSimConsoleSpeedAndResume(*this, Fixture);
}

#endif // WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING

// Automation test "CityPainter.Render.InstancePool": the instance pool contract on the static path (add 50,000 instances,
// remove them all, repeated like tile swaps, timed: the spike of docs/tasks/m6lights.md decision 9) and the skinned path
// (the component class exists and an empty pool of it can be created and destroyed: the stub the tree round builds on).
// The timings go to the log line "CP_INSTANCE_SPIKE" (milliseconds) so a run records them.
// Run: UnrealEditor-Cmd.exe CityPainter.uproject -ExecCmds="Automation RunTests CityPainter.Render; Quit" -nullrhi -unattended

#include "Misc/AutomationTest.h"

#include "CityPainterRender.h"
#include "ICPInstancePool.h"

#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Components/SceneComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCPInstancePoolTest, "CityPainter.Render.InstancePool",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FCPInstancePoolTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Inactive, false, TEXT("CPInstanceSpikeWorld"));
	if (!TestNotNull(TEXT("scratch world"), World))
	{
		return false;
	}
	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient;
	AActor* Owner = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Params);
	if (!TestNotNull(TEXT("owner actor"), Owner))
	{
		return false;
	}
	USceneComponent* Scene = NewObject<USceneComponent>(Owner, TEXT("Root"));
	Owner->SetRootComponent(Scene);
	Scene->RegisterComponent();

	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	TestNotNull(TEXT("engine cylinder mesh"), Mesh);

	constexpr int32 N = 50000;
	TArray<FTransform> Xf;
	Xf.Reserve(N);
	for (int32 I = 0; I < N; ++I)
	{
		Xf.Add(FTransform(FRotator(0, I % 360, 0), FVector((I % 250) * 100.0, (I / 250) * 100.0, 0.0), FVector(0.1, 0.1, 6.0)));
	}

	// Static path: a tile swap = build the new pool (create + add 50k), drop the old one. Three swaps, then remove all.
	double AddMs[3] = {}, SwapMs[3] = {};
	TUniquePtr<ICPInstancePool> Pool;
	for (int32 Round = 0; Round < 3; ++Round)
	{
		const double T0 = FPlatformTime::Seconds();
		TUniquePtr<ICPInstancePool> Fresh = ICPInstancePool::Create(*Owner, FName(*FString::Printf(TEXT("spike_%d"), Round)), ECPInstanceKind::StaticMesh, Mesh, FVector::ZeroVector);
		Fresh->Set(Xf);
		const double T1 = FPlatformTime::Seconds();
		if (Pool)
		{
			Pool->Clear();
		}
		Pool = MoveTemp(Fresh);
		const double T2 = FPlatformTime::Seconds();
		AddMs[Round] = (T1 - T0) * 1000.0;
		SwapMs[Round] = (T2 - T0) * 1000.0;
		TestEqual(TEXT("50k instances in the pool"), Pool->Num(), N);
	}
	const double R0 = FPlatformTime::Seconds();
	Pool->RemoveAll();
	const double RemoveMs = (FPlatformTime::Seconds() - R0) * 1000.0;
	TestEqual(TEXT("pool empty after RemoveAll"), Pool->Num(), 0);
	Pool->Clear();
	UE_LOG(LogCPRender, Log, TEXT("CP_INSTANCE_SPIKE static 50000 instances: add (create+set) ms %.1f / %.1f / %.1f, swap (add + drop old) ms %.1f / %.1f / %.1f, remove all ms %.1f"),
		AddMs[0], AddMs[1], AddMs[2], SwapMs[0], SwapMs[1], SwapMs[2], RemoveMs);

	// Skinned path stub: the pool of the skinned kind builds with no asset, accepts zero instances and goes away.
	TUniquePtr<ICPInstancePool> Skinned = ICPInstancePool::Create(*Owner, TEXT("spike_skinned"), ECPInstanceKind::SkinnedMesh, nullptr, FVector::ZeroVector);
	TestTrue(TEXT("skinned pool created"), Skinned.IsValid());
	Skinned->Set(TArray<FTransform>());
	TestEqual(TEXT("skinned pool empty"), Skinned->Num(), 0);
	Skinned->Clear();

	Owner->Destroy();
	World->DestroyWorld(false);
	return true;
}

#endif  // WITH_DEV_AUTOMATION_TESTS

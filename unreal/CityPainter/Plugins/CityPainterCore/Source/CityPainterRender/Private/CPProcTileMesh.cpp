// FCPProcTileMesh: the ICPTileMesh implementation on a UProceduralMeshComponent. THIS IS THE ONLY FILE in the
// plugin (besides the legacy road actor) that includes ProceduralMeshComponent.h. It must not know what the mesh
// represents. Collision is off (picking is analytic in the sim).

#include "ICPTileMesh.h"

#include "CityPainterRender.h"

#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "ProceduralMeshComponent.h"

namespace
{
class FCPProcTileMesh final : public ICPTileMesh
{
public:
	FCPProcTileMesh(AActor& Owner, FName DebugName)
	{
		UProceduralMeshComponent* C = NewObject<UProceduralMeshComponent>(&Owner, DebugName);
		C->bUseAsyncCooking = false;
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetupAttachment(Owner.GetRootComponent());
		C->RegisterComponent();
		Component = C;
	}

	virtual void SetSection(int32 SectionIndex, const FCPMeshSection& Data, UMaterialInterface* Material) override
	{
		UProceduralMeshComponent* C = Component.Get();
		if (!C)
		{
			return;
		}
		const int32 N = static_cast<int32>(Data.Position.size());
		TArray<FVector> Vertices, Normals;
		TArray<FVector2D> UV0, UV1;  // UV1 empty when the data has none
		TArray<FProcMeshTangent> Tangents;
		TArray<FColor> Colours;      // empty: white
		TArray<int32> Indices;
		Vertices.Reserve(N);
		Normals.Reserve(N);
		UV0.Reserve(N);
		Tangents.Reserve(N);
		for (int32 i = 0; i < N; ++i)
		{
			Vertices.Add(FVector(Data.Position[i][0], Data.Position[i][1], Data.Position[i][2]));
			Normals.Add(FVector(Data.Normal[i][0], Data.Normal[i][1], Data.Normal[i][2]));
			UV0.Add(FVector2D(Data.UV0[i][0], Data.UV0[i][1]));
			Tangents.Add(FProcMeshTangent(FVector(Data.TangentX[i][0], Data.TangentX[i][1], Data.TangentX[i][2]), Data.bTangentFlipY));
		}
		if (Data.UV1.size() == Data.Position.size())
		{
			UV1.Reserve(N);
			for (const std::array<float, 2>& V : Data.UV1)
			{
				UV1.Add(FVector2D(V[0], V[1]));
			}
		}
		if (Data.Colour.size() == Data.Position.size())
		{
			Colours.Reserve(N);
			for (const std::array<std::uint8_t, 4>& K : Data.Colour)
			{
				Colours.Add(FColor(K[0], K[1], K[2], K[3]));
			}
		}
		Indices.Append(Data.Indices.data(), static_cast<int32>(Data.Indices.size()));
		C->SetWorldLocation(FVector(Data.OriginUeCm[0], Data.OriginUeCm[1], Data.OriginUeCm[2]));
		const TArray<FVector2D> NoUV;
		C->CreateMeshSection(SectionIndex, Vertices, Indices, Normals, UV0, UV1, NoUV, NoUV, Colours, Tangents, false);
		if (Material)
		{
			C->SetMaterial(SectionIndex, Material);
		}
	}

	virtual void ClearSection(int32 SectionIndex) override
	{
		if (UProceduralMeshComponent* C = Component.Get())
		{
			if (SectionIndex >= 0 && SectionIndex < C->GetNumSections())
			{
				C->ClearMeshSection(SectionIndex);
			}
		}
	}

	virtual void Clear() override
	{
		if (UProceduralMeshComponent* C = Component.Get())
		{
			C->DestroyComponent();
		}
		Component.Reset();
	}

	virtual bool SampleHeightCm(double XCm, double YCm, double& OutZCm) const override
	{
		const UProceduralMeshComponent* C = Component.Get();
		if (!C || C->GetNumSections() < 1)
		{
			return false;
		}
		const FBox Box = C->CalcBounds(C->GetComponentTransform()).GetBox();
		if (XCm < Box.Min.X || XCm > Box.Max.X || YCm < Box.Min.Y || YCm > Box.Max.Y)
		{
			return false;
		}
		const FProcMeshSection* S = const_cast<UProceduralMeshComponent*>(C)->GetProcMeshSection(0);
		if (!S)
		{
			return false;
		}
		const FTransform& T = C->GetComponentTransform();
		const TArray<FProcMeshVertex>& V = S->ProcVertexBuffer;
		const TArray<uint32>& I = S->ProcIndexBuffer;
		const double Eps = 1e-6;
		for (int32 k = 0; k + 2 < I.Num(); k += 3)
		{
			const FVector A = T.TransformPosition(V[I[k]].Position), B = T.TransformPosition(V[I[k + 1]].Position), D = T.TransformPosition(V[I[k + 2]].Position);
			const double Det = (B.Y - D.Y) * (A.X - D.X) + (D.X - B.X) * (A.Y - D.Y);
			if (FMath::Abs(Det) < 1e-12)
			{
				continue;
			}
			const double L1 = ((B.Y - D.Y) * (XCm - D.X) + (D.X - B.X) * (YCm - D.Y)) / Det;
			const double L2 = ((D.Y - A.Y) * (XCm - D.X) + (A.X - D.X) * (YCm - D.Y)) / Det;
			const double L3 = 1.0 - L1 - L2;
			if (L1 >= -Eps && L2 >= -Eps && L3 >= -Eps)
			{
				OutZCm = L1 * A.Z + L2 * B.Z + L3 * D.Z;
				return true;
			}
		}
		return false;
	}

private:
	TWeakObjectPtr<UProceduralMeshComponent> Component;
};
}  // namespace

TUniquePtr<ICPTileMesh> ICPTileMesh::Create(AActor& Owner, FName DebugName)
{
	return MakeUnique<FCPProcTileMesh>(Owner, DebugName);
}

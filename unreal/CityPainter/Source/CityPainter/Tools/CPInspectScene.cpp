#include "Tools/CPInspectScene.h"

#include "CPSimWorld.h"
#include "CPToolUi.h"
#include "CPWorldSubsystem.h"

#include "Algo/Reverse.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
struct FSample { double X = 0, Y = 0, Z = 0; int32 Struct = 0; };   // Struct: 0 ground, 1 bridge, 2 tunnel

int32 StructOf(const TSharedPtr<FJsonValue>& V)
{
	if (!V.IsValid())
	{
		return 0;
	}
	if (V->Type == EJson::Number)
	{
		const int32 N = static_cast<int32>(V->AsNumber());
		return N == 1 ? 1 : N == 2 ? 2 : 0;
	}
	const FString S = V->AsString().ToLower();
	if (S.Contains(TEXT("bridge")) || S.Contains(TEXT("viaduct")) || S.Contains(TEXT("flyover")))
	{
		return 1;
	}
	return (S.Contains(TEXT("tunnel")) || S.Contains(TEXT("underpass")) || S.Contains(TEXT("culvert"))) ? 2 : 0;
}

FLinearColor Lin(uint32 Rgb)
{
	return FLinearColor::FromSRGBColor(FColor((Rgb >> 16) & 255, (Rgb >> 8) & 255, Rgb & 255));
}

FVector ToUE(double X, double Y, double ZM)
{
	return FVector(Y * 100.0, X * 100.0, ZM * 100.0);   // UE.X = sim.y, UE.Y = sim.x, centimetres
}

uint32 TurnColour(const FString& Turn, const FCPUiTheme& T)
{
	const FString K = Turn.ToLower();
	if (K == TEXT("left")) return T.TurnLeft;
	if (K == TEXT("right")) return T.TurnRight;
	if (K == TEXT("straight") || K == TEXT("through") || K == TEXT("ahead")) return T.TurnStraight;
	if (K == TEXT("uturn") || K == TEXT("u_turn")) return T.TurnUturn;
	if (K == TEXT("merge")) return T.TurnMerge;
	if (K == TEXT("diverge")) return T.TurnDiverge;
	return T.TurnOther;
}

double RingArea(const TArray<FVector2D>& R)
{
	double A = 0;
	for (int32 I = 0; I < R.Num(); ++I)
	{
		const FVector2D& P = R[I];
		const FVector2D& Q = R[(I + 1) % R.Num()];
		A += P.X * Q.Y - Q.X * P.Y;
	}
	return A * 0.5;
}

// Ear clipping of one simple ring (the prototype triangulates every ring as its own polygon). Returns index triples.
void EarClip(TArray<FVector2D> Pts, TArray<int32>& OutTris, TArray<int32>& Map)
{
	const int32 N = Pts.Num();
	TArray<int32> Idx;
	for (int32 I = 0; I < N; ++I)
	{
		Idx.Add(I);
	}
	auto Cross = [&](int32 A, int32 B, int32 C) { return (Pts[B].X - Pts[A].X) * (Pts[C].Y - Pts[A].Y) - (Pts[B].Y - Pts[A].Y) * (Pts[C].X - Pts[A].X); };
	int32 Guard = N * N + 8;
	while (Idx.Num() > 3 && Guard-- > 0)
	{
		bool bClipped = false;
		for (int32 K = 0; K < Idx.Num(); ++K)
		{
			const int32 A = Idx[(K + Idx.Num() - 1) % Idx.Num()], B = Idx[K], C = Idx[(K + 1) % Idx.Num()];
			if (Cross(A, B, C) <= 1e-12)
			{
				continue;
			}
			bool bInside = false;
			for (int32 J : Idx)
			{
				if (J == A || J == B || J == C)
				{
					continue;
				}
				if (Cross(A, B, J) >= 0 && Cross(B, C, J) >= 0 && Cross(C, A, J) >= 0)
				{
					bInside = true;
					break;
				}
			}
			if (bInside)
			{
				continue;
			}
			OutTris.Add(Map[A]);
			OutTris.Add(Map[B]);
			OutTris.Add(Map[C]);
			Idx.RemoveAt(K);
			bClipped = true;
			break;
		}
		if (!bClipped)
		{
			break;   // degenerate remainder: drop it rather than loop
		}
	}
	if (Idx.Num() == 3)
	{
		OutTris.Add(Map[Idx[0]]);
		OutTris.Add(Map[Idx[1]]);
		OutTris.Add(Map[Idx[2]]);
	}
}

FString IdString(const TSharedPtr<FJsonValue>& V)
{
	if (!V.IsValid())
	{
		return FString();
	}
	return V->Type == EJson::Number ? FString::Printf(TEXT("%lld"), static_cast<int64>(V->AsNumber())) : V->AsString();
}
}  // namespace

bool CPInspectScene::Load(const FString& Path, const UCPWorldSubsystem& World, FCPInspectScene& Out, FString& Error)
{
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *Path))
	{
		Error = FString::Printf(TEXT("cannot read %s"), *Path);
		return false;
	}
	TSharedPtr<FJsonObject> Root;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid() || !Root->HasTypedField<EJson::Array>(TEXT("roads")))
	{
		Error = TEXT("not a sim_core scene (no roads[])");
		return false;
	}
	const FCPSimWorld* Sim = World.GetSim();
	const FCPUiTheme& Theme = CPToolUi::Theme();

	// Trims: edge id -> clip length at A / at B.
	TMap<FString, double> TrimA, TrimB;
	const TArray<TSharedPtr<FJsonValue>> Juncs = Root->HasTypedField<EJson::Array>(TEXT("junctions")) ? Root->GetArrayField(TEXT("junctions")) : TArray<TSharedPtr<FJsonValue>>();
	for (const TSharedPtr<FJsonValue>& JV : Juncs)
	{
		const TSharedPtr<FJsonObject> J = JV->AsObject();
		if (!J.IsValid() || !J->HasTypedField<EJson::Array>(TEXT("trims")))
		{
			continue;
		}
		for (const TSharedPtr<FJsonValue>& TV : J->GetArrayField(TEXT("trims")))
		{
			const TSharedPtr<FJsonObject> T = TV->AsObject();
			if (!T.IsValid())
			{
				continue;
			}
			const FString Edge = IdString(T->TryGetField(TEXT("edge")));
			const double Dist = T->GetNumberField(TEXT("dist"));
			bool bAtA = false;
			T->TryGetBoolField(TEXT("atA"), bAtA);
			double& Slot = bAtA ? TrimA.FindOrAdd(Edge, 0.0) : TrimB.FindOrAdd(Edge, 0.0);
			Slot = FMath::Max(Slot, Dist);
		}
	}

	// Footprint and the median ground height of the scene (ground samples only).
	double X0 = 1e18, Y0 = 1e18, X1 = -1e18, Y1 = -1e18;
	TArray<double> GroundZ;
	struct FRoad { FString Id, Type; bool bOneWay = false; TArray<FSample> S; };
	TArray<FRoad> Roads;
	for (const TSharedPtr<FJsonValue>& RV : Root->GetArrayField(TEXT("roads")))
	{
		const TSharedPtr<FJsonObject> R = RV->AsObject();
		if (!R.IsValid())
		{
			continue;
		}
		FRoad Road;
		Road.Id = IdString(R->TryGetField(TEXT("id")));
		R->TryGetStringField(TEXT("type"), Road.Type);
		R->TryGetBoolField(TEXT("oneWay"), Road.bOneWay);
		const TArray<TSharedPtr<FJsonValue>>* Samples = nullptr;
		if (R->TryGetArrayField(TEXT("samples"), Samples))
		{
			for (const TSharedPtr<FJsonValue>& SV : *Samples)
			{
				const TSharedPtr<FJsonObject> S = SV->AsObject();
				if (!S.IsValid())
				{
					continue;
				}
				FSample P;
				P.X = S->GetNumberField(TEXT("x"));
				P.Y = S->GetNumberField(TEXT("y"));
				P.Z = S->GetNumberField(TEXT("z"));
				P.Struct = StructOf(S->TryGetField(TEXT("structure")));
				X0 = FMath::Min(X0, P.X);
				X1 = FMath::Max(X1, P.X);
				Y0 = FMath::Min(Y0, P.Y);
				Y1 = FMath::Max(Y1, P.Y);
				if (!P.Struct)
				{
					GroundZ.Add(P.Z);
				}
				Road.S.Add(P);
			}
		}
		Roads.Add(MoveTemp(Road));
	}
	if (X0 > X1)
	{
		Error = TEXT("scene is empty");
		return false;
	}
	GroundZ.Sort();
	const double ZRef = GroundZ.Num() ? GroundZ[GroundZ.Num() / 2] : 0.0;

	// Placement: scene centre at the world centre; z so the median ground sits on the terrain there.
	const FBox2D Bounds = World.WorldBoundsCm();
	const FVector2D CentreUE = Bounds.bIsValid ? Bounds.GetCenter() : FVector2D::ZeroVector;   // (X north, Y east), cm
	const double CxSim = (X0 + X1) * 0.5, CySim = (Y0 + Y1) * 0.5;
	const double OffX = CentreUE.Y / 100.0 - CxSim, OffY = CentreUE.X / 100.0 - CySim;
	const double CentreGroundCm = World.GroundZCm(CentreUE.X, CentreUE.Y);
	const double OffZ = CentreGroundCm / 100.0 - ZRef;

	Out = FCPInspectScene();
	Out.FileName = FPaths::GetCleanFilename(Path);
	Out.Junctions = Juncs.Num();
	Out.ExtentM = FMath::Max(X1 - X0, Y1 - Y0);
	Out.CentreCm = FVector(CentreUE.X, CentreUE.Y, CentreGroundCm);

	const FLinearColor Asphalt = Lin(0x8a8f98), Bridge = Lin(0xc9d2dc), Tunnel = Lin(0x5f86b8);
	for (const FRoad& Road : Roads)
	{
		const int32 N = Road.S.Num();
		if (N < 2)
		{
			continue;
		}
		TArray<double> Cum;
		Cum.Add(0.0);
		for (int32 I = 1; I < N; ++I)
		{
			Cum.Add(Cum.Last() + FMath::Sqrt(FMath::Square(Road.S[I].X - Road.S[I - 1].X) + FMath::Square(Road.S[I].Y - Road.S[I - 1].Y)));
		}
		const double Lg = Cum.Last();
		double A0 = 0.0, A1 = Lg;
		if (const double* T = TrimA.Find(Road.Id))
		{
			A0 = FMath::Max(A0, *T);
		}
		if (const double* T = TrimB.Find(Road.Id))
		{
			A1 = FMath::Min(A1, Lg - *T);
		}
		if (A1 - A0 < 4.0)
		{
			continue;
		}
		const int32 Steps = FMath::Max(2, FMath::CeilToInt((A1 - A0) / 2.0));
		FCPUEHeatStrip Strip;
		const double Width = Sim ? Sim->RoadWidthM(TCHAR_TO_UTF8(*Road.Type), Road.bOneWay) : 0.0;
		Strip.WidthM = Width > 0.5 ? Width : 7.3;
		Strip.LiftCm = 6.0;
		int32 K = 0;
		for (int32 Q = 0; Q <= Steps; ++Q)
		{
			const double U = A0 + (A1 - A0) * Q / Steps;
			while (K + 2 < N && Cum[K + 1] < U)
			{
				++K;
			}
			const FSample& A = Road.S[K];
			const FSample& B = Road.S[K + 1];
			const double D = Cum[K + 1] - Cum[K];
			const double T = D > 1e-9 ? FMath::Clamp((U - Cum[K]) / D, 0.0, 1.0) : 0.0;
			const int32 St = T < 0.5 ? A.Struct : B.Struct;
			Strip.CentrelineCm.Add(ToUE(A.X + (B.X - A.X) * T + OffX, A.Y + (B.Y - A.Y) * T + OffY, A.Z + (B.Z - A.Z) * T + OffZ));
			Strip.Colours.Add(St == 1 ? Bridge : St == 2 ? Tunnel : Asphalt);
			Out.BridgeSamples += St == 1 ? 1 : 0;
			Out.TunnelSamples += St == 2 ? 1 : 0;
		}
		++Out.Roads;
		Out.RoadStrips.Add(MoveTemp(Strip));
	}

	// Lane connectors.
	auto Ground = [&](double X, double Y) { return World.GroundZCm((Y + OffY) * 100.0, (X + OffX) * 100.0) / 100.0; };
	for (const TSharedPtr<FJsonValue>& JV : Juncs)
	{
		const TSharedPtr<FJsonObject> J = JV->AsObject();
		const TArray<TSharedPtr<FJsonValue>>* Conns = nullptr;
		if (!J.IsValid() || !J->TryGetArrayField(TEXT("connectors"), Conns))
		{
			continue;
		}
		for (const TSharedPtr<FJsonValue>& CV : *Conns)
		{
			const TSharedPtr<FJsonObject> C = CV->AsObject();
			const TArray<TSharedPtr<FJsonValue>>* Path2 = nullptr;
			if (!C.IsValid() || !C->TryGetArrayField(TEXT("path"), Path2) || Path2->Num() < 2)
			{
				continue;
			}
			bool bEnabled = true;
			C->TryGetBoolField(TEXT("enabled"), bEnabled);
			FString Turn;
			C->TryGetStringField(TEXT("turn"), Turn);
			FCPUEHeatStrip Strip;
			Strip.WidthM = 1.4;
			Strip.LiftCm = 40.0;
			const FLinearColor Col = Lin(bEnabled ? TurnColour(Turn, Theme) : Theme.TurnDisabled);
			for (const TSharedPtr<FJsonValue>& PV : *Path2)
			{
				const TArray<TSharedPtr<FJsonValue>>& P = PV->AsArray();
				if (P.Num() < 2)
				{
					continue;
				}
				const double X = P[0]->AsNumber(), Y = P[1]->AsNumber();
				const bool bHasZ = P.Num() > 2 && P[2]->Type == EJson::Number && FMath::IsFinite(P[2]->AsNumber());
				const double Z = bHasZ ? P[2]->AsNumber() + OffZ : Ground(X, Y);
				Strip.CentrelineCm.Add(ToUE(X + OffX, Y + OffY, Z));
				Strip.Colours.Add(Col);
			}
			++Out.Connectors;
			Out.DisabledConnectors += bEnabled ? 0 : 1;
			Out.ConnectorStrips.Add(MoveTemp(Strip));
		}
	}

	// Junction surfaces: each ring its own polygon, as the prototype's inspect.js does.
	const FLinearColor ColCw = Asphalt, ColPave = Lin(0xbdbcb7), ColGrass = Lin(0x4f7a32), ColPaving = Lin(0xa9a8a2), ColGore = Lin(0xe8e6df);
	for (const TSharedPtr<FJsonValue>& JV : Juncs)
	{
		const TSharedPtr<FJsonObject> J = JV->AsObject();
		if (!J.IsValid())
		{
			continue;
		}
		static const TCHAR* Keys[4] = {TEXT("carriageway"), TEXT("pavements"), TEXT("islands"), TEXT("gore")};
		static const double Lifts[4] = {5.0, 12.0, 16.0, 8.0};
		for (int32 Kind = 0; Kind < 4; ++Kind)
		{
			const TArray<TSharedPtr<FJsonValue>>* Set = nullptr;
			if (!J->TryGetArrayField(Keys[Kind], Set) || Set->Num() == 0)
			{
				continue;
			}
			// One ring ([[x,y,z],..]) or a list of rings.
			TArray<const TArray<TSharedPtr<FJsonValue>>*> Rings;
			if ((*Set)[0]->Type == EJson::Array && (*Set)[0]->AsArray().Num() > 0 && (*Set)[0]->AsArray()[0]->Type == EJson::Number)
			{
				Rings.Add(Set);
			}
			else
			{
				for (const TSharedPtr<FJsonValue>& RV : *Set)
				{
					if (RV->Type == EJson::Array)
					{
						Rings.Add(&RV->AsArray());
					}
				}
			}
			for (const TArray<TSharedPtr<FJsonValue>>* Ring : Rings)
			{
				TArray<FVector2D> Pts;
				TArray<FVector> World;
				for (const TSharedPtr<FJsonValue>& PV : *Ring)
				{
					const TArray<TSharedPtr<FJsonValue>>& P = PV->AsArray();
					if (P.Num() < 2)
					{
						continue;
					}
					const FVector2D Q(P[0]->AsNumber(), P[1]->AsNumber());
					if (Pts.Num() && FVector2D::Distance(Pts.Last(), Q) < 1e-3)
					{
						continue;
					}
					const bool bHasZ = P.Num() > 2 && P[2]->Type == EJson::Number && FMath::IsFinite(P[2]->AsNumber());
					Pts.Add(Q);
					World.Add(ToUE(Q.X + OffX, Q.Y + OffY, bHasZ ? P[2]->AsNumber() + OffZ : Ground(Q.X, Q.Y)));
				}
				while (Pts.Num() > 1 && FVector2D::Distance(Pts[0], Pts.Last()) < 1e-3)
				{
					Pts.Pop();
					World.Pop();
				}
				if (Pts.Num() < 3)
				{
					continue;
				}
				if (RingArea(Pts) < 0)
				{
					Algo::Reverse(Pts);
					Algo::Reverse(World);
				}
				FCPUEHeatPoly Poly;
				Poly.VertsCm = World;
				TArray<int32> Map;
				for (int32 I = 0; I < Pts.Num(); ++I)
				{
					Map.Add(I);
				}
				EarClip(Pts, Poly.Tris, Map);
				if (Poly.Tris.Num() < 3)
				{
					continue;
				}
				Poly.LiftCm = Lifts[Kind];
				Poly.Colour = Kind == 0 ? ColCw : Kind == 1 ? ColPave : Kind == 3 ? ColGore : (FMath::Abs(RingArea(Pts)) > 20.0 ? ColGrass : ColPaving);
				++Out.JunctionRings[Kind];
				Out.JunctionPolys.Add(MoveTemp(Poly));
			}
		}
	}
	return true;
}

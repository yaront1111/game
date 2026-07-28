// Copyright Epic Games, Inc. All Rights Reserved.

#include "SntDebugSelectionResolver.h"

#if !UE_BUILD_SHIPPING

#include "GameFramework/Actor.h"

namespace
{
bool IsBetterCandidate(
	const FSntDebugSelectionCandidate& Candidate,
	const AActor* BestActor,
	FSntEntityId BestId)
{
	const AActor* Actor = Candidate.Actor.Get();
	if (!IsValid(Actor) || !Candidate.Id.IsValid())
	{
		return false;
	}
	if (BestActor == nullptr || Candidate.Id.GetValue() < BestId.GetValue())
	{
		return true;
	}
	return Candidate.Id == BestId
		&& GetPathNameSafe(Actor) < GetPathNameSafe(BestActor);
}
}

bool FSntDebugSelectionResolver::ParseEntityId(const FString& Text, FSntEntityId& OutId)
{
	OutId = FSntEntityId();
	if (Text.Len() > 64)
	{
		return false;
	}
	FString Digits = Text.TrimStartAndEnd();
	const FString Prefix(TEXT("SntEntityId("));
	if (Digits.StartsWith(Prefix, ESearchCase::CaseSensitive))
	{
		if (!Digits.EndsWith(TEXT(")")))
		{
			return false;
		}
		Digits = Digits.Mid(Prefix.Len(), Digits.Len() - Prefix.Len() - 1);
	}
	if (Digits.IsEmpty())
	{
		return false;
	}

	uint64 Value = 0;
	for (const TCHAR Character : Digits)
	{
		if (Character < TEXT('0') || Character > TEXT('9'))
		{
			return false;
		}
		const uint64 Digit = static_cast<uint64>(Character - TEXT('0'));
		if (Value > (MAX_uint64 - Digit) / 10)
		{
			return false;
		}
		Value = Value * 10 + Digit;
	}
	OutId = FSntEntityId(Value);
	return OutId.IsValid();
}

AActor* FSntDebugSelectionResolver::ResolveFirst(
	const TArray<FSntDebugSelectionCandidate>& Candidates,
	ESntEntityKind Kind)
{
	AActor* BestActor = nullptr;
	FSntEntityId BestId;
	for (const FSntDebugSelectionCandidate& Candidate : Candidates)
	{
		if (Candidate.Kind == Kind && IsBetterCandidate(Candidate, BestActor, BestId))
		{
			BestActor = Candidate.Actor.Get();
			BestId = Candidate.Id;
		}
	}
	return BestActor;
}

AActor* FSntDebugSelectionResolver::ResolveById(
	const TArray<FSntDebugSelectionCandidate>& Candidates,
	FSntEntityId Id)
{
	if (!Id.IsValid())
	{
		return nullptr;
	}

	AActor* BestActor = nullptr;
	for (const FSntDebugSelectionCandidate& Candidate : Candidates)
	{
		if (Candidate.Id == Id && IsBetterCandidate(Candidate, BestActor, Id))
		{
			BestActor = Candidate.Actor.Get();
		}
	}
	return BestActor;
}

#endif // !UE_BUILD_SHIPPING

#include "Progress/AnniversaryProgressSubsystem.h"

#include "Data/AnniversaryRows.h"
#include "Engine/DataTable.h"
#include "Kismet/GameplayStatics.h"
#include "Progress/AnniversarySettings.h"
#include "Save/AnniversarySaveGame.h"

DEFINE_LOG_CATEGORY_STATIC(LogAnniversary, Log, All);

namespace
{
	constexpr int32 NightMinutes = 21 * 60;

	const FName CakeMemoryScheduleId(TEXT("S1930_Home"));
	const FName ReceiptClueId(TEXT("C09"));
	const FName ChocoWordId(TEXT("W_Choco"));

	template <typename RowType>
	const RowType* FindRow(const UDataTable* Table, FName RowId)
	{
		return Table ? Table->FindRow<RowType>(RowId, TEXT("Anniversary"), false) : nullptr;
	}

	template <typename RowType>
	void ForEachRow(const UDataTable* Table, TFunctionRef<void(const FName&, const RowType&)> Visit)
	{
		if (Table)
		{
			Table->ForeachRow<RowType>(TEXT("Anniversary"), Visit);
		}
	}
}

UAnniversaryProgressSubsystem::UAnniversaryProgressSubsystem()
{
	Progress = CreateDefaultSubobject<UAnniversarySaveGame>(TEXT("Progress"));
}

void UAnniversaryProgressSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const UAnniversarySettings* Settings = GetDefault<UAnniversarySettings>();
	Tables.Schedule = Settings->ScheduleTable.LoadSynchronous();
	Tables.Clues = Settings->ClueTable.LoadSynchronous();
	Tables.Blanks = Settings->BlankTable.LoadSynchronous();
	Tables.Contradictions = Settings->ContradictionTable.LoadSynchronous();
	Tables.Endings = Settings->EndingTable.LoadSynchronous();

	if (!Tables.Schedule || !Tables.Clues || !Tables.Blanks || !Tables.Contradictions || !Tables.Endings)
	{
		UE_LOG(LogAnniversary, Warning, TEXT("DataTable이 지정되지 않았습니다. 프로젝트 설정 > Game > Anniversary를 확인하세요."));
	}
}

void UAnniversaryProgressSubsystem::StartNewGame()
{
	Progress = NewObject<UAnniversarySaveGame>(this);
	BeginMorning();
}

bool UAnniversaryProgressSubsystem::LoadGame()
{
	UAnniversarySaveGame* Loaded = Cast<UAnniversarySaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	if (!Loaded)
	{
		return false;
	}
	Progress = Loaded;
	return true;
}

TArray<FName> UAnniversaryProgressSubsystem::GetNextScheduleIds() const
{
	const int32 NextMinutes = GetNextMinutes();
	TArray<FName> Result;
	ForEachRow<FScheduleRow>(Tables.Schedule, [&](const FName& Id, const FScheduleRow& Row)
	{
		if (Row.Minutes == NextMinutes && CanMoveTo(Id))
		{
			Result.Add(Id);
		}
	});
	return Result;
}

bool UAnniversaryProgressSubsystem::CanMoveTo(FName ScheduleId) const
{
	const FScheduleRow* Current = GetCurrentSchedule();
	const FScheduleRow* Target = FindRow<FScheduleRow>(Tables.Schedule, ScheduleId);
	if (!Current || !Target || Target->Minutes <= Current->Minutes)
	{
		return false;
	}

	// 밤에는 21:00에 있던 곳에서 22:00를 맞는다.
	if (Current->Minutes >= NightMinutes && Target->Place != Current->Place)
	{
		return false;
	}

	// 마지막 밤은 집에서 보낸다.
	if (Progress->CurrentLoop.bLastNight && Target->Minutes >= NightMinutes && Target->Place != EPlace::Home)
	{
		return false;
	}

	// 원래의 하루는 정해진 장면만 이어지므로 중간 시각을 건너뛴다.
	return Progress->CurrentLoop.LoopNumber == 0 || Target->Minutes == GetNextMinutes() || Target->Minutes == NightMinutes;
}

bool UAnniversaryProgressSubsystem::MoveTo(FName ScheduleId)
{
	if (!CanMoveTo(ScheduleId))
	{
		return false;
	}
	Progress->CurrentLoop.ScheduleId = ScheduleId;
	Save();
	return true;
}

TArray<FName> UAnniversaryProgressSubsystem::GetCluesHere() const
{
	const FLoopRecord& Loop = Progress->CurrentLoop;
	TArray<FName> Result;
	ForEachRow<FClueRow>(Tables.Clues, [&](const FName& Id, const FClueRow& Row)
	{
		if (Row.ScheduleId == Loop.ScheduleId && Row.MinAct <= Loop.Act && Row.Method != EClueMethod::Death)
		{
			Result.Add(Id);
		}
	});
	return Result;
}

FText UAnniversaryProgressSubsystem::GetClueSceneText(FName ClueId) const
{
	const FClueRow* Clue = FindRow<FClueRow>(Tables.Clues, ClueId);
	if (!Clue)
	{
		return FText::GetEmpty();
	}

	const FLoopRecord& Loop = Progress->CurrentLoop;
	const bool bChanged = Clue->ChangeCondition == EClueChange::ReceiptChanged && Loop.bReceiptChanged && Loop.Act == 2;
	return bChanged ? Clue->ChangedContent : Clue->Content;
}

bool UAnniversaryProgressSubsystem::CollectClue(FName ClueId)
{
	if (Progress->CollectedClueIds.Contains(ClueId) || !GetCluesHere().Contains(ClueId))
	{
		return false;
	}
	Progress->CollectedClueIds.Add(ClueId);
	Save();
	return true;
}

TArray<FName> UAnniversaryProgressSubsystem::GetKnownWordIds() const
{
	TArray<FName> Result;
	const auto AddWords = [&Result](const TArray<FName>& WordIds)
	{
		for (const FName WordId : WordIds)
		{
			Result.AddUnique(WordId);
		}
	};

	for (const FName ClueId : Progress->CollectedClueIds)
	{
		if (const FClueRow* Clue = FindRow<FClueRow>(Tables.Clues, ClueId))
		{
			AddWords(Clue->WordIds);
		}
	}
	for (const FName ContradictionId : Progress->CurrentLoop.SolvedContradictionIds)
	{
		if (const FContradictionRow* Contradiction = FindRow<FContradictionRow>(Tables.Contradictions, ContradictionId))
		{
			AddWords(Contradiction->WordIds);
		}
	}
	return Result;
}

FName UAnniversaryProgressSubsystem::CompareClues(FName ClueA, FName ClueB)
{
	if (!Progress->CollectedClueIds.Contains(ClueA) || !Progress->CollectedClueIds.Contains(ClueB))
	{
		return NAME_None;
	}

	FLoopRecord& Loop = Progress->CurrentLoop;
	FName Found;
	ForEachRow<FContradictionRow>(Tables.Contradictions, [&](const FName& Id, const FContradictionRow& Row)
	{
		const bool bMatches = (Row.FirstClueId == ClueA && Row.SecondClueId == ClueB)
			|| (Row.FirstClueId == ClueB && Row.SecondClueId == ClueA);
		if (bMatches && Row.Act <= Loop.Act && !Loop.SolvedContradictionIds.Contains(Id))
		{
			Found = Id;
		}
	});

	if (!Found.IsNone())
	{
		Loop.SolvedContradictionIds.Add(Found);
		Save();
	}
	return Found;
}

bool UAnniversaryProgressSubsystem::IsBlankOpen(FName BlankId) const
{
	const FLoopRecord& Loop = Progress->CurrentLoop;
	const FBlankRow* Blank = FindRow<FBlankRow>(Tables.Blanks, BlankId);
	if (!Blank || Blank->Act > Loop.Act)
	{
		return false;
	}

	bool bOpen = true;
	ForEachRow<FContradictionRow>(Tables.Contradictions, [&](const FName& Id, const FContradictionRow& Row)
	{
		if (Row.OpensBlankId == BlankId && !Loop.SolvedContradictionIds.Contains(Id))
		{
			bOpen = false;
		}
	});
	return bOpen;
}

EBlankResult UAnniversaryProgressSubsystem::SubmitBlank(FName BlankId, const TArray<FName>& WordIds)
{
	FLoopRecord& Loop = Progress->CurrentLoop;
	if (!IsBlankOpen(BlankId) || Loop.SolvedBlankIds.Contains(BlankId))
	{
		return EBlankResult::NotAvailable;
	}

	const TArray<FName> KnownWordIds = GetKnownWordIds();
	for (const FName WordId : WordIds)
	{
		if (!KnownWordIds.Contains(WordId))
		{
			return EBlankResult::NotAvailable;
		}
	}

	const FBlankRow* Blank = FindRow<FBlankRow>(Tables.Blanks, BlankId);
	if (WordIds != Blank->AnswerWordIds)
	{
		return EBlankResult::Wrong;
	}

	Loop.SolvedBlankIds.Add(BlankId);

	// 푼 날 밤이 마지막 밤이다. 이미 집 밖에서 밤을 맞았으면 걸쇠를 걸 수 없으므로 다음 날 밤으로 미룬다.
	const FScheduleRow* Current = GetCurrentSchedule();
	const bool bCanSpendNightAtHome = Current
		&& (Current->Minutes < NightMinutes || (Current->Minutes == NightMinutes && Current->Place == EPlace::Home));
	if (bCanSpendNightAtHome && AreLastNightBlanksSolved())
	{
		Loop.bLastNight = true;
	}

	Save();
	return EBlankResult::Solved;
}

bool UAnniversaryProgressSubsystem::TellCakeMemory(FName CakeWordId)
{
	FLoopRecord& Loop = Progress->CurrentLoop;
	if (Loop.Act != 2 || Loop.ScheduleId != CakeMemoryScheduleId)
	{
		return false;
	}

	// 원래 영수증을 본 뒤에만 바뀐다. 그래야 B4의 단서가 사라지지 않는다.
	if (CakeWordId == ChocoWordId && Progress->CollectedClueIds.Contains(ReceiptClueId))
	{
		Loop.bReceiptChanged = true;
		Save();
	}
	return true;
}

bool UAnniversaryProgressSubsystem::DieAndRewind()
{
	FLoopRecord& Loop = Progress->CurrentLoop;
	if (Loop.bLastNight || !GetCurrentSchedule() || GetNextMinutes() != INDEX_NONE)
	{
		return false;
	}

	ForEachRow<FClueRow>(Tables.Clues, [&](const FName& Id, const FClueRow& Row)
	{
		if (Row.Method == EClueMethod::Death && Row.ScheduleId == Loop.ScheduleId && Row.MinAct <= Loop.Act)
		{
			Progress->CollectedClueIds.AddUnique(Id);
		}
	});

	int32 NextAct = 1;
	ForEachRow<FBlankRow>(Tables.Blanks, [&](const FName& Id, const FBlankRow& Row)
	{
		if (Row.bAdvancesAct && Loop.SolvedBlankIds.Contains(Id))
		{
			++NextAct;
		}
	});

	++Loop.LoopNumber;
	Loop.Act = NextAct;
	Loop.bLastNight = AreLastNightBlanksSolved();
	BeginMorning();
	return true;
}

bool UAnniversaryProgressSubsystem::ReturnToLoop(int32 LoopNumber)
{
	const FLoopRecord* Start = Progress->LoopStarts.FindByPredicate(
		[LoopNumber](const FLoopRecord& Record) { return Record.LoopNumber == LoopNumber; });
	if (!Progress->CanSelectLoop() || !Start)
	{
		return false;
	}
	Progress->CurrentLoop = *Start;
	Save();
	return true;
}

bool UAnniversaryProgressSubsystem::SendEvidence()
{
	if (!IsLastNightAtHome())
	{
		return false;
	}
	Progress->CurrentLoop.bEvidenceSent = true;
	Save();
	return true;
}

FName UAnniversaryProgressSubsystem::LeaveHome()
{
	return FinishLastNight(true, false);
}

FName UAnniversaryProgressSubsystem::LockLatch()
{
	return FinishLastNight(false, true);
}

const FScheduleRow* UAnniversaryProgressSubsystem::GetCurrentSchedule() const
{
	return FindRow<FScheduleRow>(Tables.Schedule, Progress->CurrentLoop.ScheduleId);
}

int32 UAnniversaryProgressSubsystem::GetNextMinutes() const
{
	const FScheduleRow* Current = GetCurrentSchedule();
	const int32 CurrentMinutes = Current ? Current->Minutes : INDEX_NONE;
	int32 NextMinutes = INDEX_NONE;
	ForEachRow<FScheduleRow>(Tables.Schedule, [&](const FName&, const FScheduleRow& Row)
	{
		if (Row.Minutes > CurrentMinutes && (NextMinutes == INDEX_NONE || Row.Minutes < NextMinutes))
		{
			NextMinutes = Row.Minutes;
		}
	});
	return NextMinutes;
}

bool UAnniversaryProgressSubsystem::AreLastNightBlanksSolved() const
{
	bool bAnyRequired = false;
	bool bAllSolved = true;
	ForEachRow<FBlankRow>(Tables.Blanks, [&](const FName& Id, const FBlankRow& Row)
	{
		if (Row.bRequiredForLastNight)
		{
			bAnyRequired = true;
			bAllSolved &= Progress->CurrentLoop.SolvedBlankIds.Contains(Id);
		}
	});
	return bAnyRequired && bAllSolved;
}

bool UAnniversaryProgressSubsystem::IsLastNightAtHome() const
{
	const FScheduleRow* Current = GetCurrentSchedule();
	return Progress->CurrentLoop.bLastNight && Current && Current->Minutes >= NightMinutes && Current->Place == EPlace::Home;
}

FName UAnniversaryProgressSubsystem::FinishLastNight(bool bOpenedDoor, bool bLockedLatch)
{
	if (!IsLastNightAtHome())
	{
		return NAME_None;
	}

	const FLoopRecord& Loop = Progress->CurrentLoop;
	FName Ending;
	int32 MostConditions = 0;
	ForEachRow<FEndingRow>(Tables.Endings, [&](const FName& Id, const FEndingRow& Row)
	{
		const bool bNeedsBlank = !Row.RequiredBlankId.IsNone();
		const bool bMatches = (!Row.bOpenedDoor || bOpenedDoor)
			&& (!Row.bSentEvidence || Loop.bEvidenceSent)
			&& (!Row.bLockedLatch || bLockedLatch)
			&& (!bNeedsBlank || Loop.SolvedBlankIds.Contains(Row.RequiredBlankId));
		const int32 Conditions = int32(Row.bOpenedDoor) + int32(Row.bSentEvidence) + int32(Row.bLockedLatch) + int32(bNeedsBlank);
		if (bMatches && Conditions > MostConditions)
		{
			Ending = Id;
			MostConditions = Conditions;
		}
	});

	if (!Ending.IsNone())
	{
		Progress->SeenEndingIds.AddUnique(Ending);
		Save();
	}
	return Ending;
}

void UAnniversaryProgressSubsystem::BeginMorning()
{
	FLoopRecord& Loop = Progress->CurrentLoop;

	Loop.ScheduleId = NAME_None;
	const int32 MorningMinutes = GetNextMinutes();
	ForEachRow<FScheduleRow>(Tables.Schedule, [&](const FName& Id, const FScheduleRow& Row)
	{
		if (Row.Minutes == MorningMinutes)
		{
			Loop.ScheduleId = Id;
		}
	});

	// 되돌아간 회차에서 다시 나아가면 그 뒤의 옛 회차는 새 기록으로 바뀐다.
	Progress->LoopStarts.RemoveAll([&Loop](const FLoopRecord& Record) { return Record.LoopNumber >= Loop.LoopNumber; });
	Progress->LoopStarts.Add(Loop);
	Save();
}

void UAnniversaryProgressSubsystem::Save() const
{
	if (!UGameplayStatics::SaveGameToSlot(Progress, SlotName, 0))
	{
		UE_LOG(LogAnniversary, Error, TEXT("저장하지 못했습니다: %s"), *SlotName);
	}
}

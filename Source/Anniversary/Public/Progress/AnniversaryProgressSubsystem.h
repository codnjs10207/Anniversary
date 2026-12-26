#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AnniversaryProgressSubsystem.generated.h"

class UAnniversarySaveGame;
class UDataTable;
struct FScheduleRow;

UENUM(BlueprintType)
enum class EBlankResult : uint8
{
	/** 아직 열리지 않았거나 이미 푼 빈칸, 또는 얻지 못한 낱말을 넣음 */
	NotAvailable,
	Wrong,
	Solved
};

USTRUCT()
struct FAnniversaryTables
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UDataTable> Schedule;

	UPROPERTY()
	TObjectPtr<UDataTable> Clues;

	UPROPERTY()
	TObjectPtr<UDataTable> Blanks;

	UPROPERTY()
	TObjectPtr<UDataTable> Contradictions;

	UPROPERTY()
	TObjectPtr<UDataTable> Endings;
};

/**
 * 게임 진행 규칙. 화면은 이 클래스의 함수만 부르고, 진행 상태를 직접 바꾸지 않는다.
 * 상태가 바뀔 때마다 자동으로 저장한다.
 */
UCLASS()
class ANNIVERSARY_API UAnniversaryProgressSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UAnniversaryProgressSubsystem();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	void SetTables(const FAnniversaryTables& InTables) { Tables = InTables; }

	/** 저장 슬롯 이름. 자동 테스트가 실제 저장 파일을 건드리지 않도록 바꿀 수 있다. */
	FString SlotName = TEXT("Anniversary");

	// 저장

	/** 저장된 진행을 지우고 원래의 하루 07:30에서 시작한다. */
	UFUNCTION(BlueprintCallable, Category = "Anniversary|Save")
	void StartNewGame();

	/** 저장 파일이 없거나 읽지 못하면 false이고, 지금 상태는 그대로다. */
	UFUNCTION(BlueprintCallable, Category = "Anniversary|Save")
	bool LoadGame();

	UFUNCTION(BlueprintPure, Category = "Anniversary|Save")
	const UAnniversarySaveGame* GetProgress() const { return Progress; }

	// 하루의 시간

	/** 바로 다음 시각에 갈 수 있는 칸 */
	UFUNCTION(BlueprintPure, Category = "Anniversary|Schedule")
	TArray<FName> GetNextScheduleIds() const;

	/** 다음 칸이거나 21:00 칸이면 갈 수 있다. 21:00 칸으로 바로 가는 것이 「밤까지 넘기기」다. */
	UFUNCTION(BlueprintPure, Category = "Anniversary|Schedule")
	bool CanMoveTo(FName ScheduleId) const;

	UFUNCTION(BlueprintCallable, Category = "Anniversary|Schedule")
	bool MoveTo(FName ScheduleId);

	// 단서

	/** 지금 칸에서 대화나 조사로 얻을 수 있는 단서. 이미 얻은 단서도 들어 있다. */
	UFUNCTION(BlueprintPure, Category = "Anniversary|Clue")
	TArray<FName> GetCluesHere() const;

	/** 장면에서 보여줄 문구. 수첩에는 이 함수 대신 표의 Content를 그대로 쓴다. */
	UFUNCTION(BlueprintPure, Category = "Anniversary|Clue")
	FText GetClueSceneText(FName ClueId) const;

	/** 새로 얻었을 때만 true */
	UFUNCTION(BlueprintCallable, Category = "Anniversary|Clue")
	bool CollectClue(FName ClueId);

	/** 빈칸에 넣을 수 있는 낱말 */
	UFUNCTION(BlueprintPure, Category = "Anniversary|Clue")
	TArray<FName> GetKnownWordIds() const;

	// 추리

	/** 수첩의 두 단서를 겹친다. 새로 푼 모순의 행 이름을 돌려주고, 없으면 None이다. */
	UFUNCTION(BlueprintCallable, Category = "Anniversary|Deduction")
	FName CompareClues(FName ClueA, FName ClueB);

	UFUNCTION(BlueprintPure, Category = "Anniversary|Deduction")
	bool IsBlankOpen(FName BlankId) const;

	/** WordIds는 문장의 {0}, {1} 순서다. */
	UFUNCTION(BlueprintCallable, Category = "Anniversary|Deduction")
	EBlankResult SubmitBlank(FName BlankId, const TArray<FName>& WordIds);

	/** 2막 19:30에 첫 케이크가 무엇이었는지 들려준다. 초코라고 하면 2막이 끝날 때까지 영수증이 바뀐다. */
	UFUNCTION(BlueprintCallable, Category = "Anniversary|Deduction")
	bool TellCakeMemory(FName CakeWordId);

	// 루프

	/** 22:00 칸에서 죽는다. 죽음 단서를 얻고 다음 회차 07:30으로 간다. 마지막 밤에는 되감기지 않으므로 false다. */
	UFUNCTION(BlueprintCallable, Category = "Anniversary|Loop")
	bool DieAndRewind();

	/** 엔딩을 한 번 본 뒤, 고른 회차의 아침으로 돌아간다. 수첩의 단서는 남는다. */
	UFUNCTION(BlueprintCallable, Category = "Anniversary|Loop")
	bool ReturnToLoop(int32 LoopNumber);

	// 마지막 밤. 21:00부터 집에서만 할 수 있다.

	UFUNCTION(BlueprintCallable, Category = "Anniversary|Ending")
	bool SendEvidence();

	/** 문을 열고 나간다. 엔딩(DT_Endings 행 이름)을 기록하고 돌려주며, 마지막 밤이 아니면 None이다. */
	UFUNCTION(BlueprintCallable, Category = "Anniversary|Ending")
	FName LeaveHome();

	/** 걸쇠를 건다. 돌려주는 값은 LeaveHome과 같다. */
	UFUNCTION(BlueprintCallable, Category = "Anniversary|Ending")
	FName LockLatch();

private:
	UPROPERTY()
	FAnniversaryTables Tables;

	/** 항상 유효하다. */
	UPROPERTY()
	TObjectPtr<UAnniversarySaveGame> Progress;

	const FScheduleRow* GetCurrentSchedule() const;
	/** 지금보다 뒤인 가장 이른 시각. 없으면 INDEX_NONE */
	int32 GetNextMinutes() const;
	bool AreLastNightBlanksSolved() const;
	bool IsLastNightAtHome() const;
	FName FinishLastNight(bool bOpenedDoor, bool bLockedLatch);
	/** 지금 회차 값으로 아침을 시작하고 되돌아갈 지점을 남긴다. */
	void BeginMorning();
	void Save() const;
};

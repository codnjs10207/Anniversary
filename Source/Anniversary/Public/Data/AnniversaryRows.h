#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "AnniversaryRows.generated.h"

// 표끼리의 연결은 모두 행 이름(FName)으로 한다. 기획서 「언리얼 DataTable 구조」 참고.

UENUM(BlueprintType)
enum class EPlace : uint8
{
	Home,
	Office,
	FireSite
};

UENUM(BlueprintType)
enum class EClueMethod : uint8
{
	Talk,
	Inspect,
	Death
};

/** 단서 문구가 FClueRow::ChangedContent로 바뀌는 조건 */
UENUM(BlueprintType)
enum class EClueChange : uint8
{
	None,
	/** FLoopRecord::bReceiptChanged가 켜져 있을 때 (2막, C09) */
	ReceiptChanged
};

UENUM(BlueprintType)
enum class EItemAction : uint8
{
	/** 뒤집고 열어보기 */
	FlipOrOpen,
	/** 연인에게 보여주기 */
	ShowToLover,
	/** 제자리에 두거나 챙기기 */
	PlaceOrTake,
	/** 생활 행동 */
	DailyLife
};

/** DT_Schedule. 행 이름 예: S1200_Home */
USTRUCT(BlueprintType)
struct FScheduleRow : public FTableRowBase
{
	GENERATED_BODY()

	/** 자정부터 센 분. 07:30 = 450 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	int32 Minutes = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	EPlace Place = EPlace::Home;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	FText Summary;
};

/** DT_Words. 행 이름 예: W_WhenFire */
USTRUCT(BlueprintType)
struct FWordRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	FText Text;
};

/** DT_Clues. 행 이름 예: C01 */
USTRUCT(BlueprintType)
struct FClueRow : public FTableRowBase
{
	GENERATED_BODY()

	/** DT_Schedule 행 이름 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	FName ScheduleId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	int32 MinAct = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	EClueMethod Method = EClueMethod::Inspect;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	FText Content;

	/** 이 단서로 얻는 낱말. DT_Words 행 이름 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	TArray<FName> WordIds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	EClueChange ChangeCondition = EClueChange::None;

	/** ChangeCondition을 만족할 때 Content 대신 보여줄 문구 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	FText ChangedContent;
};

/** DT_Blanks. 행 이름 예: B1 */
USTRUCT(BlueprintType)
struct FBlankRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	int32 Act = 1;

	/** 예: "이 문은 {0} {1} 했다" */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	FText Sentence;

	/** {0}, {1} 순서의 정답. DT_Words 행 이름 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	TArray<FName> AnswerWordIds;

	/** DT_Clues 행 이름 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	TArray<FName> ClueIds;

	/** 풀면 다음 날 아침에 막이 하나 넘어간다. B3과 B6만 켠다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	bool bAdvancesAct = false;

	/** 켜진 빈칸을 모두 풀면 그날 밤이 마지막 밤이 된다. B7과 B9만 켠다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	bool bRequiredForLastNight = false;
};

/** DT_Contradictions. 행 이름 예: M1 */
USTRUCT(BlueprintType)
struct FContradictionRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	int32 Act = 1;

	/** 겹칠 두 단서. DT_Clues 행 이름이고 순서는 상관없다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	FName FirstClueId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	FName SecondClueId;

	/** 드러나는 어긋남 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	FText Conflict;

	/** 풀었을 때 수첩에 남는 말 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	FText Result;

	/** 이 빈칸은 자신을 가리키는 모순을 모두 풀어야 열린다. DT_Blanks 행 이름이고, 여는 빈칸이 없으면 None이다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	FName OpensBlankId;

	/** 풀면 얻는 낱말. DT_Words 행 이름 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	TArray<FName> WordIds;
};

/** DT_Items. 행 이름 예: I_Frame */
USTRUCT(BlueprintType)
struct FItemRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	EPlace Place = EPlace::Home;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	FText InspectText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	FText BackText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	TArray<EItemAction> Actions;

	/** DT_Clues 행 이름. 단서와 관계없는 소품이면 비운다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	FName ClueId;
};

/** DT_Reactions. 행 이름 예: R_Frame_Show_2 */
USTRUCT(BlueprintType)
struct FReactionRow : public FTableRowBase
{
	GENERATED_BODY()

	/** DT_Items 행 이름 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	EItemAction Action = EItemAction::FlipOrOpen;

	/** 0이면 모든 막에서 쓴다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	int32 Act = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	FText Line;
};

/**
 * DT_Endings. 행 이름 예: End_True
 * 켜진 조건은 꼭 필요하고, 꺼진 조건은 상관없다. 여러 행이 맞으면 조건이 가장 많은 행이 엔딩이 된다.
 */
USTRUCT(BlueprintType)
struct FEndingRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	bool bOpenedDoor = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	bool bSentEvidence = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	bool bLockedLatch = false;

	/** DT_Blanks 행 이름. 진엔딩만 B8이고 나머지는 비운다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	FName RequiredBlankId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Anniversary")
	FName SceneName;
};

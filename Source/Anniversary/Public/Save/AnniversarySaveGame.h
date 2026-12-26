#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "AnniversarySaveGame.generated.h"

/**
 * 한 회차의 상태. 회차 되돌아가기를 하면 이 안의 값이 모두 그 시점으로 돌아간다.
 * 연인의 기억과 집의 모습은 막에 따라 정해지므로 따로 저장하지 않는다.
 */
USTRUCT(BlueprintType)
struct FLoopRecord
{
	GENERATED_BODY()

	/** 0은 되감기 전 원래의 하루 */
	UPROPERTY(BlueprintReadOnly, Category = "Anniversary")
	int32 LoopNumber = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Anniversary")
	int32 Act = 1;

	/** 지금 있는 시각과 장소. DT_Schedule 행 이름 */
	UPROPERTY(BlueprintReadOnly, Category = "Anniversary")
	FName ScheduleId;

	/** DT_Blanks 행 이름 */
	UPROPERTY(BlueprintReadOnly, Category = "Anniversary")
	TArray<FName> SolvedBlankIds;

	/** DT_Contradictions 행 이름 */
	UPROPERTY(BlueprintReadOnly, Category = "Anniversary")
	TArray<FName> SolvedContradictionIds;

	/** 2막에서 추억을 틀리게 들려줘 케이크 영수증이 초코로 바뀌었는지 */
	UPROPERTY(BlueprintReadOnly, Category = "Anniversary")
	bool bReceiptChanged = false;

	/** 오늘 밤이 마지막 밤인지 */
	UPROPERTY(BlueprintReadOnly, Category = "Anniversary")
	bool bLastNight = false;

	/** 마지막 밤에 증거를 보냈는지 */
	UPROPERTY(BlueprintReadOnly, Category = "Anniversary")
	bool bEvidenceSent = false;
};

UCLASS()
class ANNIVERSARY_API UAnniversarySaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** DT_Endings의 진엔딩 행 이름 */
	static const FName TrueEndingId;

	/** 지금 진행 중인 회차 */
	UPROPERTY(BlueprintReadOnly, Category = "Anniversary")
	FLoopRecord CurrentLoop;

	/** 회차마다 시작 시점의 상태. 회차 되돌아가기에 쓴다. */
	UPROPERTY(BlueprintReadOnly, Category = "Anniversary")
	TArray<FLoopRecord> LoopStarts;

	/** 수첩에 모은 단서(DT_Clues 행 이름). 회차를 되돌려도 남으므로 FLoopRecord 밖에 둔다. */
	UPROPERTY(BlueprintReadOnly, Category = "Anniversary")
	TArray<FName> CollectedClueIds;

	/** 본 엔딩(DT_Endings 행 이름) */
	UPROPERTY(BlueprintReadOnly, Category = "Anniversary")
	TArray<FName> SeenEndingIds;

	/** 회차 선택은 엔딩을 하나라도 본 뒤에 열린다. */
	UFUNCTION(BlueprintPure, Category = "Anniversary")
	bool CanSelectLoop() const;

	/** 연인의 시점은 진엔딩을 본 뒤에 열린다. */
	UFUNCTION(BlueprintPure, Category = "Anniversary")
	bool CanViewLoverPerspective() const;
};

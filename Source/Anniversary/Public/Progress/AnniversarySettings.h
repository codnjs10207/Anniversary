#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "AnniversarySettings.generated.h"

class UDataTable;

/** 프로젝트 설정 > Game > Anniversary. Data 폴더의 CSV로 만든 DataTable을 지정한다. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Anniversary"))
class ANNIVERSARY_API UAnniversarySettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	UPROPERTY(Config, EditAnywhere, Category = "DataTable", meta = (RequiredAssetDataTags = "RowStructure=/Script/Anniversary.ScheduleRow"))
	TSoftObjectPtr<UDataTable> ScheduleTable;

	UPROPERTY(Config, EditAnywhere, Category = "DataTable", meta = (RequiredAssetDataTags = "RowStructure=/Script/Anniversary.ClueRow"))
	TSoftObjectPtr<UDataTable> ClueTable;

	UPROPERTY(Config, EditAnywhere, Category = "DataTable", meta = (RequiredAssetDataTags = "RowStructure=/Script/Anniversary.BlankRow"))
	TSoftObjectPtr<UDataTable> BlankTable;

	UPROPERTY(Config, EditAnywhere, Category = "DataTable", meta = (RequiredAssetDataTags = "RowStructure=/Script/Anniversary.ContradictionRow"))
	TSoftObjectPtr<UDataTable> ContradictionTable;

	UPROPERTY(Config, EditAnywhere, Category = "DataTable", meta = (RequiredAssetDataTags = "RowStructure=/Script/Anniversary.EndingRow"))
	TSoftObjectPtr<UDataTable> EndingTable;
};

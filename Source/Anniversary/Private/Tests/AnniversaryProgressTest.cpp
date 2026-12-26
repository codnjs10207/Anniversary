#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Data/AnniversaryRows.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Progress/AnniversaryProgressSubsystem.h"
#include "Save/AnniversarySaveGame.h"

namespace
{
	UDataTable* LoadCsv(FAutomationTestBase& Test, const TCHAR* Name, UScriptStruct* RowStruct, int32 ExpectedRows)
	{
		UDataTable* Table = NewObject<UDataTable>();
		Table->RowStruct = RowStruct;

		FString Csv;
		const FString Path = FPaths::ProjectDir() / TEXT("Data") / FString(Name) + TEXT(".csv");
		Test.TestTrue(FString::Printf(TEXT("%s 읽기"), Name), FFileHelper::LoadFileToString(Csv, *Path));
		for (const FString& Problem : Table->CreateTableFromCSVString(Csv))
		{
			Test.AddError(FString::Printf(TEXT("%s: %s"), Name, *Problem));
		}
		Test.TestEqual(FString::Printf(TEXT("%s 행 수"), Name), Table->GetRowMap().Num(), ExpectedRows);
		return Table;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAnniversaryProgressTest, "Anniversary.Progress.Playthrough",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

/** 저장소의 CSV로 원래의 하루부터 마지막 밤, 회차 되돌아가기까지 진행한다. */
bool FAnniversaryProgressTest::RunTest(const FString& Parameters)
{
	FAnniversaryTables Tables;
	Tables.Schedule = LoadCsv(*this, TEXT("DT_Schedule"), FScheduleRow::StaticStruct(), 14);
	Tables.Clues = LoadCsv(*this, TEXT("DT_Clues"), FClueRow::StaticStruct(), 23);
	Tables.Blanks = LoadCsv(*this, TEXT("DT_Blanks"), FBlankRow::StaticStruct(), 9);
	Tables.Contradictions = LoadCsv(*this, TEXT("DT_Contradictions"), FContradictionRow::StaticStruct(), 8);
	Tables.Endings = LoadCsv(*this, TEXT("DT_Endings"), FEndingRow::StaticStruct(), 4);
	LoadCsv(*this, TEXT("DT_Words"), FWordRow::StaticStruct(), 18);

	const FString TestSlot = TEXT("AnniversaryAutomationTest");
	const auto MakeSubsystem = [&]
	{
		UAnniversaryProgressSubsystem* Subsystem = NewObject<UAnniversaryProgressSubsystem>(NewObject<UGameInstance>(GEngine));
		Subsystem->SetTables(Tables);
		Subsystem->SlotName = TestSlot;
		return Subsystem;
	};
	UAnniversaryProgressSubsystem* Game = MakeSubsystem();

	const auto Loop = [&]() -> const FLoopRecord& { return Game->GetProgress()->CurrentLoop; };
	const auto Go = [&](const TCHAR* Id) { TestTrue(FString::Printf(TEXT("%s로 이동"), Id), Game->MoveTo(Id)); };
	const auto CannotGo = [&](const TCHAR* Id) { TestFalse(FString::Printf(TEXT("%s로 이동 불가"), Id), Game->CanMoveTo(Id)); };
	const auto Collect = [&](const TCHAR* Id) { TestTrue(FString::Printf(TEXT("%s 얻기"), Id), Game->CollectClue(Id)); };
	const auto Compare = [&](const TCHAR* A, const TCHAR* B, const TCHAR* Expected)
	{
		TestEqual(FString::Printf(TEXT("%s와 %s 겹치기"), A, B), Game->CompareClues(A, B), FName(Expected));
	};
	const auto Submit = [&](const TCHAR* Id, const TArray<FName>& Words, EBlankResult Expected)
	{
		TestTrue(FString::Printf(TEXT("%s 판정"), Id), Game->SubmitBlank(Id, Words) == Expected);
	};
	const auto CheckEnding = [&](FName Actual, const TCHAR* Expected)
	{
		TestEqual(FString::Printf(TEXT("엔딩 %s"), Expected), Actual, FName(Expected));
	};
	const auto Die = [&](int32 ExpectedLoop, int32 ExpectedAct)
	{
		TestTrue(TEXT("되감기"), Game->DieAndRewind());
		TestEqual(TEXT("회차"), Loop().LoopNumber, ExpectedLoop);
		TestEqual(TEXT("막"), Loop().Act, ExpectedAct);
		TestEqual(TEXT("아침"), Loop().ScheduleId, FName(TEXT("S0730_Home")));
	};

	// 원래의 하루
	Game->StartNewGame();
	Go(TEXT("S0900_Office"));
	Go(TEXT("S1930_Home"));
	TestFalse(TEXT("22:00 전에는 죽지 않음"), Game->DieAndRewind());
	Go(TEXT("S2200_FireSite"));
	Die(1, 1);
	TestTrue(TEXT("죽음 단서 C05"), Game->GetProgress()->CollectedClueIds.Contains(FName(TEXT("C05"))));

	// 1막
	Collect(TEXT("C01"));
	TestFalse(TEXT("같은 단서는 한 번만"), Game->CollectClue(TEXT("C01")));
	TestFalse(TEXT("2막 단서는 아직 없음"), Game->CollectClue(TEXT("C08")));
	TestFalse(TEXT("다른 칸의 단서"), Game->CollectClue(TEXT("C02")));
	CannotGo(TEXT("S1500_FireSite"));
	Go(TEXT("S0900_Office"));
	Collect(TEXT("C02"));
	Submit(TEXT("B1"), { TEXT("W_AutoOpen"), TEXT("W_WhenFire") }, EBlankResult::Wrong);
	Submit(TEXT("B1"), { TEXT("W_WhenFire"), TEXT("W_AutoOpen") }, EBlankResult::Solved);
	Submit(TEXT("B2"), { TEXT("W_Opened"), TEXT("W_LockedAgain") }, EBlankResult::NotAvailable);
	TestEqual(TEXT("12:00에는 두 곳 중 하나"), Game->GetNextScheduleIds().Num(), 2);
	Go(TEXT("S1200_Office"));
	Go(TEXT("S1500_FireSite"));
	Collect(TEXT("C03"));
	Go(TEXT("S1800_Office"));
	Collect(TEXT("C04"));
	Submit(TEXT("B2"), { TEXT("W_Opened"), TEXT("W_LockedAgain") }, EBlankResult::Solved);
	Go(TEXT("S1930_Home"));
	Go(TEXT("S2100_Office"));
	CannotGo(TEXT("S2200_Home"));
	Go(TEXT("S2200_Office"));
	Die(2, 1);

	Go(TEXT("S2100_Home"));
	Go(TEXT("S2200_Home"));
	Die(3, 1);

	Submit(TEXT("B3"), { TEXT("W_Door"), TEXT("W_Person") }, EBlankResult::NotAvailable);
	Compare(TEXT("C01"), TEXT("C02"), TEXT("None"));
	Compare(TEXT("C06"), TEXT("C05"), TEXT("M1"));
	Compare(TEXT("C02"), TEXT("C07"), TEXT("M2"));
	Submit(TEXT("B3"), { TEXT("W_Door"), TEXT("W_Person") }, EBlankResult::Solved);
	TestEqual(TEXT("막은 다음 날 아침에 넘어감"), Loop().Act, 1);
	Go(TEXT("S2100_Home"));
	Go(TEXT("S2200_Home"));
	Die(4, 2);

	// 2막
	Collect(TEXT("C08"));
	Collect(TEXT("C12"));
	Go(TEXT("S0900_Office"));
	Go(TEXT("S1200_Home"));
	const FString OriginalReceipt = Game->GetClueSceneText(TEXT("C09")).ToString();
	Collect(TEXT("C09"));
	Go(TEXT("S1500_FireSite"));
	Go(TEXT("S1800_Home"));
	Collect(TEXT("C11"));
	Compare(TEXT("C09"), TEXT("C11"), TEXT("M3"));
	Compare(TEXT("C11"), TEXT("C12"), TEXT("M5"));
	TestFalse(TEXT("추억은 19:30에만"), Game->TellCakeMemory(TEXT("W_Choco")));
	Go(TEXT("S1930_Home"));
	TestFalse(TEXT("초코는 빈칸에 쓸 수 없음"), Game->GetKnownWordIds().Contains(FName(TEXT("W_Choco"))));
	TestTrue(TEXT("추억 들려주기"), Game->TellCakeMemory(TEXT("W_Choco")));
	Go(TEXT("S2100_Home"));
	Go(TEXT("S2200_Home"));
	Die(5, 2);

	TestNotEqual(TEXT("바뀐 영수증"), Game->GetClueSceneText(TEXT("C09")).ToString(), OriginalReceipt);
	Go(TEXT("S0900_Office"));
	Go(TEXT("S1200_Office"));
	Collect(TEXT("C10"));
	Compare(TEXT("C10"), TEXT("C02"), TEXT("M4"));
	Submit(TEXT("B4"), { TEXT("W_HaruBakery"), TEXT("W_Strawberry") }, EBlankResult::Solved);
	Submit(TEXT("B5"), { TEXT("W_Colleague"), TEXT("W_Me") }, EBlankResult::Solved);
	Submit(TEXT("B6"), { TEXT("W_MemoryOfMe"), TEXT("W_OneDay") }, EBlankResult::Solved);
	Go(TEXT("S2100_Home"));
	Go(TEXT("S2200_Home"));
	Die(6, 3);
	TestEqual(TEXT("3막의 영수증"), Game->GetClueSceneText(TEXT("C09")).ToString(), OriginalReceipt);

	// 3막. 21:00에 집 밖에서 B9를 풀면 마지막 밤은 다음 날이다.
	Collect(TEXT("C15"));
	Go(TEXT("S0900_Office"));
	Go(TEXT("S1200_Office"));
	Go(TEXT("S1500_FireSite"));
	Collect(TEXT("C14"));
	Collect(TEXT("C17"));
	Go(TEXT("S1800_Office"));
	Collect(TEXT("C13"));
	Submit(TEXT("B7"), { TEXT("W_2135"), TEXT("W_FrontOfFireSite") }, EBlankResult::Solved);
	Go(TEXT("S1930_Home"));
	Collect(TEXT("C16"));
	Submit(TEXT("B8"), { TEXT("W_Angry"), TEXT("W_WaitedForMe") }, EBlankResult::NotAvailable);
	Compare(TEXT("C15"), TEXT("C16"), TEXT("M8"));
	Submit(TEXT("B8"), { TEXT("W_Angry"), TEXT("W_WaitedForMe") }, EBlankResult::Solved);
	Go(TEXT("S2100_FireSite"));
	Collect(TEXT("C18"));
	Collect(TEXT("C19"));
	Compare(TEXT("C13"), TEXT("C14"), TEXT("M6"));
	Compare(TEXT("C10"), TEXT("C19"), TEXT("M7"));
	Submit(TEXT("B9"), { TEXT("W_Colleague"), TEXT("W_Materials") }, EBlankResult::Solved);
	TestFalse(TEXT("오늘은 마지막 밤이 아님"), Loop().bLastNight);
	CheckEnding(Game->LockLatch(), TEXT("None"));
	Go(TEXT("S2200_FireSite"));
	Die(7, 3);

	// 마지막 밤
	TestTrue(TEXT("마지막 밤"), Loop().bLastNight);
	TestFalse(TEXT("낮에는 증거를 보내지 않음"), Game->SendEvidence());
	CheckEnding(Game->LockLatch(), TEXT("None"));
	CannotGo(TEXT("S2100_FireSite"));
	Go(TEXT("S2100_Home"));
	Go(TEXT("S2200_Home"));
	TestFalse(TEXT("마지막 밤은 되감기지 않음"), Game->DieAndRewind());
	TestFalse(TEXT("엔딩 전에는 회차 선택 불가"), Game->ReturnToLoop(1));

	// 네 엔딩
	CheckEnding(Game->LockLatch(), TEXT("End_Buried"));
	TestFalse(TEXT("연인의 시점은 진엔딩 뒤에"), Game->GetProgress()->CanViewLoverPerspective());

	TestTrue(TEXT("7회차 아침으로"), Game->ReturnToLoop(7));
	Go(TEXT("S2100_Home"));
	CheckEnding(Game->LeaveHome(), TEXT("End_Confirm"));
	TestTrue(TEXT("증거 보내기"), Game->SendEvidence());
	CheckEnding(Game->LeaveHome(), TEXT("End_Confirm"));
	CheckEnding(Game->LockLatch(), TEXT("End_True"));
	TestTrue(TEXT("연인의 시점"), Game->GetProgress()->CanViewLoverPerspective());

	// B8 없이 낮에 B7과 B9를 풀면 그날 밤이 마지막 밤이다.
	TestTrue(TEXT("6회차 아침으로"), Game->ReturnToLoop(6));
	TestFalse(TEXT("보낸 증거도 되돌아감"), Loop().bEvidenceSent);
	Compare(TEXT("C13"), TEXT("C14"), TEXT("M6"));
	Compare(TEXT("C10"), TEXT("C19"), TEXT("M7"));
	Submit(TEXT("B7"), { TEXT("W_2135"), TEXT("W_FrontOfFireSite") }, EBlankResult::Solved);
	Submit(TEXT("B9"), { TEXT("W_Colleague"), TEXT("W_Materials") }, EBlankResult::Solved);
	TestTrue(TEXT("푼 날 밤이 마지막 밤"), Loop().bLastNight);
	Go(TEXT("S2100_Home"));
	TestTrue(TEXT("증거 보내기"), Game->SendEvidence());
	CheckEnding(Game->LockLatch(), TEXT("End_Strangers"));
	TestEqual(TEXT("본 엔딩 수"), Game->GetProgress()->SeenEndingIds.Num(), 4);

	// 회차 되돌아가기와 저장
	TestTrue(TEXT("1회차로"), Game->ReturnToLoop(1));
	TestEqual(TEXT("되돌아간 막"), Loop().Act, 1);
	TestTrue(TEXT("되돌아간 빈칸"), Loop().SolvedBlankIds.IsEmpty());
	TestTrue(TEXT("단서는 남음"), Game->GetProgress()->CollectedClueIds.Contains(FName(TEXT("C19"))));
	TestTrue(TEXT("다시 7회차로"), Game->ReturnToLoop(7));

	Game = MakeSubsystem();
	TestTrue(TEXT("불러오기"), Game->LoadGame());
	TestEqual(TEXT("불러온 회차"), Loop().LoopNumber, 7);
	TestEqual(TEXT("불러온 단서"), Game->GetProgress()->CollectedClueIds.Num(), 19);
	TestEqual(TEXT("불러온 회차 기록"), Game->GetProgress()->LoopStarts.Num(), 8);

	TestTrue(TEXT("2회차로"), Game->ReturnToLoop(2));
	Go(TEXT("S2100_Home"));
	Go(TEXT("S2200_Home"));
	Die(3, 1);
	TestEqual(TEXT("다시 나아가면 뒤의 회차가 바뀜"), Game->GetProgress()->LoopStarts.Num(), 4);

	UGameplayStatics::DeleteGameInSlot(TestSlot, 0);
	return true;
}

#endif

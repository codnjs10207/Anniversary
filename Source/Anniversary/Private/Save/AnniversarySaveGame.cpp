#include "Save/AnniversarySaveGame.h"

const FName UAnniversarySaveGame::TrueEndingId(TEXT("End_True"));

bool UAnniversarySaveGame::CanSelectLoop() const
{
	return !SeenEndingIds.IsEmpty();
}

bool UAnniversarySaveGame::CanViewLoverPerspective() const
{
	return SeenEndingIds.Contains(TrueEndingId);
}

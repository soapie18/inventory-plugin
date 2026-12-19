// Fill out your copyright notice in the Description page of Project Settings.

#include "ItemPickupActor.h"
#include "SlotbasedInventory.h"

// Sets default values for this component's properties
USlotbasedInventory::USlotbasedInventory()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
	
	if (MaxDropDistance <= MinDropDistance)
	{
		MaxDropDistance = MinDropDistance + 10;
	}
}


// Called when the game starts
void USlotbasedInventory::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}


// Called every frame
void USlotbasedInventory::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

// Getter/Helpers 

FItemPickupRowData* USlotbasedInventory::GetHandleData(const FDataTableRowHandle& Handle)
{
	FItemPickupRowData* Data = Handle.GetRow<FItemPickupRowData>(TEXT("Retrieving Data from Handle"));
	return Data;
}

int USlotbasedInventory::GetQuantityAtKey(int IntegerKey)
{
	if (auto ValueAtKey =InventoryMap.Find(IntegerKey))
	{
		return ValueAtKey->Quantity;
	}
	else
	{
		return 0;
	}
}

FDataTableRowHandle USlotbasedInventory::GetHandleAtKey(int IntegerKey)
{
	if (auto ValueAtKey = InventoryMap.Find(IntegerKey))
	{
		return ValueAtKey->Handle;
	}
	else
	{
		return FDataTableRowHandle();
	}
}

float USlotbasedInventory::GetCurrentInventoryValue()
{
	float TotalValue = 0;

	for (auto& MapSlot : InventoryMap)
	{
		TotalValue += MapSlot.Value.Data->ItemValue * MapSlot.Value.Quantity;
	}

	return TotalValue;
}

int USlotbasedInventory::GetNumberOfInventorySlots()
{
	return InventoryMap.Num();
}

/* Gets the FItemRowData from a handle and coverts this into a struct that can be passed out to UI BPs to be broken */
const FUIDisplayData USlotbasedInventory::GetDataForUIDisplay(const FDataTableRowHandle& Handle) 
{
	const FItemPickupRowData* Data = GetHandleData(Handle);	
	
	if (Data == nullptr)
	{
		FUIDisplayData SlotOutputNull;
		SlotOutputNull.DisplayName = FText::GetEmpty();
		SlotOutputNull.ValueOfItem = 0;
		SlotOutputNull.Icon = nullptr;
		SlotOutputNull.DescriptionText = FText::GetEmpty();
		return SlotOutputNull;
	}
	
	FUIDisplayData SlotOutput;
	SlotOutput.DisplayName = Data->ItemDisplayName;
	SlotOutput.ValueOfItem = Data->ItemValue;
	SlotOutput.Icon = Data->ItemIcon;
	SlotOutput.DescriptionText = Data->ItemDescriptionText;
	return SlotOutput;	
}

const int USlotbasedInventory::GetMaxSlots()
{
	return MaxInventorySlots;
}

// Key Functionality

bool USlotbasedInventory::CheckKeyExists(int IntegerKey)
{
	if (InventoryMap.Find(IntegerKey))
	{
		return true;
	}

	return false;
}

const void USlotbasedInventory::FireInventoryChanged()
{
	OnInventoryChanged.Broadcast();
	
	GEngine->AddOnScreenDebugMessage(INDEX_NONE, 2.0f, FColor::Blue, TEXT("OnInventoryChanged Fired"));
}

bool USlotbasedInventory::CheckMaxSlotsHit()
{
	return InventoryMap.Num() >= MaxInventorySlots;
}

int USlotbasedInventory::FindLowestAvailableKey()
{
	int counter = 0;

	for (int i = 0; i < MaxInventorySlots - 1; i++)
	{
		FInventorySlotData* MapSlot = InventoryMap.Find(i);

		if (MapSlot == nullptr)
		{
			return counter;
		}

		counter++;
	}

	return counter;

}

/* Recursively makes slots to handle all quantity passed in of a given item type */
bool USlotbasedInventory::MakeNewMapSlots(int QuantityToAdd, FItemPickupRowData* Row, const FDataTableRowHandle& Handle)
{
	bool AllAdded = false;

	int KeyToUse = 0;

	/* Make a slot with up to the max allowed quantity (if quantity to add does not exceed max) */
	if (QuantityToAdd <= Row->MaxStackHeight)
	{

		FInventorySlotData Slot;
		Slot.Quantity = QuantityToAdd;
		Slot.Handle = Handle;
		Slot.Data = Row;

		KeyToUse = FindLowestAvailableKey();

		InventoryMap.Add(KeyToUse, Slot);

		AllAdded = true;
		
		/* Fire delegate - UI will bind to this */
		FireInventoryChanged();

		return AllAdded;
	}

	/* If quantity to add exceeds max, make a slot with max value, subtract this from left to add, 
	and then call this function again to go through the process of creating a slot with the right quantity in it next time */
	else
	{
		FInventorySlotData Slot;
		Slot.Quantity = Row->MaxStackHeight;
		Slot.Handle = Handle;
		Slot.Data = Row;

		KeyToUse = FindLowestAvailableKey();

		InventoryMap.Add(KeyToUse, Slot);

		QuantityToAdd -= Row->MaxStackHeight;

		if (QuantityToAdd <= 0)
		{
			AllAdded = true;
			
			/* Fire delegate - UI will bind to this */
			FireInventoryChanged();

			return AllAdded;
		}

		if (!CheckMaxSlotsHit())
		{
			AllAdded = MakeNewMapSlots(QuantityToAdd, Row, Handle);
		}


		if (!AllAdded)
		{

			FString Message = "Unable to fit into inventory: ";
			Message.AppendInt(QuantityToAdd);
			GEngine->AddOnScreenDebugMessage(INDEX_NONE, 2.0f, FColor::Blue, Message);


			//TODO: Drop excess by spawning actor
		}

		return AllAdded;
	}

}

bool USlotbasedInventory::AddItemToInventoryMap(const FDataTableRowHandle& ItemHandle, int QuantityToAdd)
{

	FItemPickupRowData* ItemData = GetHandleData(ItemHandle);


	if (ItemData == nullptr)
	{
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 2.0f, FColor::Green, TEXT("Row Null Ptr"));
		return false;
	}

	bool typeAlreadyFound = false;
	
	for (auto& Element : InventoryMap)
	{
		FInventorySlotData& MapSlot = Element.Value;
			
		/* Does the slot have the same item type as the one we're adding? */ 
		if (MapSlot.Handle.RowName == ItemHandle.RowName)
		{
			typeAlreadyFound = true;
			
			const FItemPickupRowData* SlotData = GetHandleData(MapSlot.Handle);

			/* If this one is full, skip to the next */
			if (MapSlot.Quantity >= SlotData->MaxStackHeight)
			{
				continue;
			}

			/* How much space is actually in the slot? */
			int Difference = SlotData->MaxStackHeight - MapSlot.Quantity;

			/* Add the entire QuantityToAdd if there is space in the slot for it */
			if (Difference >= QuantityToAdd)
			{
				DebugPrintAMessage("There was space in an existing slot for the entire QuantityToAdd - returning");
				
				MapSlot.Quantity += QuantityToAdd;

				FireInventoryChanged();

				return true;
			}

			/* Otherwise if there is too much to fit in this slot, lets set it to max */
			else
			{
				QuantityToAdd -= Difference;
				MapSlot.Quantity = SlotData->MaxStackHeight;

				/* Make a slot if possible with the leftovers otherwise just drop the excess */
				if (!CheckMaxSlotsHit())
				{
					DebugPrintAMessage("Made a new slot with overspill - returning");
					
					bool AllAdded = MakeNewMapSlots(QuantityToAdd, ItemData, ItemHandle);
					return AllAdded;
				}
				else
				{
					DebugPrintAMessage("We set a stack to max but had to drop the excess because there was no space to make a new slot - returning");
					//TODO: Drop excess QuantityToAdd
					return true;
				}
			}
		}
		
		/* The map slot did not share the same data, lets check the next one */
		continue;
	}

	/* The inventory was empty, there were no existing slots of this kind, or all existing slots were full. Make a new slot */
	if (!CheckMaxSlotsHit())
	{
		DebugPrintAMessage("Making a new slot - returning");
		
		if (!typeAlreadyFound)
		{
			NumTypesStored++;
			
			FString Message = "Num types stored: ";
			Message.AppendInt(NumTypesStored);
			DebugPrintAMessage(Message);
		}
		
		bool AllAdded = MakeNewMapSlots(QuantityToAdd, ItemData, ItemHandle);
		return AllAdded;
	}

	/* Nothing changed, the inventory was completely full */
	
	DebugPrintAMessage("Nothing changed, the inventory was completely full - returning");
	return false;

}

bool USlotbasedInventory::RemoveQuantityOfItem(int IntegerKey, int QuantityToRemove)
{
    if (QuantityToRemove < 1)
    {
    	return false;
    }

	auto ItemToRemove = InventoryMap.Find(IntegerKey);
	
	if (ItemToRemove == nullptr)
	{
		return false;
	}
	
	/* Check if player has tried to drop all */
	if (QuantityToRemove == ItemToRemove->Quantity)
	{
		return RemoveItemFromInventoryMap(IntegerKey);
	}
	
	/* Otherwise decrement the selected stack by the requested amount and drop that amount it in the world */
	ItemToRemove->Quantity -= QuantityToRemove;
	
	/* Spawning actor to represent dropped item with correct data */
	if (TObjectPtr<AItemPickupActor> ItemDrop = SpawnDroppedItem())
	{
		ItemDrop->bStackSizeOverridden = true;
		ItemDrop->CurrentStack = QuantityToRemove;
		
		ItemDrop->ItemRowHandle = ItemToRemove->Handle;
		ItemDrop->SetMeshFromHandle(ItemDrop->ItemRowHandle);
	}
	else
	{
		DebugPrintAMessage("The Item did not spawn correctly (nullptr)");
	}
	
	return true;
	
}

bool USlotbasedInventory::RemoveItemFromInventoryMap(int IntegerKey)
{
	auto ItemToRemove = InventoryMap.Find(IntegerKey);
	
	if (ItemToRemove == nullptr)
	{
		return false;
	}
	
	bool itemNotUnique = false;
	
	/* 
	 * Checking if the item is the only one of its type before removing it, bc if so, we will need to decrement
	 * NumTypesStored
	 */
	
	for (auto& Element : InventoryMap)
	{
		if (ItemToRemove->Data->ItemID == Element.Value.Data->ItemID)
		{
			itemNotUnique = true;
			break;
		}
	}
	
	if (!itemNotUnique)
	{
		NumTypesStored--;	
	}
	
	/* Spawning actor to represent dropped item with correct data */
	if (TObjectPtr<AItemPickupActor> ItemDrop = SpawnDroppedItem())
	{
		ItemDrop->bStackSizeOverridden = true;
		ItemDrop->CurrentStack = ItemToRemove->Quantity;
		
		ItemDrop->ItemRowHandle = ItemToRemove->Handle;
		ItemDrop->SetMeshFromHandle(ItemDrop->ItemRowHandle);
	}
	else
	{
		DebugPrintAMessage("The Item did not spawn correctly (nullptr)");
	}
	
	InventoryMap.Remove(IntegerKey);
	
	return true;
}

TObjectPtr<AItemPickupActor> USlotbasedInventory::SpawnDroppedItem()
{
	FRotator Rotation = FRotator::ZeroRotator;
	FVector Location = (GetOwner()->GetRootComponent()->GetForwardVector() * RandomiseDropDistance()) + (GetOwner()->GetActorLocation());
	FActorSpawnParameters SpawnInfo;
	
	TObjectPtr<AItemPickupActor> ItemActor = GetWorld()->SpawnActor<AItemPickupActor>(Location, Rotation, SpawnInfo);
	
	return ItemActor;
}

float USlotbasedInventory::RandomiseDropDistance()
{
	float DropDistance = FMath::RandRange(MinDropDistance, MaxDropDistance);

	return DropDistance;
}

void USlotbasedInventory::RepopulateMap(TArray<FInventorySlotData>& SortedArray)
{
	for (int i = 0; i < SortedArray.Num(); i++)
	{
		InventoryMap.Add(i, SortedArray[i]);
	}
}

//Sorting 

/* Deprecated version - keeping to show how I tried different approaches + found errors with them */
void USlotbasedInventory::SortByTypeOld()
{
	if (NumTypesStored > 0 && InventoryMap.Num() > 2)
	{
		TArray <FInventorySlotData> TempArray;
		TempArray.Reserve(InventoryMap.Num());
	
		/* Make a copy of the inventory in TArray form */
		for(auto& Element : InventoryMap)
		{
			TempArray.Add(Element.Value);
		}
		
		InventoryMap.Reset();
		
		/* Only want to do this operation as many times as we have different item types stored, because this seems an expensive algorithm */
		for(int i = 0; i < NumTypesStored-1; i++)
		{
			FString TypeToCompare = TempArray[0].Data->ItemID;
			
			/* Go through the array and shift any stacks that match the ID of the one to check to the end */
			for(int n = 0; n < TempArray.Num(); n++)
			{
				/* If found a match: */
				if (TempArray[n].Data->ItemID == TypeToCompare)
				{
					/* Copy the element */
					FInventorySlotData TempHolder = TempArray[n];
					
					/* Remove the copied element(s), all other elements should shift down to fill the gap */
					TempArray.RemoveAt(n);
					
					/* Add removed element to the end */
					TempArray.Add(TempHolder);
				}
				
				/* Else, continue to next index */
			}
		}
		
		RepopulateMap(TempArray);
		FireInventoryChanged();
		
	}
	else
	{
		DebugPrintAMessage("Sort function didnt need to run");
	}
	
	/* I made a new version that works, in hindsight I could have also went through the array from the back, but I think
	 * my other solution might be more efficient? I don't know */
}

/* New version - works as intended */
void USlotbasedInventory::SortByItemType()
{
	/* Only worth doing all this if there are more than 2 elements of 2 different types */
	if(NumTypesStored > 1 && InventoryMap.Num() > 2)
	{
		TArray <FInventorySlotData> TempArray;
		/* Ensures only 1 resize will occur as I add to this array */
		TempArray.Reserve(InventoryMap.Num());
	
		/* Make a copy of the inventory in TArray form */
		for(auto& Element : InventoryMap)
		{
			TempArray.Add(Element.Value);
		}
		
		/* Leaves slack, avoids resize */
		InventoryMap.Reset();
	
		/* We do NumTypesStored - 1 because if we only have 2 types stored we don't need to sort through the inventory twice */
		for (int i = 0; i < NumTypesStored - 1; i++)
		{
			FString TypeToCompare = TempArray[0].Data->ItemID;
			TArray<int> IndexesToSort;
			
			/* Go through the entire array and find matches, add their indexes to an array of ints */
			for(int n = 0; n < TempArray.Num(); n++)
			{
				if (TempArray[n].Data->ItemID == TypeToCompare)
				{
					IndexesToSort.Add(n);
				}
			}
		
			/* Using the indexes found earlier to be matches, create an array of slots that we will chuck on the end of
			 * TempArray after removing all relevant matches from their respective positions in the TempArray */
			TArray<FInventorySlotData> Matches;
			
			for (auto& StoredIndex : IndexesToSort)
			{
				Matches.Add(TempArray[StoredIndex]);
			}
		
			/* After each element is removed, the entire array contents after it shift down to fill the gap therefore 
			 * changing what is at each index. Therefore, we want to RemoveAt whatever index was next stored in IndexesToSort,
			 * and we want to offset this stored number that would be correct before any shifting, by the amount of positions
			 * it will have shifted (m) */
			for (int m = 0; m < Matches.Num(); m++)
			{	
				/* I won't need this if my maths is right, but it's a precaution */
				if (!IndexesToSort.IsEmpty())
				{
					const int RemoveAtIndex = IndexesToSort[0];
					TempArray.RemoveAt(RemoveAtIndex - m);
					IndexesToSort.RemoveAt(0);
				}
			}
		
			/* Chuck all the matches of the type we wanted on the end together */
			TempArray.Append(Matches);
		
			/* Back to the top to change the type we're looking for */
		}
	
		/* All types have been grouped together, lets update the InventoryMap and the UI */
		RepopulateMap(TempArray);
	
		FireInventoryChanged();
	}
}

/* Simple bubble sort function to sort items in descending stack size order */
void USlotbasedInventory::SortByStackSize()
{
	if (InventoryMap.Num() > 1)
	{
		DebugPrintAMessage("Sorting by stack size");
		
		TArray <FInventorySlotData> TempArray;
		/* Ensures only 1 resize will occur as I add to this array */
		TempArray.Reserve(InventoryMap.Num());
	
		/* Make a copy of the inventory in TArray form */
		for(auto& Element : InventoryMap)
		{
			TempArray.Add(Element.Value);
		}
		
		/* Leaves slack there, avoids resize */
		InventoryMap.Reset();
		
		FInventorySlotData TempHolder;
	
		/* Don't need to check the last one, lowest will naturally gravitate to end */
		for (int i = 0; i < TempArray.Num() - 1; i++)
		{
			/* Don't need to check against the last one, don't need to check against any to the end that are already sorted */
			for (int n = 0; n < TempArray.Num() - i - 1; n++)
			{
				/* Sorting in descending order */
				if (TempArray[n].Quantity < TempArray[n+1].Quantity)
				{
					TempHolder = TempArray[n];
					TempArray[n] = TempArray[n+1];
					TempArray[n+1] = TempHolder;
				}
			}
		}
	
		RepopulateMap(TempArray);
	
		FireInventoryChanged();
	}
	
}

void USlotbasedInventory::SortByValue()
{
	if (NumTypesStored > 1 && InventoryMap.Num() > 1)
	{
		DebugPrintAMessage("Sorting by value");
	
		TArray <FInventorySlotData> TempArray;
		/* Ensures only 1 resize will occur as I add to this array */
		TempArray.Reserve(InventoryMap.Num());
	
		/* Make a copy of the inventory in TArray form */
		for(auto& Element : InventoryMap)
		{
			TempArray.Add(Element.Value);
		}
		
		/* Leaves slack, avoids resize */
		InventoryMap.Reset();
	
		FInventorySlotData TempHolder;
	
		/* Don't need to check the last one, lowest will naturally gravitate to end */
		for (int i = 0; i < TempArray.Num() - 1; i++)
		{
			/* Don't want to check against the last one for index safety, don't need to check against any to the end that 
			 * are already sorted */
			for (int n = 0; n < TempArray.Num() - i - 1; n++)
			{
				/* Sorting in descending order */
				if (TempArray[n].Data->ItemValue < TempArray[n+1].Data->ItemValue)
				{
					DebugPrintAMessage("Made it to the swapping part");
				
					TempHolder = TempArray[n];
					TempArray[n] = TempArray[n+1];
					TempArray[n+1] = TempHolder;
				}
			}
		}
	
		RepopulateMap(TempArray);
	
		FireInventoryChanged();
	}
}

// Debugging output

void USlotbasedInventory::DebugPrintMapElements(FColor colour)
{
	FString Message;

	for (auto& Elem : InventoryMap)
	{
		Message.AppendInt(Elem.Key);
		Message.Append(" : ");
		Message.Append(Elem.Value.Handle.RowName.ToString());
		Message.Append(", ");
		Message.AppendInt(Elem.Value.Quantity);
		Message.Append("... ");
		GEngine->AddOnScreenDebugMessage(1, 10.0f, colour, Message);
	}
}

void USlotbasedInventory::DebugPrintAMessage(const FString& Message)
{
	GEngine->AddOnScreenDebugMessage(INDEX_NONE, 10.0f, FColor::Green, Message);
}
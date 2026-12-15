// Fill out your copyright notice in the Description page of Project Settings.

#include "InventoryComponent.h"



// Sets default values for this component's properties
UInventoryComponent::UInventoryComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	MaxInventorySlots = 10.0f;
}


// Called when the game starts
void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	InventoryMap.Empty();
}


// Called every frame
void UInventoryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

// Getters & Helpers


FItemRowData* UInventoryComponent::GetHandleData(const FDataTableRowHandle& Handle)
{
	FItemRowData* Data = Handle.GetRow<FItemRowData>(TEXT("Retrieving Data from Handle"));
	return Data;
}

int UInventoryComponent::GetQuantityAtKey(int IntegerKey)
{
	if (InventoryMap.Find(IntegerKey) == nullptr)
	{
		return 0;
	}
	
	const FInventorySlot& ValueAtKey = *InventoryMap.Find(IntegerKey);
		
	return ValueAtKey.Quantity;
	
}

FDataTableRowHandle UInventoryComponent::GetHandleAtKey(int IntegerKey)
{
	if (InventoryMap.Find(IntegerKey) == nullptr)
	{
		return FDataTableRowHandle();
	}
	
	const FInventorySlot& ValueAtKey = *InventoryMap.Find(IntegerKey);
		
	return ValueAtKey.Handle;
	
	
}

float UInventoryComponent::GetCurrentInventoryValue()
{
	float TotalValue = 0;

	for (int i = 0; i < MaxInventorySlots - 1; i++)
	{
		FInventorySlot* MapSlotPtr = InventoryMap.Find(i);

		if (MapSlotPtr == nullptr)
		{
			continue;
		}

		auto MapSlot = *MapSlotPtr;


		const FItemRowData* SlotData = GetHandleData(MapSlot.Handle);

		if (SlotData == nullptr)
		{
			DebugPrintAMessage("Current Value Calculation found a null ptr");
			continue;
		}
		
		TotalValue += SlotData->ItemValue * MapSlot.Quantity;
	}

	return TotalValue;
}


int UInventoryComponent::GetNumberOfInventorySlots()
{
	return InventoryMap.Num();
}

/* Gets the FItemRowData from a handle and coverts this into a struct that can be passed out to UI BPs to be broken */
const FSlotDisplayData UInventoryComponent::GetDataForUIDisplay(const FDataTableRowHandle& Handle) 
{
	const FItemRowData* Data = GetHandleData(Handle);	
	
	if (Data == nullptr)
	{
		FSlotDisplayData SlotOutputNull;
		SlotOutputNull.DisplayName = FText::GetEmpty();
		SlotOutputNull.ValueOfItem = 0;
		SlotOutputNull.Icon = nullptr;
		return SlotOutputNull;
	}
	
	FSlotDisplayData SlotOutput;
	SlotOutput.DisplayName = Data->ItemDisplayName;
	SlotOutput.ValueOfItem = Data->ItemValue;
	SlotOutput.Icon = Data->ItemIcon;
	return SlotOutput;	
}

const int UInventoryComponent::GetMaxSlots()
{
	return MaxInventorySlots;
}

// Key Functionality

bool UInventoryComponent::CheckKeyExists(int IntegerKey)
{
	if (InventoryMap.Find(IntegerKey) != nullptr)
	{
		return true;
	}

	return false;
}

const void UInventoryComponent::FireInventoryChanged()
{
	OnInventoryChanged.Broadcast();
	
	GEngine->AddOnScreenDebugMessage(INDEX_NONE, 2.0f, FColor::Blue, TEXT("OnInventoryChanged Fired"));
}

bool UInventoryComponent::CheckMaxSlotsHit()
{
	return InventoryMap.Num() >= MaxInventorySlots;
}

int UInventoryComponent::FindLowestEmptyKey()
{
	int counter = 0;

	for (int i = 0; i < MaxInventorySlots - 1; i++)
	{
		FInventorySlot* MapSlot = InventoryMap.Find(i);

		if (MapSlot == nullptr)
		{
			return counter;
		}

		counter++;
	}

	return counter;

}

/* Recursively makes slots to handle all quantity passed in of a given item type */
bool UInventoryComponent::MakeNewMapSlots(int QuantityToAdd, FItemRowData* Row, const FDataTableRowHandle& Handle)
{
	bool AllAdded = false;

	int KeyToUse = 0;

	/* Make a slot with up to the max allowed quantity (if quantity to add does not exceed max) */
	if (QuantityToAdd <= Row->MaxStackHeight)
	{

		FInventorySlot Slot;
		Slot.Quantity = QuantityToAdd;
		Slot.Handle = Handle;
		Slot.TempData = Row;

		KeyToUse = FindLowestEmptyKey();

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
		FInventorySlot Slot;
		Slot.Quantity = Row->MaxStackHeight;
		Slot.Handle = Handle;
		Slot.TempData = Row;

		KeyToUse = FindLowestEmptyKey();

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


bool UInventoryComponent::AddItemToInventoryMap(const FDataTableRowHandle& ItemHandle, int QuantityToAdd)
{

	FItemRowData* ItemData = GetHandleData(ItemHandle);


	if (ItemData == nullptr)
	{
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 2.0f, FColor::Green, TEXT("Row Null Ptr"));
		return false;
	}


	for (int i = 0; i < MaxInventorySlots - 1; i++)
	{
		if (InventoryMap.Find(i) == nullptr)
		{
			continue;
		}

		FInventorySlot& MapSlot = *InventoryMap.Find(i);

		/* Does the slot have the same item type as the one we're adding? */ 
		if (MapSlot.Handle.RowName == ItemHandle.RowName)
		{
			const FItemRowData* SlotData = GetHandleData(MapSlot.Handle);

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
					bool AllAdded = MakeNewMapSlots(QuantityToAdd, ItemData, ItemHandle);
					return AllAdded;
				}
				else
				{
					//TODO: Drop excess QuantityToAdd
					return false;
				}
			}
		}

		/* There were no slots with the same item type/handle, make one now if not at max slots */
		if (!CheckMaxSlotsHit())
		{
			bool AllAdded = MakeNewMapSlots(QuantityToAdd, ItemData, ItemHandle);
			return AllAdded;
		}
	}

	/* The inventory was empty, make a new slot */
	if (!CheckMaxSlotsHit())
	{
		bool AllAdded = MakeNewMapSlots(QuantityToAdd, ItemData, ItemHandle);
		return AllAdded;
	}

	/* Nothing changed, the inventory was completely full */
	return false;

}

//TODO: Upgrade with quanitity to drop once i have a way to actually get player to input this value in UI side, deduct quantity from stack or drop whole stack depending on input val
//for 'drop all' on context menu
bool UInventoryComponent::RemoveItemFromInventoryMap(int IntegerKey)
{
	if (InventoryMap.Find(IntegerKey) == nullptr)
	{
		return false;
	}
	
	InventoryMap.Remove(IntegerKey);
	
	return true;
}

const TFunction<bool(FInventorySlot, FInventorySlot)> UInventoryComponent::ChoosePredicate(ESortMode SortMode)
{
	switch (SortMode)
	{
	case ESortMode::StackQuantity: return [](FInventorySlot s1, FInventorySlot s2) {return s1.Quantity < s2.Quantity;};
	case ESortMode::ValueAscending: return [](FInventorySlot s1, FInventorySlot s2) {return s1.TempData->ItemValue < s2.TempData->ItemValue;};
	case ESortMode::ValueDescending: return [](FInventorySlot s1, FInventorySlot s2) {return s1.TempData->ItemValue > s2.TempData->ItemValue;};
	default: return [](FInventorySlot s1, FInventorySlot s2) {return s1.Quantity < s2.Quantity;};
	}
}

void UInventoryComponent::SortInventory(ESortMode SortMode)
{
	TArray<FInventorySlot> TempArray;

	for (auto& slot : InventoryMap)
	{
		TempArray.Add(slot.Value);

		InventoryMap.Remove(slot.Key);
	}



	TempArray.Sort(ChoosePredicate(SortMode));

	RepopulateMap(TempArray);

	FireInventoryChanged();
}

void UInventoryComponent::RepopulateMap(TArray<FInventorySlot>& SortedArray)
{
	for (int i = 0; i < SortedArray.Num(); i++)
	{
		InventoryMap.Add(i, SortedArray[i]);
	}
}

// Debug funcs

void UInventoryComponent::DebugPrintMapElements(FColor colour)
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

void UInventoryComponent::DebugPrintAMessage(const FString& Message)
{
	GEngine->AddOnScreenDebugMessage(INDEX_NONE, 10.0f, FColor::Green, Message);
}

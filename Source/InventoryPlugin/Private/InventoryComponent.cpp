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


	for (auto& Element : InventoryMap)
	{
		FInventorySlot& MapSlot = Element.Value;
			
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

	/* The inventory was empty or there were no existing slots of this kind, make a new slot */
	if (!CheckMaxSlotsHit())
	{
		DebugPrintAMessage("Making a new slot because the inventory was empty or there were no existing slots of picked up item type - returning");
		
		NumTypesStored++;
		
		bool AllAdded = MakeNewMapSlots(QuantityToAdd, ItemData, ItemHandle);
		return AllAdded;
	}

	/* Nothing changed, the inventory was completely full */
	
	DebugPrintAMessage("Nothing changed, the inventory was completely full - returning");
	return false;

}

//TODO: Upgrade with quanitity to drop once i have a way to actually get player to input this value in UI side (slider), deduct quantity from stack or drop whole stack depending on input val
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


void UInventoryComponent::SortByItemType()
{
	if(NumTypesStored > 0)
	{
		TArray <FInventorySlot> TempArray;
	
		/* Make a copy of the inventory in TArray form */
		for(auto& Element : InventoryMap)
		{
			TempArray.Add(Element.Value);
		}
		
		InventoryMap.Empty();
		
		
		/* Only want to do this operation as many times as we have different item types stored, because this seems an expensive algorithm */
		for(int i = 0; i < NumTypesStored; i++)
		{
			FString TypeToCompare = TempArray[0].TempData->ItemID;
			
			/* Go through the array and shift any stacks that match the ID of the one to check to the end */
			for(int n = 0; n < TempArray.Num(); n++)
			{
				/* If found a match.. */
				if (TempArray[n].TempData->ItemID == TypeToCompare)
				{
					/* Copy the element */
					TArray <FInventorySlot> Matches;
					Matches.Add(TempArray[n]);
					
					/* We also want to check if the one after it is the right type until we hit one that isn't, because 
					 * after the shift, they will get missed in the next for loop iteration */
					
					//is it worth remodelling the algorithm to go thru full array, within that nest a loop that looks for matches beyond it,
					//appends a list of 'matches' and then breaks when it hits something that isnt a match, goes again from next index up.
					//THEN once its been thru the array fully searching for one type it should go through again for the next type. 
					
					
					/* Remove the copied element(s), all other elements should shift down to fill the gap */
					TempArray.RemoveAt(n);
					
				}
				
				/* Else, continue to next index */
			}
		}
		
		RepopulateMap(TempArray);
		
		FireInventoryChanged();
	}
	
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

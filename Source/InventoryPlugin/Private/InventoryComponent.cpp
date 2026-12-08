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
	
	for (int i = 0; i < MaxInventorySlots; i++)
	{
		InventoryMap.Add(i, nullptr);
	}
	
	FString Message = "Display Map has keys: ";
	Message.AppendInt(InventoryMap.Num());
	DebugPrintAMessage(Message);
}


// Called every frame
void UInventoryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

// Getters & Helpers

bool UInventoryComponent::IsDisplayMapValueNull(int Index)
{
	if (InventoryMap.Find(Index) == nullptr)
	{
		DebugPrintAMessage("The key did not exist in the map");
		return false;
	}
	
	 if (*InventoryMap.Find(Index) == nullptr)
	 {
		 return true;
	 }

	 else
	 {
		 return false;
	 }
}

/*UInventoryComponent::GetArrayValueStoredAtKey(int IntegerKey)
{
	
}*/

const FItemRowData* UInventoryComponent::GetHandleData(const FDataTableRowHandle& Handle)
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
	
	const auto ValueAtKey = *InventoryMap.Find(IntegerKey);
		
	return ValueAtKey->Quantity;
	
}

FDataTableRowHandle UInventoryComponent::GetHandleAtKey(int IntegerKey)
{
	if (InventoryMap.Find(IntegerKey) == nullptr)
	{
		return FDataTableRowHandle();
	}
	
	const auto ValueAtKey = *InventoryMap.Find(IntegerKey);
		
	return ValueAtKey->Handle;
	
	
}

float UInventoryComponent::GetCurrentValue()
{
	float TotalValue = 0;

	for (const FInventorySlot& Slot : InventoryArray)
	{
		const FItemRowData* SlotData = GetHandleData(Slot.Handle);
		
		TotalValue += SlotData->ItemValue * Slot.Quantity;
	}

	return TotalValue;
}

int UInventoryComponent::GetInventoryArrayLength()
{
	return InventoryArray.Num();
}

int UInventoryComponent::GetTotalArrayItemsQuantity()
{
	int TotalQuantity = 0;

	for (const FInventorySlot& Slot : InventoryArray)
	{
		TotalQuantity += Slot.Quantity;
	}

	return TotalQuantity;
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

//i want to loop through my entire map, which consists of max possible slots, and get them in date with the array. this will shift everything into the first possible map keys so would revert drag and drop stuff.
//probably best used for like after sorting, after picking up. After dropping may require some fancier stuff?
//later when i do drag and drop i might need to extend or change this approach. how to preserve any order changes in map?
//also this will bug tf out if i exceed max poss slots which is currently possible :(

void UInventoryComponent::AlignKeyWithArrayIndex(int IntegerKey, int Index)
{
	auto ValueAtKey = InventoryMap.Find(IntegerKey);
	
	if (ValueAtKey == nullptr)
	{
		return;
	}
	
	*ValueAtKey = &InventoryArray[Index]; 
}

void UInventoryComponent::SetMapKeyToNull(int IntegerKey)
{
	InventoryMap[IntegerKey] = nullptr;
}

void UInventoryComponent::AlignMapWithArray()
{
	for (int i = 0; i < InventoryMap.Num(); i++)
	{
		if (i > InventoryArray.Num() - 1)
		{
			InventoryMap[i] = nullptr;
			continue;
		}
		
		AlignKeyWithArrayIndex(i, i);
	}
}

const void UInventoryComponent::FireInventoryChanged()
{
	OnInventoryChanged.Broadcast();
	
	GEngine->AddOnScreenDebugMessage(INDEX_NONE, 2.0f, FColor::Blue, TEXT("OnInventoryChanged Fired"));
}

bool UInventoryComponent::CheckMaxSlotsHit()
{
	return InventoryArray.Num() >= MaxInventorySlots;
}


bool UInventoryComponent::MakeNewArraySlot(int QuantityToAdd, const FItemRowData* Row, const FDataTableRowHandle& Handle)
{
	bool AllAdded = false;


	/* Make a slot with up to the max allowed quantity (if quantity to add does not exceed max) */
	if (QuantityToAdd <= Row->MaxStackHeight)
	{

		FInventorySlot Stack;
		Stack.Quantity = QuantityToAdd;
		Stack.Handle = Handle;
		Stack.IndexInArray = InventoryArray.Num();

		InventoryArray.Add(Stack);

		

		if (CheckMaxSlotsHit())
		{
			AllSlotsFilled = true;
		}

		AllAdded = true;
		
		AlignMapWithArray();

		/* Fire delegate - UI will bind to this */
		FireInventoryChanged();

		return AllAdded;
	}

	/* If quantity to add exceeds max, make a slot with max value, subtract this from left to add, 
	and then call this function again to go through the process of creating a slot with the right quantity in it next time */
	else
	{
		FInventorySlot Stack;
		Stack.Quantity = Row->MaxStackHeight;
		Stack.Handle = Handle;
		Stack.IndexInArray = InventoryArray.Num();

		InventoryArray.Add(Stack);


		if (CheckMaxSlotsHit())
		{
			AllSlotsFilled = true;
		}

		QuantityToAdd -= Row->MaxStackHeight;

		if (QuantityToAdd <= 0)
		{
			AllAdded = true;
			
			AlignMapWithArray();

			/* Fire delegate - UI will bind to this */
			FireInventoryChanged();

			return AllAdded;
		}

		if (!AllSlotsFilled)
		{
			AllAdded = MakeNewArraySlot(QuantityToAdd, Row, Handle);
		}


		if (!AllAdded)
		{
			AllSlotsFilled = true;

			FString Message = "Unable to fit into inventory: ";
			Message.AppendInt(QuantityToAdd);
			GEngine->AddOnScreenDebugMessage(INDEX_NONE, 2.0f, FColor::Blue, Message);


			//TODO: Drop excess by spawning actor
		}

		return AllAdded;
	}

}



bool UInventoryComponent::AddItemToInventoryArray(const FDataTableRowHandle& ItemHandle, int QuantityToAdd)
{

	const FItemRowData* RowData = GetHandleData(ItemHandle);


	if (RowData == nullptr)
	{
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 2.0f, FColor::Green, TEXT("Row Null Ptr"));
		return false;
	}

	bool AllQuantityAdded = false;

	for (FInventorySlot& Slot : InventoryArray)
	{

		//Is there an existing slot storing same item?
		if (Slot.Handle.RowName == ItemHandle.RowName)
		{
			const FItemRowData* SlotData = GetHandleData(Slot.Handle);
			
			//Is it full? Skip to next index if so.
			if (Slot.Quantity >= SlotData->MaxStackHeight)
			{
				continue;
			}

			//Onwards assumes found a matching slot WITH space.

			//Finding the difference between the current stack height of the slot and the max stack height, and subtracting
			//this from amount left to allocate to the inventory. Figuring out how much quantity we should add to the stack found.

			int Difference = SlotData->MaxStackHeight - Slot.Quantity;

			if (Difference >= QuantityToAdd)
			{
				Slot.Quantity += QuantityToAdd;

				AllQuantityAdded = true;

				/* Fire delegate - UI will bind to this */
				FireInventoryChanged();

				return AllQuantityAdded;
			}

			else
			{
				/* Quantity left to add was larger than space in found slot so set the slot to max and track how much we have left to add to yet another slot */
				QuantityToAdd -= Difference;
				Slot.Quantity = SlotData->MaxStackHeight;

				if (!AllSlotsFilled)
				{
					AllQuantityAdded = MakeNewArraySlot(QuantityToAdd, RowData, ItemHandle);

					return AllQuantityAdded;
				}

			}

		}

		else
		{

			AllQuantityAdded = MakeNewArraySlot(QuantityToAdd, RowData, ItemHandle);

			return AllQuantityAdded;
		}
	}

	AllQuantityAdded = MakeNewArraySlot(QuantityToAdd, RowData, ItemHandle);

	return AllQuantityAdded;

}

//TODO: Upgrade with quanitity to drop once i have a way to actually get player to input this value in UI side, deduct quantity from stack or drop whole stack depending on input val

bool UInventoryComponent::RemoveItemFromInventoryArray(int Index)
{
	auto ValueAtKey = InventoryMap.Find(Index);
		
	if (ValueAtKey == nullptr)
	{
		DebugPrintAMessage("Tried to access a map key that doesn't exist when removing from inventory");
		return false;
	}
	
	FInventorySlot* InventorySlotPtr = *ValueAtKey;
	
	if (InventorySlotPtr != nullptr)
	{
		SetMapKeyToNull(Index);

		InventoryArray.RemoveAt(InventorySlotPtr->IndexInArray);

		for (int i = 0; i < InventoryArray.Num(); i++)
		{
			InventoryArray[i].IndexInArray = i;
		}
		
		//i dont think the map is aligning with the array.
		

		return true;
	}
	
	return false;
}



// Debug funcs

void UInventoryComponent::DebugPrintItemsStored()
{
	FString Message;

	for (const FInventorySlot& Slot : InventoryArray)
	{
		const FItemRowData* SlotData = GetHandleData(Slot.Handle);
		
		Message.Append(SlotData->ItemID + " : ");
		Message.AppendInt(Slot.Quantity);
		Message.Append(", ");
		Message.AppendInt(Slot.IndexInArray);
		Message.Append(", ");

		GEngine->AddOnScreenDebugMessage(2, 10.0f, FColor::Green, Message);
	}
}

void UInventoryComponent::DebugPrintMapElements()
{
	FString Message;

	for (auto& Member : InventoryMap)
	{
		if (Member.Value == nullptr)
		{
			Message.AppendInt(Member.Key);
			Message.Append(" : ");
			Message.Append("No Data... ");
			GEngine->AddOnScreenDebugMessage(1, 10.0f, FColor::Purple, Message);
			
			continue;
		}
		
		const FItemRowData* ElemData = GetHandleData(Member.Value->Handle);
		
		if (ElemData == nullptr)
		{
			continue;
		}
	
		Message.AppendInt(Member.Key);
		Message.Append(" : ");
		Message.Append(ElemData->ItemID);
		Message.Append(", ");
		Message.AppendInt(Member.Value->IndexInArray);
		Message.Append("... ");
		GEngine->AddOnScreenDebugMessage(1, 10.0f, FColor::Purple, Message);
	}
}

void UInventoryComponent::DebugPrintAMessage(const FString& Message)
{
	GEngine->AddOnScreenDebugMessage(INDEX_NONE, 10.0f, FColor::Green, Message);
}








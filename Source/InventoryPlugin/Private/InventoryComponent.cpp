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

	// ...

}


// Called every frame
void UInventoryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}


// Getters



float UInventoryComponent::GetCurrentValue()
{
	float TotalValue = 0;

	for (const FInventorySlot& Slot : InventoryArray)
	{
		TotalValue += Slot.RowData->ItemValue;
	}

	return TotalValue;
}

int UInventoryComponent::GetNumberOfStacks()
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

const FDataTableRowHandle UInventoryComponent::GetDataAtIndex(int index)
{
	return InventoryArray[index].Handle;
}

FItemRowData* UInventoryComponent::GetHandleData(const FDataTableRowHandle& Handle) const
{
	FItemRowData* Data = Handle.GetRow<FItemRowData>(TEXT("Retrieving Data from Handle"));
	return Data;
}


// Key Functionality


//TODO: Fire delegate at all relevant update points for UI to update.


bool UInventoryComponent::CheckMaxSlotsHit()
{
	return InventoryArray.Num() >= MaxInventorySlots;
}


bool UInventoryComponent::MakeNewSlot(int QuantityToAdd, FItemRowData* Row, const FDataTableRowHandle& Handle)
{
	bool AllAdded = false;


	//Make a slot with up to the max allowed quantity (if quantity to add does not exceed max).
	if (QuantityToAdd <= Row->MaxStackHeight)
	{

		FInventorySlot Stack;
		Stack.Quantity = QuantityToAdd;
		Stack.RowData = Row;
		Stack.Handle = Handle;

		InventoryArray.Add(Stack);

		if (CheckMaxSlotsHit())
		{
			AllSlotsFilled = true;
		}

		AllAdded = true;

		return AllAdded;
	}

	//If quantity to add exceeds max, make a slot with max value, subtract this from left to add, 
	//and then call this function again to go through the process of creating a slot with the right quantity in it next time.
	else
	{
		FInventorySlot Stack;
		Stack.Quantity = Row->MaxStackHeight;
		Stack.RowData = Row;
		Stack.Handle = Handle;

		InventoryArray.Add(Stack);

		if (CheckMaxSlotsHit())
		{
			AllSlotsFilled = true;
		}

		QuantityToAdd -= Row->MaxStackHeight;

		if (QuantityToAdd <= 0)
		{
			AllAdded = true;
			return AllAdded;
		}

		if (!AllSlotsFilled)
		{
			AllAdded = MakeNewSlot(QuantityToAdd, Row, Handle);
		}


		if (!AllAdded)
		{
			AllSlotsFilled = true;

			FString Message = "Unable to fit into inventory: ";
			Message.AppendInt(QuantityToAdd);
			GEngine->AddOnScreenDebugMessage(INDEX_NONE, 2.0f, FColor::Blue, Message);


			//TODO: Drop excess or emit delegate to do so? idk
		}

		return AllAdded;
	}

}



bool UInventoryComponent::AddItemToInventory(const FDataTableRowHandle& ItemHandle, int QuantityToAdd)
{

	FItemRowData* RowData = GetHandleData(ItemHandle);


	if (RowData == nullptr)
	{
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 2.0f, FColor::Green, TEXT("Row Null Ptr"));
		return false;
	}

	bool AllQuantityAdded = false;

	for (FInventorySlot& Slot : InventoryArray)
	{

		//Is there an existing slot storing same item?
		if (Slot.RowData->ItemID == RowData->ItemID)
		{
			//Is it full? Skip to next index if so.
			if (Slot.Quantity >= Slot.RowData->MaxStackHeight)
			{
				continue;
			}

			//Onwards assumes found a matching slot WITH space.

			//Finding the difference between the current stack height of the slot and the max stack height, and subtracting
			//this from amount left to allocate to the inventory. Figuring out how much quantity we should add to the stack found.

			int Difference = Slot.RowData->MaxStackHeight - Slot.Quantity;

			if (Difference >= QuantityToAdd)
			{
				Slot.Quantity += QuantityToAdd;

				AllQuantityAdded = true;

				//Fire delegate here to make UI update itself with quantity changes.

				return AllQuantityAdded;
			}

			else
			{
				//Quantity left to add was larger than space in found slot so set the slot to max and track how much we have left to add to yet another slot.
				QuantityToAdd -= Difference;
				Slot.Quantity = Slot.RowData->MaxStackHeight;

				if (!AllSlotsFilled)
				{
					AllQuantityAdded = MakeNewSlot(QuantityToAdd, RowData, ItemHandle);

					return AllQuantityAdded;
				}

			}

		}

		else
		{

			AllQuantityAdded = MakeNewSlot(QuantityToAdd, RowData, ItemHandle);

			return AllQuantityAdded;
		}
	}

	AllQuantityAdded = MakeNewSlot(QuantityToAdd, RowData, ItemHandle);

	return AllQuantityAdded;

}

//TODO: Upgrade with quanitity to drop

bool UInventoryComponent::RemoveItemFromInventory(const FDataTableRowHandle& ItemHandle, int index)
{
	FItemRowData* Row = GetHandleData(ItemHandle);

	if (Row == nullptr)
	{
		return false;
	}

	if (InventoryArray[index].RowData->ItemID == Row->ItemID)
	{
		InventoryArray[index].Quantity -= 1;

		if (InventoryArray[index].Quantity == 0)
		{

		}
	}

	return false;
}

// Output funcs

void UInventoryComponent::DebugPrintItemsStored()
{
	FString Message;

	for (const FInventorySlot& Slot : InventoryArray)
	{
		Message.Append(Slot.RowData->ItemID + " : ");
		Message.AppendInt(Slot.Quantity);
		Message.Append(", ");

		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 2.0f, FColor::Green, Message);
	}
}








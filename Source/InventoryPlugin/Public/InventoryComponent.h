// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ItemRowData.h"
#include "Engine/DataTable.h"
#include "InventoryComponent.generated.h"

class AItemActor;

// Delegates
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryConstructed);

// Structs

USTRUCT()
struct FInventorySlot 
{
	GENERATED_BODY()
public:
	/*UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(RowType= "ItemRowData"))*/
	FDataTableRowHandle Handle;

	FItemRowData* Data;
	
	int32 Quantity = 0;
}; 

USTRUCT(Blueprintable)
struct FSlotDisplayData 
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DisplayName;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ValueOfItem = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DescriptionText;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UTexture2D> Icon = nullptr;
}; 

// Inventory Component Class
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class INVENTORYPLUGIN_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()


public:	
	// Sets default values for this component's properties
	UInventoryComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// Key functionality

	bool CheckMaxSlotsHit();

	int FindLowestEmptyKey();

	const void FireInventoryChanged();
	
	bool MakeNewMapSlots(int QuantityToAdd, FItemRowData* Row, const FDataTableRowHandle& Handle);

	UFUNCTION(BlueprintCallable, BlueprintPure = true, Category = "Inventory")
	bool CheckKeyExists(int IntegerKey);

	UFUNCTION( BlueprintCallable, Category = "Inventory")
	bool AddItemToInventoryMap(const FDataTableRowHandle& ItemHandle, int QuantityToAdd);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveItemFromInventoryMap(int IntegerKey);
	
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveQuantityOfItem(int IntegerKey, int QuantityToRemove);

	/* Deprectaed - keeping for video purposes */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SortByTypeOld();
	
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SortByItemType();
	
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SortByValue();
	
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SortByStackSize();
	
	void RepopulateMap(TArray<FInventorySlot>& SortedArray);
	
	TObjectPtr<AItemActor> SpawnDroppedItem();

	float RandomiseDropDistance();
	
	// Debugger funcs
	UFUNCTION( BlueprintCallable, Category = "Inventory" )
	void DebugPrintMapElements(FColor colour);
	
	void DebugPrintAMessage(const FString& Message);

	// Getter & Helper functions

	FItemRowData* GetHandleData(const FDataTableRowHandle& Handle);
	
	UFUNCTION(BlueprintCallable, BlueprintPure = true, Category = "Inventory")
	int GetQuantityAtKey(int Key);
	
	UFUNCTION(BlueprintCallable, BlueprintPure = true, Category = "Inventory")
	FDataTableRowHandle GetHandleAtKey(int IntegerKey);
	
	UFUNCTION(BlueprintCallable, BlueprintPure = true, Category = "Inventory")
	float GetCurrentInventoryValue();

	UFUNCTION(BlueprintCallable, BlueprintPure = true, Category = "Inventory")
	int GetNumberOfInventorySlots();
	
	UFUNCTION(BlueprintCallable, BlueprintPure = true, Category = "Inventory")
	const FSlotDisplayData GetDataForUIDisplay(const FDataTableRowHandle& Handle);

	UFUNCTION(BlueprintCallable, BlueprintPure = true, Category = "Inventory")
	const int GetMaxSlots();
	

	// Delegates
	UPROPERTY(BlueprintAssignable, BlueprintCallable, Category = "Inventory")
	FOnInventoryChanged OnInventoryChanged;

	UPROPERTY(BlueprintAssignable, BlueprintCallable, Category = "Inventory")
	FOnInventoryConstructed OnInventoryConstructed;

private:
	// Containers
	TMap<int, FInventorySlot> InventoryMap {};
	
	// Variables
	
	UPROPERTY(EditAnywhere, Category = "Inventory Details")
	int MaxInventorySlots;

	bool AllSlotsFilled = false;
	
	int NumTypesStored = 0;

	/* Do not allow modification, keep to safe distance from potential overlap to avoid crash */
	float MinDropDistance = 200;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory Details")
	FText InventoryName;

	/* This is corrected in constructor if changed to be below Min */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxDropDistance = 250;
	
};

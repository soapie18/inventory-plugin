// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ItemRowData.h"
#include "Engine/DataTable.h"
#include "InventoryComponent.generated.h"


// Delegates
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryConstructed);

// Structs

USTRUCT(Blueprintable)
struct FInventorySlot 
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(RowType= "ItemRowData"))
	FDataTableRowHandle Handle;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Quantity = 0;

	int32 IndexInArray = -1;
}; 

USTRUCT(Blueprintable)
struct FSlotDisplayData 
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DisplayName;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ValueOfItem;
	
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

	const void FireInventoryChanged();
	
	bool MakeNewArraySlot(int QuantityToAdd, const FItemRowData* Row, const FDataTableRowHandle& Handle);

	UFUNCTION( BlueprintCallable, Category = "Inventory")
	bool AddItemToInventoryArray(const FDataTableRowHandle& ItemHandle, int QuantityToAdd);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveItemFromInventoryArray(int Index);
	
	void AlignKeyWithArrayIndex(int IntegerKey, int Index);
	
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void AlignMapWithArray();
	
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SetMapKeyToNull(int IntegerKey);

	/*UFUNCTION()
	void InstantiateDroppedObject(FName Row, UDataTable* Table);*/
	
	// Debugger funcs

	UFUNCTION( BlueprintCallable, Category = "Inventory" )
	void DebugPrintItemsStored();
	
	UFUNCTION( BlueprintCallable, Category = "Inventory" )
	void DebugPrintMapElements();
	
	void DebugPrintAMessage(const FString& Message);

	// Getter & Helper functions
	UFUNCTION(BlueprintCallable, BlueprintPure = true, Category = "Inventory")
	bool IsDisplayMapValueNull(int Index);
	
	
	FInventorySlot* GetArrayValueStoredAtKey(int IntegerKey);
	
	UFUNCTION(BlueprintCallable, BlueprintPure = true, Category = "Inventory")
	int GetQuantityAtKey(int Key);
	
	UFUNCTION(BlueprintCallable, BlueprintPure = true, Category = "Inventory")
	FDataTableRowHandle GetHandleAtKey(int IntegerKey);

	const FItemRowData* GetHandleData(const FDataTableRowHandle& Handle);
	
	UFUNCTION(BlueprintCallable, BlueprintPure = true, Category = "Inventory")
	float GetCurrentValue();

	UFUNCTION(BlueprintCallable, BlueprintPure = true, Category = "Inventory")
	int GetInventoryArrayLength();

	UFUNCTION(BlueprintCallable, BlueprintPure = true, Category = "Inventory")
	int GetTotalArrayItemsQuantity();
	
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
	TArray<FInventorySlot> InventoryArray {};
	
	TMap<int, FInventorySlot*> InventoryMap {};
	
	// Variables
	float NetInventoryValue;
	
	UPROPERTY(EditAnywhere, Category = "Inventory Details")
	int MaxInventorySlots;

	bool AllSlotsFilled = false;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory Details")
	FText InventoryName;
	
};

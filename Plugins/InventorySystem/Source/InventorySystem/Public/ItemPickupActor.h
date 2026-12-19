// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "Engine/DataTable.h"
#include "GameFramework/Actor.h"
#include "ItemPickupRowData.h"
#include "ItemPickupActor.generated.h"

class USlotbasedInventory;

UCLASS()
class INVENTORYSYSTEM_API AItemPickupActor : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AItemPickupActor();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(RowType= "ItemPickupRowData"), meta = (ShowOnlyInnerProperties), Category = "Item Details")
	FDataTableRowHandle ItemRowHandle;

	UPROPERTY(BlueprintReadOnly, Category = "Item Details")
	int MaxStackQuantity = 0;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Item Details")
	int CurrentStack = 0;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Item Details")
	bool bStackSizeOverridden = false;

	UPROPERTY(BlueprintReadWrite, VisibleAnywhere, Category = "Default")
	TObjectPtr<UStaticMeshComponent> StaticMesh = nullptr;
	
	UFUNCTION(BlueprintCallable, Category = "Item")
	void SetMeshFromHandle(FDataTableRowHandle Handle);
	
	void SetMeshFromData(FItemPickupRowData* Data);

	UPROPERTY(VisibleAnywhere, Category = "Default")
	TObjectPtr<UBoxComponent> Box = nullptr;
	
	UFUNCTION(BlueprintCallable, Category = "Item")
	void SetStackSize(int Quantity);
	
	UFUNCTION()
	void OnItemPickupOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

};

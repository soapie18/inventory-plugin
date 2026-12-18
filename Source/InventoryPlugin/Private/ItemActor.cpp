// Fill out your copyright notice in the Description page of Project Settings.

#include "ItemActor.h"

// Sets default values
AItemActor::AItemActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	
	StaticMesh = CreateDefaultSubobject<UStaticMeshComponent>(FName("StaticMesh"));
	
	RootComponent = StaticMesh;
	
	Box = CreateDefaultSubobject<UBoxComponent>(FName("BoxCollider"));

	Box->SetBoxExtent(FVector(64, 64, 64));
	Box->SetGenerateOverlapEvents(true);
	Box->SetupAttachment(RootComponent);

}

// Called when the game starts or when spawned
void AItemActor::BeginPlay()
{
	Super::BeginPlay();
	
	FItemRowData* RowData = ItemRowHandle.GetRow<FItemRowData>(TEXT("Item Lookup"));

	if (RowData != nullptr)
	{
		MaxStackQuantity = RowData->MaxStackHeight;

		CurrentStack = rand() % (MaxStackQuantity - 1 + 1) + 1;
	}
}
 
// Called every frame
void AItemActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AItemActor::SetMeshFromData(FDataTableRowHandle Handle)
{
	FItemRowData* Data = Handle.GetRow<FItemRowData>(TEXT("Retrieving Data from Handle"));
	if (Data)
	{
		StaticMesh->SetStaticMesh(Data->ItemMesh);
	}
}


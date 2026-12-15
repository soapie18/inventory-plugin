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

	UE_LOG(LogTemp, Warning, TEXT("Data Table %s"), *GetNameSafe(DT));

	if (DT)
	{
		FItemRowData* RowData = DT->FindRow<FItemRowData>(ItemRowHandle.RowName, TEXT("looking for data"));

		if (RowData)
		{
			StaticMesh->SetStaticMesh(RowData->ItemMesh);
		}
		else
		{
			GEngine->AddOnScreenDebugMessage(INDEX_NONE, 2.0f, FColor::Green, TEXT("row not found"));
		}
		
	}
	else
	{
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 2.0f, FColor::Green, TEXT("table not found"));
	}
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


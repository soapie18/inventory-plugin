// Fill out your copyright notice in the Description page of Project Settings.

#include "SlotbasedInventory.h"
#include "ItemPickupActor.h"

// Sets default values
AItemPickupActor::AItemPickupActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	
	
	
	StaticMesh = CreateDefaultSubobject<UStaticMeshComponent>(FName("StaticMesh"));
	
	RootComponent = StaticMesh;
	
	Box = CreateDefaultSubobject<UBoxComponent>(FName("BoxCollider"));

	Box->SetBoxExtent(FVector(64, 64, 64));
	Box->SetGenerateOverlapEvents(true);
	Box->SetupAttachment(RootComponent);
	Box->OnComponentBeginOverlap.AddDynamic(this, &AItemPickupActor::OnItemPickupOverlap);

}

// Called when the game starts or when spawned
void AItemPickupActor::BeginPlay()
{
	Super::BeginPlay();
	
	FItemPickupRowData* RowData = ItemRowHandle.GetRow<FItemPickupRowData>(TEXT("Item Lookup"));

	if (RowData && !bStackSizeOverridden)
	{
		MaxStackQuantity = RowData->MaxStackHeight;

		SetStackSize(rand() % (MaxStackQuantity - 1 + 1) + 1);
	}
	
	SetMeshFromData(RowData);
}

// Called every frame
void AItemPickupActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AItemPickupActor::SetMeshFromHandle(FDataTableRowHandle Handle)
{
	FItemPickupRowData* Data = Handle.GetRow<FItemPickupRowData>(TEXT("Retrieving Data from Handle"));
	
	if (Data)
	{
		StaticMesh->SetStaticMesh(Data->ItemMesh);
	}
}

void AItemPickupActor::SetMeshFromData(FItemPickupRowData* Data)
{
	if (Data)
	{
		StaticMesh->SetStaticMesh(Data->ItemMesh);
	}
}

void AItemPickupActor::SetStackSize(int Quantity)
{
	if (Quantity <= MaxStackQuantity)
	{
		CurrentStack = Quantity;
	}
	else
	{
		CurrentStack = 0;
	}
}

void AItemPickupActor::OnItemPickupOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	GEngine->AddOnScreenDebugMessage(INDEX_NONE, 1.0f, FColor::Magenta, TEXT("An item has been overlapped"));
	
	auto InvComp = OtherActor->GetComponentByClass<USlotbasedInventory>();
	
	if (InvComp)
	{
		if (InvComp->AddItemToInventoryMap(ItemRowHandle, CurrentStack))
		{
			this->Destroy();
		}
	}
	else
	{
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 1.0f, FColor::Magenta, TEXT("The overlapping actor did not have an inventory component"));
	}
}


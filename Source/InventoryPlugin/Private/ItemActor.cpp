// Fill out your copyright notice in the Description page of Project Settings.
#include "InventoryComponent.h"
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
	Box->OnComponentBeginOverlap.AddDynamic(this, &AItemActor::OnItemPickupOverlap);
	
	UE_LOG(LogTemp, Warning, TEXT("The current stack on the item is: %d"), CurrentStack);
}


// Called when the game starts or when spawned
void AItemActor::BeginPlay()
{
	Super::BeginPlay();
	
	FItemRowData* RowData = ItemRowHandle.GetRow<FItemRowData>(TEXT("Item Lookup"));

	if (RowData && !bStackSizeOverridden)
	{
		MaxStackQuantity = RowData->MaxStackHeight;

		SetStackSize(rand() % (MaxStackQuantity - 1 + 1) + 1);
		
		SetMeshFromData(RowData);
	}
	
	UE_LOG(LogTemp, Warning, TEXT("The current stack on the item is: %d"), CurrentStack);
}
 
// Called every frame
void AItemActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AItemActor::SetMeshFromHandle(FDataTableRowHandle Handle)
{
	FItemRowData* Data = Handle.GetRow<FItemRowData>(TEXT("Retrieving Data from Handle"));
	
	if (Data)
	{
		StaticMesh->SetStaticMesh(Data->ItemMesh);
	}
}

void AItemActor::SetMeshFromData(FItemRowData* Data)
{
	if (Data)
	{
		StaticMesh->SetStaticMesh(Data->ItemMesh);
	}
}

void AItemActor::SetStackSize(int Quantity)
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

void AItemActor::OnItemPickupOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	GEngine->AddOnScreenDebugMessage(INDEX_NONE, 1.0f, FColor::Magenta, TEXT("An item has been overlapped"));
	
	auto InvComp = OtherActor->GetComponentByClass<UInventoryComponent>();
	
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


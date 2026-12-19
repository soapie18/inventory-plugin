// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EItemCategory.h"
#include "ItemRowData.generated.h"

USTRUCT(BlueprintType, Blueprintable)
struct FItemRowData : public FTableRowBase
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString ItemID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText ItemDisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText ItemDescriptionText;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ItemValue = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int MaxStackHeight = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UTexture2D> ItemIcon = nullptr;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UStaticMesh> ItemMesh = nullptr;

	
};
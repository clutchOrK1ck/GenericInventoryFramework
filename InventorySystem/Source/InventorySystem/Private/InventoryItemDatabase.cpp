// Fill out your copyright notice in the Description page of Project Settings.

#include "InventoryItemDatabase.h"
#include "InventoryComponent.h"

#include "Algo/AllOf.h"
#include "Engine/AssetManager.h"

void UInventoryItemDatabase::LoadInventoryItemAssets()
{
	// if already in process of loading the assets, wait to finish
	if (bLoadingInventoryItemAssets)
	{
		return;
	}
	
	UE_LOG(LogTemp, Display, TEXT("Start discovering existing inventory item assets"));
	
	UAssetManager& AssetManager = UAssetManager::Get();
	
	TArray<FPrimaryAssetId> InventoryItemAssetIds;
	AssetManager.GetPrimaryAssetIdList(UInventoryItemBase::PrimaryAssetType, InventoryItemAssetIds);
	
	UE_LOG(LogTemp, Display, TEXT("Discovered %d inventory item assets"), InventoryItemAssetIds.Num());
	
	if (InventoryItemAssetIds.IsEmpty())
	{
		return;
	}
	
	UE_LOG(LogTemp, Display, TEXT("Loading inventory item assets..."));
	AssetManager.LoadPrimaryAssets(InventoryItemAssetIds, 
		TArray<FName>(), 
		FStreamableDelegate::CreateUObject(this, &UInventoryItemDatabase::OnFinishedLoadingInventoryItemAssets));
	
	bLoadingInventoryItemAssets = true;
}

void UInventoryItemDatabase::OnFinishedLoadingInventoryItemAssets()
{
	UE_LOG(LogTemp, Display, TEXT("Finished loading inventory item assets"));
	UE_LOG(LogTemp, Display, TEXT("Start registering inventory item classes..."));
	
	UAssetManager& AssetManager = UAssetManager::Get();
	
	TArray<FPrimaryAssetId> InventoryItemAssetIds;
	AssetManager.GetPrimaryAssetIdList(UInventoryItemBase::PrimaryAssetType, InventoryItemAssetIds);
	
	int32 NumRegistered = 0;
	
	for (const FPrimaryAssetId& AssetId : InventoryItemAssetIds)
	{
		TSubclassOf<UInventoryItemBase> InventoryItemClass = AssetManager.GetPrimaryAssetObjectClass<UInventoryItemBase>(AssetId);
		RegisterItemClass(InventoryItemClass);
		NumRegistered++;
	}
	
	UE_LOG(LogTemp, Display, TEXT("Successfully registered %d inventory classes"), NumRegistered);
	
	bLoadingInventoryItemAssets = false;
	bHasLoadedInventoryItemAssets = true;
	
	OnFinishedLoadingItemAssets.Broadcast();
}

bool UInventoryItemDatabase::IsValidItemIdentifier(const FName& Name)
{
	if (Name.IsNone())
	{
		return false;
	}

	const auto PredicateIsValidIdentifierChar = [](const TCHAR Character)
	{
		return FChar::IsAlnum(Character) || Character == '_';
	};

	FString StringId = Name.ToString();
	if (StringId.IsEmpty() ||
		!(FChar::IsAlpha(StringId[0]) || StringId[0] == '_'))
	{
		return false;
	}

	return Algo::AllOf(StringId, PredicateIsValidIdentifierChar);
}

void UInventoryItemDatabase::UnloadInventoryItemAssets()
{
	UAssetManager::Get().UnloadPrimaryAssetsWithType(UInventoryItemBase::PrimaryAssetType);
}

bool UInventoryItemDatabase::RegisterItemClass(const TSubclassOf<UInventoryItemBase>& Cls)
{
	const auto ItemCDO = Cls.GetDefaultObject();
	
	if (!IsValidItemIdentifier(ItemCDO->GetClassId()))
	{
		UE_LOG(LogTemp, Warning, TEXT("Found an invalid item class identifier while registering item class")); // TODO this is merely to avoid crash but this needs to be investigated
		return false;
	}

	if (IsValidItemIdentifier(ItemCDO->GetClassId()))
	{
		if (!ItemClasses.Contains(ItemCDO->GetClassId()))
		{
			ItemClasses.Add(ItemCDO->GetClassId(), Cls);
			return true;
		}
	}

	return false;
}

const TSubclassOf<UInventoryItemBase>* UInventoryItemDatabase::FindItemClass(const FName& ClassId) const
{
	return ItemClasses.Find(ClassId);
}

TSubclassOf<UInventoryItemBase> UInventoryItemDatabase::FindItemClass(const FName& ClassId, bool& Found) const
{
	if (const auto Cls = FindItemClass(ClassId))
	{
		Found = true;
		return *Cls;
	}
	
	Found = false;
	return nullptr;
}

UInventoryItemBase* UInventoryItemDatabase::GetOrCreateStaticTemplate(const TSubclassOf<UInventoryItemBase>& ItemClass)
{
	if (IsKnownItemClass(ItemClass.GetDefaultObject()->GetClassId()))
	{
		if (UInventoryItemBase* const * StaticInstance = StaticInstances.FindByPredicate([&ItemClass](const UInventoryItemBase* Instance)
		{
			return Instance->GetClass() == ItemClass.Get();
		}))
		{
			return *StaticInstance;
		}
		
		UInventoryItemBase* StaticInstance = NewObject<UInventoryItemBase>(this, ItemClass);
		StaticInstances.Add(StaticInstance);
		return StaticInstance;
	}

	return nullptr;
}

void UInventoryItemDatabase::Initialize(FSubsystemCollectionBase& Collection)
{
	LoadInventoryItemAssets();
	Super::Initialize(Collection);
}

void UInventoryItemDatabase::Deinitialize()
{
	Super::Deinitialize();
	UnloadInventoryItemAssets();
}

TArray<FName> UInventoryItemDatabase::GetKnownClassIds() const
{
	TArray<FName> ItemClassIds;
	ItemClasses.GetKeys(ItemClassIds);
	return ItemClassIds;
}

void UInventoryItemDatabase::GetItemClasses(TArray<TSubclassOf<UInventoryItemBase>>& Classes,
	const TSubclassOf<UInventoryItemBase> SuperClass,
	const FItemClassFilter Filter) const
{
	TArray<TSubclassOf<UInventoryItemBase>> Result;
	ItemClasses.GenerateValueArray(Result);
	
	// filter for the superclass if set
	if (IsValid(SuperClass.Get()))
	{
		Result = Result.FilterByPredicate([&SuperClass](const TSubclassOf<UInventoryItemBase>& Cls)
		{
			return Cls->IsChildOf(SuperClass);
		});
	}
	
	// apply user-defined filter if set
	if (Filter.IsBound())
	{
		Result = Result.FilterByPredicate([&Filter](const TSubclassOf<UInventoryItemBase>& Cls)
		{
			bool FilterResult;
			Filter.Execute(Cls.GetDefaultObject(), FilterResult);
			return FilterResult;
		});
	}
	
	Classes.Append(Result);
}

void UInventoryItemDatabase::GetItemClassesWithFilterObject(TArray<TSubclassOf<UInventoryItemBase>>& Classes,
	const UItemFilter* Filter) const
{
	if (Filter == nullptr)
	{
		return;
	}
	
	TArray<TSubclassOf<UInventoryItemBase>> AllClasses;
	ItemClasses.GenerateValueArray(AllClasses);
	
	Classes = AllClasses.FilterByPredicate([Filter](const TSubclassOf<UInventoryItemBase>& ItemClass)
	{
		return Filter->Filter(ItemClass.GetDefaultObject());
	});
}

const UInventoryItemBase* UInventoryItemDatabase::GetItemTemplate(const TSubclassOf<UInventoryItemBase> ItemClass)
{
	return GetOrCreateStaticTemplate(ItemClass);
}


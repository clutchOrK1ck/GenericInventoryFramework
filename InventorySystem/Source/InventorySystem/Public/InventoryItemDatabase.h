// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "InventoryItemBase.h"
#include "InventoryComponent.h"
#include "Subsystems/WorldSubsystem.h"
#include "InventoryItemDatabase.generated.h"


UCLASS(Blueprintable)
class UItemFilter : public UObject
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintImplementableEvent)
	bool Filter(const UInventoryItemBase* Item) const;
};

/**
 * the item definitions subsystem is an orchestrator of item classes
 */
UCLASS()
class INVENTORYSYSTEM_API UInventoryItemDatabase : public UWorldSubsystem
{
	GENERATED_BODY()
	
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFinishedLoadingItemAssets);

	/**
	 * known item classes, aka item definitions
	 */
	UPROPERTY()
	TMap<FName, TSubclassOf<UInventoryItemBase>> ItemClasses;

	/**
	 * an array of instances for static item classes
	 */
	UPROPERTY()
	TArray<UInventoryItemBase*> StaticInstances;
	
	// whether this database is currently loading the inventory item assets
	bool bLoadingInventoryItemAssets = false;
	
	// whether we finished loading inventory item assets
	bool bHasLoadedInventoryItemAssets = false;
	
	static bool IsValidItemIdentifier(const FName& Name);
	
protected:
	void UnloadInventoryItemAssets();
	void LoadInventoryItemAssets();
	void OnFinishedLoadingInventoryItemAssets();
	bool RegisterItemClass(const TSubclassOf<UInventoryItemBase>& Cls);
	
public:
	
	UPROPERTY(BlueprintAssignable)
	FOnFinishedLoadingItemAssets OnFinishedLoadingItemAssets;
	
	const TSubclassOf<UInventoryItemBase>* FindItemClass(const FName& ClassId) const;
	
	UFUNCTION(BlueprintPure)
	TSubclassOf<UInventoryItemBase> FindItemClass(const FName& ClassId, bool& Found) const;
	
	bool IsKnownItemClass(const FName& ClassId) const
	{
		return FindItemClass(ClassId) != nullptr;
	}
	
	bool IsKnownItemClass(const TSubclassOf<UInventoryItemBase>& Cls) const
	{
		return IsKnownItemClass(Cls.GetDefaultObject()->GetClassId());
	}

	/**
	 * returns a static item template for the given class or nullptr if item class is not of static type
	 * @param ItemClass 
	 * @return 
	 */
	UInventoryItemBase* GetOrCreateStaticTemplate(const TSubclassOf<UInventoryItemBase>& ItemClass);
	
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
	UFUNCTION(BlueprintCallable)
	TArray<FName> GetKnownClassIds() const;
	
	UFUNCTION(BlueprintPure)
	bool HasFinishedLoadingItemAssets() const
	{
		return bHasLoadedInventoryItemAssets;
	}

	DECLARE_DYNAMIC_DELEGATE_TwoParams(FItemClassFilter, const UInventoryItemBase*, Item, bool&, Result);
	
	/**
	 * returns existing item classes, optionally restricted to a parent class
	 * @param Classes 
	 * @param SuperClass if set, only children of the superclass will be considered.
	 * @param Filter a filter to apply. A filter is a function that accepts a UInventoryItemBase object and returns true if the object passes the filter
	 */
	UFUNCTION(BlueprintPure, Category = "InventoryItems|Query", meta=(AdvancedDisplay=Filter))
	void GetItemClasses(TArray<TSubclassOf<UInventoryItemBase>>& Classes, 
		const TSubclassOf<UInventoryItemBase> SuperClass,
		const FItemClassFilter Filter) const;

	/**
	 * get classes passing the filter
	 * @param Classes 
	 * @param Filter a filter object that provides the filtering logic
	 */
	UFUNCTION(BlueprintPure, Category = "InventoryItems|Query", meta=(HidePinAssetPicker=Filter))
	void GetItemClassesWithFilterObject(TArray<TSubclassOf<UInventoryItemBase>>& Classes,
		const UItemFilter* Filter) const;

	/**
	 * returns an item template for the given item class
	 * @param ItemClass 
	 * @return 
	 */
	UFUNCTION(BlueprintPure, Category = "InventoryItems|Query", meta=(DeterminesOutputType=ItemClass))
	const UInventoryItemBase* GetItemTemplate(const TSubclassOf<UInventoryItemBase> ItemClass);
};

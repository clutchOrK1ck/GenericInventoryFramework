// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DynamicProperties.h"
#include "SpatialLayoutFactory.h"
#include "Templates/SubclassOf.h"
#include "UObject/Interface.h"
#include "ItemDrop.generated.h"

class AActor;
class UInventoryComponent;
struct FInventoryItemHandle;

/**
 * A component or Actor implementing this interface defines what happens to a drop actor spawned when an item is dropped.
 *
 * Set the inventory's drop implementation to ItemDropperInterface and implement Drop on
 * either object. The component takes precedence when both implement this interface.
 */
UINTERFACE(BlueprintType)
class UItemDropper : public UInterface
{
	GENERATED_BODY()
};

class IItemDropper
{
	GENERATED_BODY()

public:
	/**
	 * Runs on the server after the inventory spawns the actor.
	 * Use this event to position the actor relative to the inventory owner or give it an impulse.
	 *
	 * @param DropActor The spawned actor representing the dropped item or stack.
	 */
	UFUNCTION(BlueprintImplementableEvent)
	void Drop(AActor* DropActor);
};

/**
 * Reusable Blueprint implementation of the gameplay logic for placing dropped actors.
 *
 * Create a Blueprint subclass, implement Drop, and assign the subclass to DropImplClass
 * on an inventory using the DropImpl mode. Each inventory creates its own instance
 * on the first drop and reuses it for subsequent drops.
 */
UCLASS(Blueprintable)
class UItemDropImpl : public UObject
{
	GENERATED_BODY()

public:
	/** Returns the world of the owning inventory so the implementation can perform world queries. */
	virtual UWorld* GetWorld() const override;

	/**
	 * Runs on the server after the inventory spawns the actor.
	 * Use the source inventory to choose how and where to place the actor.
	 *
	 * @param DropActor The spawned actor representing the dropped item or stack.
	 * @param Inventory The inventory that initiated the drop.
	 */
	UFUNCTION(BlueprintImplementableEvent, meta=(ForceAsFunction))
	void Drop(AActor* DropActor, UInventoryComponent* Inventory);
};

UENUM()
enum class EItemDropImplementation : uint8
{
	ItemDropperInterface UMETA(ToolTip = "Dropping will be performed by an object implementing the 'ItemDropper' interface. This interface can be implemented by the inventory itself (has priority) or by the actor owning the inventory"),
	DropImpl UMETA(ToolTip = "Supply an item drop implementation class")
};

/**
 * Must be implemented by inventory item classes (UInventoryItemBase) that can be dropped into world as an actor
 */
UINTERFACE()
class UDroppableInventoryItem : public UInterface
{
	GENERATED_BODY()
};

class IDroppableInventoryItem
{
	GENERATED_BODY()

public:
	/**
	 * Returns the actor class to spawn when the item is dropped.
	 * @param SourceItem The source stack. Use this handle to read instance data during the call.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	TSubclassOf<AActor> GetDropActorClass(const FInventoryItemHandle& SourceItem) const;

	/**
	 * Configures the spawned actor on the server before the inventory reduces the source stack.
	 * @param WorldInstance The spawned actor that represents the item.
	 * @param SourceItem The source stack. Use this handle to read instance data during the call.
	 * @param NumDropped The quantity represented by the actor.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, meta=(
		ToolTip = "Lets the inventory item configure an instance of AActor that represents it. Here you can for example transfer item properties to AActor properties"))
	void OnDropped(AActor* WorldInstance, const FInventoryItemHandle& SourceItem, int32 NumDropped) const;
};

/** State needed to recreate a stack from its item template. */
USTRUCT()
struct FDroppedItemSnapshot
{
	GENERATED_BODY()

	UPROPERTY()
	FName ItemClassId;

	/** Number of units represented by this snapshot. */
	UPROPERTY()
	int32 Quantity = 0;

	UPROPERTY()
	FDynamicAttributes DynamicAttributes;

	/** Layout properties for the item's internal storage. */
	UPROPERTY()
	FInstancedStruct SpatialProperties;
};

/** A stack stored in a dropped container, with its placement inside the immediate parent. */
USTRUCT()
struct FContainedItemSnapshot
{
	GENERATED_BODY()

	UPROPERTY()
	FDroppedItemSnapshot Item;

	/**
	 * INDEX_NONE means the item is stored directly in the dropped root.
	 * Otherwise, this is the index of its parent container in ContainedItems.
	 * The parent must appear before this entry.
	 */
	UPROPERTY()
	int32 ParentIndex = INDEX_NONE;

	/** Position inside the parent container's storage. */
	UPROPERTY()
	FSpatialLocation Location;
};

/** Holds the dropped stack and a flat list of all items stored inside it, including nested items. */
UCLASS()
class INVENTORYSYSTEM_API UDroppedInventoryItem : public UActorComponent
{
	GENERATED_BODY()

public:
	/**
	 * Stores the dropped stack and its contained items.
	 * Supply contained items in parent-first order, with ParentIndex referring to this array.
	 * Use an empty array when the dropped stack has no contents.
	 */
	void SetSnapshot(const FDroppedItemSnapshot& InRootItem, const TArray<FContainedItemSnapshot>& InContainedItems)
	{
		RootItem = InRootItem;
		ContainedItems = InContainedItems;
	}

	const FDroppedItemSnapshot& GetRootItem() const
	{
		return RootItem;
	}

	/** Returns all contained items in parent-first order. The dropped stack is available through GetRootItem. */
	const TArray<FContainedItemSnapshot>& GetContainedItems() const
	{
		return ContainedItems;
	}

private:
	UPROPERTY()
	FDroppedItemSnapshot RootItem;

	UPROPERTY()
	TArray<FContainedItemSnapshot> ContainedItems;
};

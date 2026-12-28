// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "StructUtils/InstancedStruct.h"
#include "UObject/Object.h"
#include "DynamicProperties.generated.h"

#define DYNAMIC_ATTRIBUTE_GETTER(Class, ValueType, AttributeName, BaseValue) \
	ValueType Class::Get##AttributeName(const FInventoryItemHandle& Target) const \
	{ \
		const FInventoryItem* Item = Target.GetPtr(); \
		if (!Item) \
		{ \
			UE_LOG(LogTemp, Error, TEXT("Attempted to get a dynamic attribute from a stale item handle")); \
			return BaseValue; \
		} \
		const FDynamicAttributes& Attrs = Item->GetDynamicAttributes(); \
		ValueType Value; \
		if (Attrs.Get<ValueType>(FName(#AttributeName), Value)) \
		{ \
			return Value; \
		} \
		return BaseValue; \
	}

#define DYNAMIC_ATTRIBUTE_SETTER(Class, ValueType, AttributeName) \
	void Class::Set##AttributeName(const FInventoryItemHandle& Target, const ValueType& Value) \
	{ \
		const FInventoryItem* Item = Target.GetPtr(); \
		if (!Item) \
		{ \
			UE_LOG(LogTemp, Error, TEXT("Attempted to set a dynamic attribute on a stale item handle")); \
			return; \
		} \
		Target.Inventory->GetMutableAttributes(*Item).Set<ValueType>(FName(#AttributeName), Value); \
	}

#define PRIMITIVE_DYNAMIC_ATTRIBUTE_GETTER(Class, ValueType, AttributeName, AttributeGetter, BaseValue) \
	ValueType Class::Get##AttributeName(const FInventoryItemHandle& Target) const \
	{ \
		const FInventoryItem* Item = Target.GetPtr(); \
		if (!Item) \
		{ \
			UE_LOG(LogTemp, Error, TEXT("Attempted to get a dynamic attribute from a stale item handle")); \
			return BaseValue; \
		} \
		const FDynamicAttributes& Attrs = Item->GetDynamicAttributes(); \
		ValueType Value; \
		if (Attrs.AttributeGetter(FName(#AttributeName), Value)) \
		{ \
			return Value; \
		} \
		return BaseValue; \
	}

#define PRIMITIVE_DYNAMIC_ATTRIBUTE_SETTER(Class, ValueType, AttributeName, AttributeSetter) \
	void Class::Set##AttributeName(const FInventoryItemHandle& Target, const ValueType& Value) \
	{ \
		const FInventoryItem* Item = Target.GetPtr(); \
		if (!Item) \
		{ \
			UE_LOG(LogTemp, Error, TEXT("Attempted to set a dynamic attribute on a stale item handle")); \
			return; \
		} \
		Target.Inventory->GetMutableAttributes(*Item).AttributeSetter(FName(#AttributeName), Value); \
	}

#define IMPLEMENT_DYNAMIC_ATTRIBUTE_FLOAT(Class, AttributeName, BaseValue) \
	PRIMITIVE_DYNAMIC_ATTRIBUTE_GETTER(Class, float, AttributeName, GetFloat, BaseValue) \
	PRIMITIVE_DYNAMIC_ATTRIBUTE_SETTER(Class, float, AttributeName, SetFloat)

#define IMPLEMENT_DYNAMIC_ATTRIBUTE_INT(Class, AttributeName, BaseValue) \
	PRIMITIVE_DYNAMIC_ATTRIBUTE_GETTER(Class, int32, AttributeName, GetInt, BaseValue) \
	PRIMITIVE_DYNAMIC_ATTRIBUTE_SETTER(Class, int32, AttributeName, SetInt)

#define IMPLEMENT_DYNAMIC_ATTRIBUTE_BOOL(Class, AttributeName, BaseValue) \
	PRIMITIVE_DYNAMIC_ATTRIBUTE_GETTER(Class, bool, AttributeName, GetBool, BaseValue) \
	PRIMITIVE_DYNAMIC_ATTRIBUTE_SETTER(Class, bool, AttributeName, SetBool)

#define IMPLEMENT_DYNAMIC_ATTRIBUTE_DOUBLE(Class, AttributeName, BaseValue) \
	PRIMITIVE_DYNAMIC_ATTRIBUTE_GETTER(Class, double, AttributeName, GetDouble, BaseValue) \
	PRIMITIVE_DYNAMIC_ATTRIBUTE_SETTER(Class, double, AttributeName, SetDouble)

#define IMPLEMENT_DYNAMIC_ATTRIBUTE_STRING(Class, AttributeName, BaseValue) \
	PRIMITIVE_DYNAMIC_ATTRIBUTE_GETTER(Class, FString, AttributeName, GetString, BaseValue) \
	PRIMITIVE_DYNAMIC_ATTRIBUTE_SETTER(Class, FString, AttributeName, SetString)

#define IMPLEMENT_DYNAMIC_ATTRIBUTE_TEXT(Class, AttributeName, BaseValue) \
	PRIMITIVE_DYNAMIC_ATTRIBUTE_GETTER(Class, FText, AttributeName, GetText, BaseValue) \
	PRIMITIVE_DYNAMIC_ATTRIBUTE_SETTER(Class, FText, AttributeName, SetText)

#define IMPLEMENT_DYNAMIC_ATTRIBUTE_NAME(Class, AttributeName, BaseValue) \
	PRIMITIVE_DYNAMIC_ATTRIBUTE_GETTER(Class, FName, AttributeName, GetName, BaseValue) \
	PRIMITIVE_DYNAMIC_ATTRIBUTE_SETTER(Class, FName, AttributeName, SetName)

#define IMPLEMENT_DYNAMIC_ATTRIBUTE(Class, Value, AttributeName, BaseValue) \
	DYNAMIC_ATTRIBUTE_GETTER(Class, Value, AttributeName, BaseValue) \
	DYNAMIC_ATTRIBUTE_SETTER(Class, Value, AttributeName)

// ---

#define MAKE_PRIMITIVE_ATTRIBUTE_ACCESSOR(Name, WrapperType, ValueType) \
	bool Get##Name(const FName& AttributeName, ValueType& OutValue) const { \
		return GetPrimitive<WrapperType, ValueType>(AttributeName, OutValue); \
	} \
	void Set##Name(const FName& AttributeName, const ValueType& Value) { \
		SetPrimitive<WrapperType, ValueType>(AttributeName, Value); \
	} \


//~ BEGIN primitive value struct-wrappers. we need them to make possible saving primitive types inside FInstancedStruct

USTRUCT()
struct FAttributeValueFloat
{
	GENERATED_BODY()
	
	UPROPERTY()
	float InnerValue;
};

USTRUCT()
struct FAttributeValueDouble
{
	GENERATED_BODY()
	
	UPROPERTY()
	double InnerValue;
};

USTRUCT()
struct FAttributeValueInt
{
	GENERATED_BODY()
	
	UPROPERTY()
	int32 InnerValue;
};

USTRUCT()
struct FAttributeValueBool
{
	GENERATED_BODY()
	
	UPROPERTY()
	bool InnerValue;
};

USTRUCT()
struct FAttributeValueString
{
	GENERATED_BODY()
	
	UPROPERTY()
	FString InnerValue;
};

USTRUCT()
struct FAttributeValueText
{
	GENERATED_BODY()
	
	UPROPERTY()
	FText InnerValue;
};

USTRUCT()
struct FAttributeValueName
{
	GENERATED_BODY()
	
	UPROPERTY()
	FName InnerValue;
};

//~ END primitive value wrappers

USTRUCT()
struct FDynamicAttribute
{
	GENERATED_BODY()
	
	UPROPERTY()
	FName AttributeName;
	
	UPROPERTY()
	FInstancedStruct AttributeValue;

	FDynamicAttribute() : AttributeName(NAME_None), AttributeValue(FInstancedStruct()) {}
	
	FDynamicAttribute(const FName& AttrName, const FInstancedStruct& AttrValue) : AttributeName(AttrName),
		AttributeValue(AttrValue)
	{
	}
	
	template<typename T>
	bool IsValueOfType() const
	{
		if (AttributeValue.GetPtr<T>())
		{
			return true;
		}
		return false;
	}
	
	template<typename T>
	T GetValue() const
	{
		return AttributeValue.Get<T>();
	}
};

USTRUCT()
struct FDynamicAttributes
{
	GENERATED_BODY()
	
	FDynamicAttribute* FindAttribute(const FName& AttributeName)
	{
		return DynamicAttributes.FindByPredicate([&AttributeName](const FDynamicAttribute& Attr)
		{
			return Attr.AttributeName == AttributeName;
		});
	}
	
	const FDynamicAttribute* FindAttribute(const FName& AttributeName) const
	{
		return DynamicAttributes.FindByPredicate([&AttributeName](const FDynamicAttribute& Attr)
		{
			return Attr.AttributeName == AttributeName;
		});
	}
	
	bool HasAttribute(const FName& AttributeName) const
	{
		return FindAttribute(AttributeName) != nullptr;
	}

	// Returns false for a missing attribute or an incompatible stored value.
	template<typename T>
	bool Get(const FName& AttributeName, T& OutValue) const
	{
		const FDynamicAttribute* Attribute = FindAttribute(AttributeName);
		const T* Value = Attribute ? Attribute->AttributeValue.GetPtr<T>() : nullptr;

		if (!Value)
		{
			return false;
		}

		OutValue = *Value;
		return true;
	}
	
	template<typename T>
	void Set(const FName& AttributeName, const T& Value)
	{
		if (FDynamicAttribute* Existing = FindAttribute(AttributeName))
		{
			Existing->AttributeValue = FInstancedStruct::Make(Value);
		} else
		{
			DynamicAttributes.Add(FDynamicAttribute(AttributeName, FInstancedStruct::Make(Value)));
		}
	}
	
	// a helper to retrieve specifically the primitive types (see above)
	template<typename WrapperType, typename ValueType>
	bool GetPrimitive(const FName& AttributeName, ValueType& OutValue) const
	{
		WrapperType Wrapper;
		if (!Get(AttributeName, Wrapper))
		{
			return false;
		}
		
		OutValue = Wrapper.InnerValue;
		return true;
	}
	
	template<typename WrapperType, typename ValueType>
	void SetPrimitive(const FName& AttributeName, const ValueType& Value)
	{
		WrapperType Wrapper(Value);
		Set(AttributeName, Wrapper);
	}
	
	MAKE_PRIMITIVE_ATTRIBUTE_ACCESSOR(Float, FAttributeValueFloat, float)
	MAKE_PRIMITIVE_ATTRIBUTE_ACCESSOR(Int, FAttributeValueInt, int32)
	MAKE_PRIMITIVE_ATTRIBUTE_ACCESSOR(Bool, FAttributeValueBool, bool)
	MAKE_PRIMITIVE_ATTRIBUTE_ACCESSOR(Double, FAttributeValueDouble, double)
	MAKE_PRIMITIVE_ATTRIBUTE_ACCESSOR(String, FAttributeValueString, FString)
	MAKE_PRIMITIVE_ATTRIBUTE_ACCESSOR(Text, FAttributeValueText, FText)
	MAKE_PRIMITIVE_ATTRIBUTE_ACCESSOR(Name, FAttributeValueName, FName)
	
private:
	UPROPERTY()
	TArray<FDynamicAttribute> DynamicAttributes;
};

/**
 * 
 */
UCLASS()
class INVENTORYSYSTEM_API UDynamicProperties : public UObject
{
	GENERATED_BODY()
	
};

#pragma once

#include "CoreMinimal.h"
#include "ItemThumbnailRenderer.h"
#include "Modules/ModuleManager.h"

class FInventorySystemEdModule : public IModuleInterface
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;
    
    static INVENTORYSYSTEMED_API void AddRendererMixin(const TSubclassOf<UItemThumbnailRendererMixin>& MixinClass);
    static void RemoveRendererMixin(const TSubclassOf<UItemThumbnailRendererMixin>& MixinClass);
};

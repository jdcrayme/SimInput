// Fill out your copyright notice in the Description page of Project Settings.

#include "CustomInputSubsystem.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "InputMappingContext.h"
#include "PlayerMappableKeySettings.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/GameModeBase.h"

void UCustomInputSubsystem::GetPlayerMappableActionMappingsAndCategories(TArray<FPlayerKeyMapping>& OutActionKeyMappings)
{
    // Clear output arrays to ensure no stale data
    OutActionKeyMappings.Reset();

    // Get all input mapping contexts
    TArray<UInputMappingContext*> InputMappingContexts;
    TArray<FString> ModuleNames; // You can ignore this if not needed for this function
    GetAllIMCAssets(InputMappingContexts, ModuleNames);

    // Iterate over each input mapping context
    for (UInputMappingContext* IMC : InputMappingContexts)
    {
        if (!IMC)
            continue;

        // Check if any action mapping in the IMC is player-mappable
        bool bIsPlayerMappable = false;
        const TArray<FEnhancedActionKeyMapping>& Mappings = IMC->GetMappings();
        for (const FEnhancedActionKeyMapping& Mapping : Mappings)
        {
            auto settings = Mapping.GetPlayerMappableKeySettings();
            if (settings != nullptr) // Check if this specific mapping is player-mappable
            {
                auto rowMappings = UserSettings->FindMappingsInRow(Mapping.GetMappingName());
                for (const auto& rowMapping : rowMappings)
                    OutActionKeyMappings.AddUnique(rowMapping);
            }
        }
    }
}

void UCustomInputSubsystem::RegisterUserSettings()
{
    // Get the arrays of IMC assets and their module names
    TArray<UInputMappingContext*> IMCAssets;
    TArray<FString> ModuleNames;
    GetAllIMCAssets(IMCAssets, ModuleNames);

    // Ensure we have valid data
    if (IMCAssets.Num() == 0 || ModuleNames.Num() == 0 || IMCAssets.Num() != ModuleNames.Num())
    {
        UE_LOG(LogTemp, Warning, TEXT("No IMC assets found or arrays mismatch."));
        return;
    }

    // Get the Enhanced Input User Settings (assuming it's tied to the local player)
    //UEnhancedInputUserSettings* UserSettings = GetEnhancedInputUserSettings();
    if (!UserSettings)
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to get Enhanced Input User Settings."));
        return;
    }

    // Iterate over the IMC assets and register each one
    for (int32 Index = 0; Index < IMCAssets.Num(); ++Index)
    {
        UInputMappingContext* IMC = IMCAssets[Index];
        if (!IMC)
        {
            UE_LOG(LogTemp, Warning, TEXT("Null IMC at index %d."), Index);
            continue;
        }

        // Check if the mapping context is already registered
        bool bIsRegistered = UserSettings->IsMappingContextRegistered(IMC);
        if (bIsRegistered)
        {
            UE_LOG(LogTemp, Log, TEXT("IMC %s is already registered (Module: %s)."), *IMC->GetName(), *ModuleNames[Index]);
            continue; // Skip if already registered
        }

        // Register the mapping context
        UserSettings->RegisterInputMappingContext(IMC);

        UE_LOG(LogTemp, Log, TEXT("Registered IMC %s (Module: %s)."), *IMC->GetName(), *ModuleNames[Index]);
    }
}

void UCustomInputSubsystem::GetAllIMCAssets(TArray<UInputMappingContext*>& OutIMCs, TArray<FString>& OutModuleNames)
{
    // Get the Asset Registry
    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
    IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

    // Define the asset search criteria using ClassPaths
    FARFilter Filter;
    Filter.ClassPaths.Add(UInputMappingContext::StaticClass()->GetClassPathName()); // Use ClassPath instead of ClassName
    Filter.bRecursiveClasses = true; // Include subclasses if any
    Filter.bRecursivePaths = true;   // Search all project directories

    // Optionally specify a content directory (e.g., "/Game")
    Filter.PackagePaths.Add("/Game");

    // Array to store asset data
    TArray<FAssetData> AssetData;
    AssetRegistry.GetAssets(Filter, AssetData);

    // Iterate through found assets
    for (const FAssetData& Asset : AssetData)
    {
        if (UInputMappingContext* IMC = Cast<UInputMappingContext>(Asset.GetAsset()))
        {
            OutIMCs.Add(IMC);

            // Determine the module (approximation based on path)
            FString AssetPath = Asset.PackageName.ToString();
            FString ModuleName = "Unknown";

            if (AssetPath.StartsWith("/Engine"))
            {
                ModuleName = "Engine";
            }
            else if (AssetPath.StartsWith("/Game"))
            {
                ModuleName = "Project";
            }
            else if (AssetPath.Contains("/Plugins"))
            {
                ModuleName = AssetPath.Mid(AssetPath.Find("/Plugins") + 8);
                ModuleName = ModuleName.Left(ModuleName.Find("/"));
            }

            OutModuleNames.Add(ModuleName);
        }
    }
}
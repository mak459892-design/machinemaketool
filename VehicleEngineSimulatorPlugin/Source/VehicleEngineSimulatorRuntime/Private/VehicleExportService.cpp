#include "VehicleExportService.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonSerializer.h"

namespace
{
    TSharedPtr<FJsonObject> MakeNumberObject(const TCHAR* Key, double Value)
    {
        TSharedPtr<FJsonObject> Object = MakeShared<FJsonObject>();
        Object->SetNumberField(Key, Value);
        return Object;
    }
}

bool FVehicleExportService::ExportJson(const UVehicleDataAsset& Asset, const FVehicleExportOptions& Options, FString& OutJson, FString& OutError)
{
    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    Root->SetNumberField(TEXT("data_version"), Asset.DataVersion);
    Root->SetStringField(TEXT("display_name"), Asset.DisplayName.ToString());
    Root->SetNumberField(TEXT("base_dry_mass_kg"), Asset.BaseDryMassKg);
    Root->SetStringField(TEXT("engine_simulator_script"), Asset.EngineSimulatorScriptFile);
    Root->SetStringField(TEXT("engine_simulator_node"), Asset.EngineSimulatorEngineNode);
    Root->SetStringField(TEXT("engine_simulator_runtime_root"), Asset.EngineSimulatorRuntimeRoot);
    Root->SetStringField(TEXT("engine_simulator_source_script"), Asset.EngineSimulatorSourceScript);
    Root->SetStringField(TEXT("engine_simulator_analysis_utc"), Asset.EngineSimulatorAnalysisUtc);
    Root->SetStringField(TEXT("engine_simulator_analysis_hash"), Asset.EngineSimulatorAnalysis.SourceHash);
    Root->SetBoolField(TEXT("engine_simulator_analysis_syntax_valid"), Asset.EngineSimulatorAnalysis.bSyntaxValid);
    Root->SetStringField(TEXT("engine_simulator_result_import_path"), Asset.EngineSimulatorResultImportPath);
    Root->SetStringField(TEXT("engine_simulator_result_import_utc"), Asset.EngineSimulatorResultImportUtc);
    TArray<TSharedPtr<FJsonValue>> UnsupportedParameters;
    for (const FString& Unsupported : Asset.EngineSimulatorAnalysis.UnsupportedParameters)
        UnsupportedParameters.Add(MakeShared<FJsonValueString>(Unsupported));
    Root->SetArrayField(TEXT("engine_simulator_analysis_unsupported_parameters"), UnsupportedParameters);
    Root->SetStringField(TEXT("engine_simulator_last_export_path"), Asset.EngineSimulatorLastExportPath);
    Root->SetStringField(TEXT("engine_simulator_last_export_utc"), Asset.EngineSimulatorLastExportUtc);
    Root->SetStringField(TEXT("engine_simulator_sync_state"), Asset.EngineSimulatorSyncState);
    TSharedPtr<FJsonObject> Audio = MakeShared<FJsonObject>();
    Audio->SetNumberField(TEXT("data_version"), Asset.KsRacingEngineAudio.DataVersion);
    Audio->SetNumberField(TEXT("cylinder_count"), Asset.KsRacingEngineAudio.CylinderCount);
    Audio->SetNumberField(TEXT("exhaust_primary_length_m"), Asset.KsRacingEngineAudio.ExhaustPrimaryLengthMeters);
    Audio->SetNumberField(TEXT("exhaust_primary_diameter_m"), Asset.KsRacingEngineAudio.ExhaustPrimaryDiameterMeters);
    Audio->SetNumberField(TEXT("intake_length_m"), Asset.KsRacingEngineAudio.IntakeLengthMeters);
    Audio->SetNumberField(TEXT("intake_diameter_m"), Asset.KsRacingEngineAudio.IntakeDiameterMeters);
    Audio->SetBoolField(TEXT("has_turbocharger"), Asset.KsRacingEngineAudio.bHasTurbocharger);
    Audio->SetNumberField(TEXT("turbo_inertia"), Asset.KsRacingEngineAudio.TurboInertia);
    Audio->SetNumberField(TEXT("turbo_maximum_boost_kpa"), Asset.KsRacingEngineAudio.TurboMaximumBoostKpa);
    Audio->SetNumberField(TEXT("data_source"), static_cast<int32>(Asset.KsRacingEngineAudio.Source));
    Audio->SetStringField(TEXT("original_script"), Asset.KsRacingEngineAudio.OriginalScript);
    TArray<TSharedPtr<FJsonValue>> ImpulseResponseFiles;
    for (const FString& FileName : Asset.KsRacingEngineAudio.EngineSimulatorImpulseResponseFiles)
        ImpulseResponseFiles.Add(MakeShared<FJsonValueString>(FileName));
    Audio->SetArrayField(TEXT("engine_simulator_impulse_response_files"), ImpulseResponseFiles);
    TArray<TSharedPtr<FJsonValue>> ImportedSoundWaveAssets;
    for (const FString& AssetPath : Asset.KsRacingEngineAudio.ImportedSoundWaveAssetPaths)
        ImportedSoundWaveAssets.Add(MakeShared<FJsonValueString>(AssetPath));
    Audio->SetArrayField(TEXT("imported_sound_wave_asset_paths"), ImportedSoundWaveAssets);
    Root->SetObjectField(TEXT("ksracing_engine_audio"), Audio);
    TSharedPtr<FJsonObject> EngineSettings = MakeShared<FJsonObject>();
    EngineSettings->SetStringField(TEXT("name"), Asset.EngineSimulatorSettings.EngineName);
    EngineSettings->SetNumberField(TEXT("cylinder_count"), Asset.EngineSimulatorSettings.CylinderCount);
    EngineSettings->SetNumberField(TEXT("bore_mm"), Asset.EngineSimulatorSettings.BoreMillimeters);
    EngineSettings->SetNumberField(TEXT("stroke_mm"), Asset.EngineSimulatorSettings.StrokeMillimeters);
    EngineSettings->SetNumberField(TEXT("compression_ratio"), Asset.EngineSimulatorSettings.CompressionRatio);
    EngineSettings->SetNumberField(TEXT("redline_rpm"), Asset.EngineSimulatorSettings.RedlineRpm);
    EngineSettings->SetBoolField(TEXT("has_turbocharger"), Asset.EngineSimulatorSettings.bHasTurbocharger);
    EngineSettings->SetNumberField(TEXT("turbocharger_boost_kpa"), Asset.EngineSimulatorSettings.TurbochargerBoostKpa);
    Root->SetObjectField(TEXT("engine_simulator_settings"), EngineSettings);

    if (Options.bIncludeEngineOutput)
    {
        TSharedPtr<FJsonObject> Summary = MakeShared<FJsonObject>();
        Summary->SetNumberField(TEXT("peak_torque_nm"), Asset.EngineOutputSummary.PeakTorqueNm);
        Summary->SetNumberField(TEXT("peak_torque_rpm"), Asset.EngineOutputSummary.PeakTorqueRpm);
        Summary->SetNumberField(TEXT("peak_power_kw"), Asset.EngineOutputSummary.PeakPowerKw);
        Summary->SetNumberField(TEXT("peak_power_rpm"), Asset.EngineOutputSummary.PeakPowerRpm);
        Summary->SetNumberField(TEXT("idle_rpm"), Asset.EngineOutputSummary.IdleRpm);
        Summary->SetNumberField(TEXT("maximum_rpm"), Asset.EngineOutputSummary.MaximumRpm);
        Summary->SetBoolField(TEXT("mixed_sources"), Asset.EngineOutputSummary.bContainsMixedSources);
        Root->SetObjectField(TEXT("engine_output_summary"), Summary);
        TArray<TSharedPtr<FJsonValue>> Curve;
        for (const FEngineOutputPoint& Point : Asset.EngineOutputCurve)
        {
            TSharedPtr<FJsonObject> Item = MakeShared<FJsonObject>();
            Item->SetNumberField(TEXT("rpm"), Point.RPM);
            Item->SetNumberField(TEXT("torque_nm"), Point.TorqueNm);
            Item->SetNumberField(TEXT("power_kw"), Point.PowerKw);
            Item->SetBoolField(TEXT("user_edited"), Point.bUserEdited);
            Item->SetNumberField(TEXT("data_source"), static_cast<int32>(Point.DataSource));
            Curve.Add(MakeShared<FJsonValueObject>(Item));
        }
        Root->SetArrayField(TEXT("engine_output_curve"), Curve);
    }

    if (Options.bIncludeFuelAndMass)
    {
        TArray<TSharedPtr<FJsonValue>> Tanks;
        for (const FFuelTankDefinition& Tank : Asset.FuelTanks)
        {
            TSharedPtr<FJsonObject> Item = MakeShared<FJsonObject>();
            Item->SetNumberField(TEXT("maximum_liters"), Tank.MaximumFuelLiters);
            Item->SetNumberField(TEXT("initial_liters"), Tank.InitialFuelLiters);
            Item->SetNumberField(TEXT("density_kg_per_liter"), Tank.FuelDensityKgPerLiter);
            Item->SetNumberField(TEXT("dry_mass_kg"), Tank.TankDryMassKg);
            Item->SetStringField(TEXT("position"), Tank.TankLocalPosition.ToString());
            Tanks.Add(MakeShared<FJsonValueObject>(Item));
        }
        Root->SetArrayField(TEXT("fuel_tanks"), Tanks);
    }

    if (Options.bIncludeTuningVariants)
    {
        TArray<TSharedPtr<FJsonValue>> Variants;
        for (const FVehicleTuningVariant& Variant : Asset.TuningVariants)
        {
            TSharedPtr<FJsonObject> Item = MakeShared<FJsonObject>();
            Item->SetStringField(TEXT("name"), Variant.VariantName.ToString());
            Item->SetStringField(TEXT("parent"), Variant.ParentAssetPath);
            Item->SetNumberField(TEXT("engine_power_multiplier"), Variant.EnginePowerMultiplier);
            Item->SetNumberField(TEXT("final_drive_multiplier"), Variant.FinalDriveMultiplier);
            Item->SetNumberField(TEXT("suspension_rate_multiplier"), Variant.SuspensionRateMultiplier);
            Item->SetNumberField(TEXT("tire_grip_multiplier"), Variant.TireGripMultiplier);
            Variants.Add(MakeShared<FJsonValueObject>(Item));
        }
        Root->SetArrayField(TEXT("tuning_variants"), Variants);
    }

    TArray<TSharedPtr<FJsonValue>> Damage;
    for (const FVehicleDamageDefinition& Definition : Asset.DamageDefinitions)
    {
        TSharedPtr<FJsonObject> Item = MakeShared<FJsonObject>();
        Item->SetStringField(TEXT("part_id"), Definition.PartId.ToString());
        Item->SetNumberField(TEXT("durability"), Definition.Durability);
        Item->SetNumberField(TEXT("failure_threshold"), Definition.FailureThreshold);
        Item->SetBoolField(TEXT("detach_on_failure"), Definition.bDetachOnFailure);
        Item->SetStringField(TEXT("damaged_material"), Definition.DamagedMaterialPath);
        Damage.Add(MakeShared<FJsonValueObject>(Item));
    }
    Root->SetArrayField(TEXT("damage_definitions"), Damage);

    TSharedRef<TJsonWriter< TCHAR, TCondensedJsonPrintPolicy<TCHAR> >> Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&OutJson);
    if (!FJsonSerializer::Serialize(Root.ToSharedRef(), Writer))
    {
        OutError = TEXT("Failed to serialize VehicleDataAsset to JSON.");
        return false;
    }
    Writer->Close();

    if (!Options.OutputFile.IsEmpty() && !FFileHelper::SaveStringToFile(OutJson, *Options.OutputFile))
    {
        OutError = FString::Printf(TEXT("Failed to write vehicle export file: %s"), *Options.OutputFile);
        return false;
    }
    return true;
}

FVehicleOptimizationReport FVehicleExportService::BuildOptimizationReport(const UVehicleDataAsset& Asset)
{
    FVehicleOptimizationReport Report;
    Report.PartCount = Asset.Parts.Num();
    Report.MaterialCount = Asset.MaterialSlots.Num();
    Report.TextureReferenceCount = Asset.LiveryLayers.Num() + Asset.SoundChannels.Num();
    for (const FTelemetryRecording& Recording : Asset.TelemetryRecordings)
    {
        Report.EstimatedTelemetrySamples += Recording.Samples.Num();
    }
    if (Report.PartCount > 500) Report.Recommendations.Add(TEXT("Consider merging static body parts or using LODs."));
    if (Report.MaterialCount > 32) Report.Recommendations.Add(TEXT("Consider material slot consolidation."));
    if (Report.EstimatedTelemetrySamples > 1000000) Report.Recommendations.Add(TEXT("Consider chunking or downsampling telemetry recordings."));
    return Report;
}

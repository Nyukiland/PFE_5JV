#include "Helpers/PFBlueprintHelper.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <ShlObj.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

#include "JsonObjectConverter.h"
#include "ShaderPipelineCache.h"
#include "Misc/DateTime.h"
#include "UnrealClient.h"

float& UPFBlueprintHelper::SmoothValueByRef(float& curValue, const float valueToReach, const float smoothSpeed,
                                            const float deltaTime)
{
	float t = smoothSpeed * deltaTime;
	t = FMath::Clamp(t, 0, 1);

	curValue = FMath::Lerp(curValue, valueToReach, t);
	return curValue;
}

void UPFBlueprintHelper::FilterAllInputRaw(FName givenInputName, EPlayerInput& outputPins)
{
	outputPins = GetEnumFromInputName(givenInputName);
}

void UPFBlueprintHelper::FilterAllInputWithTrigger(FName givenInputName, ETriggerEvent triggerToFilter,
                                                   ETriggerEvent givenTrigger, EPlayerInput& outputPins)
{
	if (givenTrigger != triggerToFilter)
	{
		outputPins = EPlayerInput::NONE;
		return;
	}

	outputPins = GetEnumFromInputName(givenInputName);
}

void UPFBlueprintHelper::FilterSpecificInputRaw(EPlayerInput inputToFilter, FName givenInputName, EExecPinsResult& outputPins)
{
	if (givenInputName != GetInputNameFromEnum(inputToFilter))
	{
		outputPins = EExecPinsResult::Blocked;
		return;
	}

	outputPins = EExecPinsResult::Passed;
}

void UPFBlueprintHelper::FilterSpecificInputWithTrigger(EPlayerInput inputToFilter, ETriggerEvent triggerToFilter,
                                                        FName givenInputName, ETriggerEvent givenTrigger,
                                                        EExecPinsResult& outputPins)
{
	if (givenTrigger != triggerToFilter)
	{
		outputPins = EExecPinsResult::Blocked;
		return;
	}

	if (givenInputName != GetInputNameFromEnum(inputToFilter))
	{
		outputPins = EExecPinsResult::Blocked;
		return;
	}

	outputPins = EExecPinsResult::Passed;
}

FName UPFBlueprintHelper::GetInputNameFromEnum(EPlayerInput Input)
{
	switch (Input)
	{
	case EPlayerInput::LeftTrigger:
		return "IA_LeftTrigger";

	case EPlayerInput::RightTrigger:
		return "IA_RightTrigger";

	case EPlayerInput::WingBeat:
		return "IA_WingBeat";

	case EPlayerInput::Move:
		return "IA_Move";

	default:
		return NAME_None;
	}
}

EPlayerInput UPFBlueprintHelper::GetEnumFromInputName(FName inputName)
{
	static const TMap<FName, EPlayerInput> InputMap =
	{
		{ "IA_LeftTrigger",  EPlayerInput::LeftTrigger },
		{ "IA_RightTrigger", EPlayerInput::RightTrigger },
		{ "IA_WingBeat",     EPlayerInput::WingBeat },
		{ "IA_Move",         EPlayerInput::Move }
	};

	if (const EPlayerInput* Found = InputMap.Find(inputName))
	{
		return *Found;
	}

	return EPlayerInput::NONE;
}

void UPFBlueprintHelper::GetAvailablePlaytestFiles(TArray<FString>& OutFiles, TArray<FString>& OutFilesPath)
{
	OutFiles.Empty();
	OutFilesPath.Empty();
    
	FString Directory = FPaths::ProjectContentDir() / TEXT("PlaytestData/");
	FString SearchPattern = Directory + TEXT("*.json");

	IFileManager::Get().FindFiles(OutFiles, *SearchPattern, true, false);

	for (int i = 0; i < OutFiles.Num(); i++)
	{
		OutFilesPath.Add(Directory + OutFiles[i]);
		OutFiles[i] = FPaths::GetBaseFilename(OutFiles[i]);
	}
}

bool UPFBlueprintHelper::LoadPlaytestData(const FString FilePath, TArray<FStoredPlaytestInfo>& OutData)
{
	FString JsonString;
    
	if (!FFileHelper::LoadFileToString(JsonString, *FilePath))
	{
		UE_LOG(LogTemp, Error, TEXT("[PlaytestData] Could not find file: %s"), *FilePath);
		return false;
	}

	FPlaytestSaveData LoadedData;
	if (FJsonObjectConverter::JsonObjectStringToUStruct(JsonString, &LoadedData, 0, 0))
	{
		OutData = LoadedData.PlaytestData;
		return true;
	}

	UE_LOG(LogTemp, Error, TEXT("[PlaytestData] Failed to parse JSON to Struct."));
	return false;
}

int32 UPFBlueprintHelper::GetRemainingPSOPrecompiles()
{
	return FShaderPipelineCache::NumPrecompilesRemaining();
}

bool UPFBlueprintHelper::IsPSOPrecompilationDone()
{
	return GetRemainingPSOPrecompiles() <= 0;
}

FString UPFBlueprintHelper::CapturePhotoModeScreenshot()
{
	FString PicturesDir;

#if PLATFORM_WINDOWS
	PWSTR RawPath = nullptr;
	if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Pictures, 0, nullptr, &RawPath)))
	{
		PicturesDir = RawPath;
		FPaths::NormalizeDirectoryName(PicturesDir);
	}
	if (RawPath)
	{
		CoTaskMemFree(RawPath);
	}
#endif

	if (PicturesDir.IsEmpty())
	{
		PicturesDir = FPaths::Combine(FPlatformProcess::UserHomeDir(), TEXT("Pictures"));
	}

	FString OutputDir = FPaths::Combine(PicturesDir, TEXT("Bird"));
	IFileManager::Get().MakeDirectory(*OutputDir, true);
	
	const FString Timestamp = FDateTime::Now().ToString(TEXT("%H-%M-%S_%d-%m-%Y"));
	const FString FilePath = FPaths::Combine(OutputDir, FString::Printf(TEXT("Photo_%s"), *Timestamp));
	
	FScreenshotRequest::RequestScreenshot(FilePath, false, false);
	return FScreenshotRequest::GetFilename();
}

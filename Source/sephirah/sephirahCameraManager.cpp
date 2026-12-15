// Copyright Epic Games, Inc. All Rights Reserved.


#include "sephirahCameraManager.h"
#include "Gestures/Gesture.h"

AsephirahCameraManager::AsephirahCameraManager()
{
	// set the min/max pitch
	ViewPitchMin = Gesture::Settings::minPitch;
	ViewPitchMax = Gesture::Settings::maxPitch;
}

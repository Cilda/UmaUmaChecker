#pragma once

#include <array>
#include <opencv2/core/types.hpp>

#include "IConfig.h"
#include "Utils/Color.h"

class RecognizerConfig : public IConfig
{
public:
	RecognizerConfig();
	~RecognizerConfig();

	void Load(const std::filesystem::path& path) override;

public:
	double ResizeRatio;
	float UnsharpRatio;
	double ResizeReferenceHeight;

	cv::Rect2d EventBound;
	cv::Rect2d BottomOptionBound;
	cv::Rect2d CharacterAliasNameBound;
	cv::Rect2d CharacterNameBound;
	cv::Rect2d EventIconBound;
	std::array<cv::Rect2d, 5> StatusBounds;
	std::array<cv::Rect2d, 5> OptionBounds;

	double EventColorRatioThreshold;
	Color SupportCardColorMin;
	Color SupportCardColorMax;
	Color CharacterColorMin;
	Color CharacterColorMax;
	Color ScenarioColorMin;
	Color ScenarioColorMax;

	double BottomOptionColorRatioThreshold;
	Color BottomOptionColorMin;
	Color BottomOptionColorMax;
	double TrainingCharacterColorRatioThreshold;
	Color TrainingCharacterColorMin;
	Color TrainingCharacterColorMax;

	int AdaptiveThresholdBlockSize;
	int AdaptiveThresholdConstant;
	int OptionBinaryThreshold;
	int CharacterNameBinaryThreshold;
	int EventIconBinaryThreshold;
	int StatusBinaryThreshold;
	double EventIconContourApproximationRatio;
	int EventIconSquareTolerance;
	double EventIconMinimumWidthRatio;

	cv::Rect2d TripTextBounds;
	cv::Rect2d TripTitleBounds;
	double TripNameStartXRatio;
	double TripNameWidthRatio;
	double TripNameHeightRatio;
	double TripResizeRatio;
	Color TripTextBackgroundColor;
	Color TripDialogColorMin;
	Color TripDialogColorMax;
	int TripBinaryThreshold;
	double TripTextBlackRatioThreshold;
	double TripDialogColorRatioThreshold;
};

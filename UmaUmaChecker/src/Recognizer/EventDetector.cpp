#include "EventDetector.h"

#include "Config/RecognizerConfig.h"

EventDetector::EventDetector(cv::Mat& image, const RecognizerConfig& config) :
	image(image),
	config(config),
	IsDetected(false)
{
}

EventDetector::EventType EventDetector::GetEventType()
{
	if (!IsDetected) {
		if (IsCardEvent(image)) Type = SupportCard;
		else if (IsCharaEvent(image)) Type = Character;
		else if (IsScenarioEvent(image)) Type = Scenario;
		else Type = Undefined;

		IsDetected = true;
	}

	return Type;
}

bool EventDetector::IsCardEvent(const cv::Mat& srcImg)
{
	cv::Mat bg;
	cv::Mat img = srcImg.clone();

	cv::inRange(img,
		cv::Scalar(config.SupportCardColorMin.b, config.SupportCardColorMin.g, config.SupportCardColorMin.r),
		cv::Scalar(config.SupportCardColorMax.b, config.SupportCardColorMax.g, config.SupportCardColorMax.r),
		bg);
	return (double)cv::countNonZero(bg) / bg.size().area() > config.EventColorRatioThreshold;
}

bool EventDetector::IsCharaEvent(const cv::Mat& srcImg)
{
	cv::Mat bg;
	cv::Mat img = srcImg.clone();

	cv::inRange(img,
		cv::Scalar(config.CharacterColorMin.b, config.CharacterColorMin.g, config.CharacterColorMin.r),
		cv::Scalar(config.CharacterColorMax.b, config.CharacterColorMax.g, config.CharacterColorMax.r),
		bg);
	return (double)cv::countNonZero(bg) / bg.size().area() > config.EventColorRatioThreshold;
}

bool EventDetector::IsScenarioEvent(const cv::Mat& srcImg)
{
	cv::Mat bg;
	cv::Mat img = srcImg.clone();

	cv::inRange(img,
		cv::Scalar(config.ScenarioColorMin.b, config.ScenarioColorMin.g, config.ScenarioColorMin.r),
		cv::Scalar(config.ScenarioColorMax.b, config.ScenarioColorMax.g, config.ScenarioColorMax.r),
		bg);
	return (double)cv::countNonZero(bg) / bg.size().area() > config.EventColorRatioThreshold;
}

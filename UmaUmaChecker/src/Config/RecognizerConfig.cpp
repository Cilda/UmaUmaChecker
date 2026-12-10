#include "RecognizerConfig.h"

#include <cstddef>
#include <fstream>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace {

cv::Rect2d ReadRectangle(const json& value, const cv::Rect2d& fallback)
{
	if (!value.is_object()) return fallback;

	return cv::Rect2d(
		value.value("x", fallback.x),
		value.value("y", fallback.y),
		value.value("width", fallback.width),
		value.value("height", fallback.height)
	);
}

void ReadRectangleArray(const json& value, std::array<cv::Rect2d, 5>& rectangles)
{
	if (!value.is_array()) return;

	for (std::size_t i = 0; i < rectangles.size() && i < value.size(); i++) {
		rectangles[i] = ReadRectangle(value[i], rectangles[i]);
	}
}

void ReadColorRange(const json& value, Color& minColor, Color& maxColor)
{
	if (!value.is_object() || !value.contains("min") || !value.contains("max")) return;

	value["min"].get_to(minColor);
	value["max"].get_to(maxColor);
}

}

RecognizerConfig::RecognizerConfig() :
	ResizeRatio(2.0),
	UnsharpRatio(2.0f),
	ResizeReferenceHeight(1860.0),
	EventBound(0.15206185567010309278350515463918, 0.18847603661820140010770059235326, 0.61094941634241245136186770428016, 0.02898550724637681159420289855072),
	BottomOptionBound(0.1038, 0.6286, 0.8415, 0.04047),
	CharacterAliasNameBound(0.31715771230502599653379549393414, 0.11024390243902439024390243902439, 0.66897746967071057192374350086655, 0.02829268292682926829268292682927),
	CharacterNameBound(0.31715771230502599653379549393414, 0.1375609756097560975609756097561, 0.66897746967071057192374350086655, 0.02439024390243902439024390243902),
	EventIconBound(0.15206185567010309278350515463918, 0.18551587301587301587301587301587, 0.06701940035273368606701940035273, 0.03769841269841269841269841269841),
	EventColorRatioThreshold(0.3),
	BottomOptionColorRatioThreshold(0.01),
	TrainingCharacterColorRatioThreshold(0.04),
	AdaptiveThresholdBlockSize(77),
	AdaptiveThresholdConstant(18),
	OptionBinaryThreshold(90),
	CharacterNameBinaryThreshold(85),
	EventIconBinaryThreshold(140),
	StatusBinaryThreshold(120),
	EventIconContourApproximationRatio(0.02),
	EventIconSquareTolerance(2),
	EventIconMinimumWidthRatio(0.75),
	TripTextBounds(0.02777777777777777777777777777778, 0.2890625, 0.92849206349206349206349206349206, 0.37276785714285714285714285714286),
	TripTitleBounds(0.01388888888888888888888888888889, 0.23102678571428571428571428571429, 0.9781746031746031746031746031746, 0.04799107142857142857142857142857),
	TripNameStartXRatio(0.183),
	TripNameWidthRatio(0.459),
	TripNameHeightRatio(0.41),
	TripResizeRatio(2.0),
	TripBinaryThreshold(90),
	TripTextBlackRatioThreshold(0.01),
	TripDialogColorRatioThreshold(0.7)
{
	SupportCardColorMin.r = 40;
	SupportCardColorMin.g = 145;
	SupportCardColorMin.b = 240;
	SupportCardColorMax.r = 120;
	SupportCardColorMax.g = 210;
	SupportCardColorMax.b = 255;
	CharacterColorMin.r = 251;
	CharacterColorMin.g = 100;
	CharacterColorMin.b = 150;
	CharacterColorMax.r = 255;
	CharacterColorMax.g = 198;
	CharacterColorMax.b = 209;
	ScenarioColorMin.r = 110;
	ScenarioColorMin.g = 200;
	ScenarioColorMin.b = 20;
	ScenarioColorMax.r = 170;
	ScenarioColorMax.g = 240;
	ScenarioColorMax.b = 80;
	BottomOptionColorMin.r = 100;
	BottomOptionColorMin.g = 40;
	BottomOptionColorMin.b = 5;
	BottomOptionColorMax.r = 130;
	BottomOptionColorMax.g = 70;
	BottomOptionColorMax.b = 25;
	TrainingCharacterColorMin.r = 115;
	TrainingCharacterColorMin.g = 55;
	TrainingCharacterColorMin.b = 15;
	TrainingCharacterColorMax.r = 160;
	TrainingCharacterColorMax.g = 114;
	TrainingCharacterColorMax.b = 80;
	TripTextBackgroundColor.r = 242;
	TripTextBackgroundColor.g = 243;
	TripTextBackgroundColor.b = 242;
	TripDialogColorMin.r = 103;
	TripDialogColorMin.g = 190;
	TripDialogColorMin.b = 5;
	TripDialogColorMax.r = 150;
	TripDialogColorMax.g = 215;
	TripDialogColorMax.b = 15;

	StatusBounds = {
		cv::Rect2d(0.1010638297872340425531914893617, 0.66916167664670658682634730538922, 0.08776595744680851063829787234043, 0.02095808383233532934131736526946),
		cv::Rect2d(0.26063829787234042553191489361702, 0.66916167664670658682634730538922, 0.08776595744680851063829787234043, 0.02095808383233532934131736526946),
		cv::Rect2d(0.41755319148936170212765957446809, 0.66916167664670658682634730538922, 0.08776595744680851063829787234043, 0.02095808383233532934131736526946),
		cv::Rect2d(0.57180851063829787234042553191489, 0.66916167664670658682634730538922, 0.08776595744680851063829787234043, 0.02095808383233532934131736526946),
		cv::Rect2d(0.73138297872340425531914893617021, 0.66916167664670658682634730538922, 0.08776595744680851063829787234043, 0.02095808383233532934131736526946)
	};
	OptionBounds = {
		cv::Rect2d(0.1038, 0.2765, 0.8415, 0.04047),
		cv::Rect2d(0.1038, 0.3633, 0.8415, 0.04047),
		cv::Rect2d(0.1038, 0.4523, 0.8415, 0.04047),
		cv::Rect2d(0.1038, 0.5412, 0.8415, 0.04047),
		cv::Rect2d(0.1038, 0.6286, 0.8415, 0.04047)
	};
}

RecognizerConfig::~RecognizerConfig()
{
}

void RecognizerConfig::Load(const std::filesystem::path& path)
{
	try {
		std::ifstream input(path);
		json config = json::parse(input, nullptr, false);
		if (config.is_discarded() || !config.is_object()) return;

		ResizeRatio = config.value("ResizeRatio", ResizeRatio);
		UnsharpRatio = config.value("UnsharpRatio", UnsharpRatio);
		ResizeReferenceHeight = config.value("ResizeReferenceHeight", ResizeReferenceHeight);

		const json eventRecognizer = config.value("EventRecognizer", json::object());
		EventBound = ReadRectangle(eventRecognizer.value("EventBound", json::object()), EventBound);
		BottomOptionBound = ReadRectangle(eventRecognizer.value("BottomOptionBound", json::object()), BottomOptionBound);
		EventIconBound = ReadRectangle(eventRecognizer.value("EventIconBound", json::object()), EventIconBound);
		ReadRectangleArray(eventRecognizer.value("OptionBounds", json::array()), OptionBounds);

		const json characterRecognizer = config.value("CharacterRecognizer", json::object());
		CharacterAliasNameBound = ReadRectangle(characterRecognizer.value("CharaAliasNameBound", json::object()), CharacterAliasNameBound);
		CharacterNameBound = ReadRectangle(characterRecognizer.value("CharaNameBound", json::object()), CharacterNameBound);
		ReadRectangleArray(characterRecognizer.value("StatusBounds", json::array()), StatusBounds);

		const json eventDetection = config.value("EventDetection", json::object());
		EventColorRatioThreshold = eventDetection.value("ColorRatioThreshold", EventColorRatioThreshold);
		if (eventDetection.contains("SupportCardColorRange")) {
			ReadColorRange(eventDetection["SupportCardColorRange"], SupportCardColorMin, SupportCardColorMax);
		}
		if (eventDetection.contains("CharacterColorRange")) {
			ReadColorRange(eventDetection["CharacterColorRange"], CharacterColorMin, CharacterColorMax);
		}
		if (eventDetection.contains("ScenarioColorRange")) {
			ReadColorRange(eventDetection["ScenarioColorRange"], ScenarioColorMin, ScenarioColorMax);
		}

		const json bottomOptionDetection = config.value("BottomOptionDetection", json::object());
		BottomOptionColorRatioThreshold = bottomOptionDetection.value("ColorRatioThreshold", BottomOptionColorRatioThreshold);
		if (bottomOptionDetection.contains("ColorRange")) {
			ReadColorRange(bottomOptionDetection["ColorRange"], BottomOptionColorMin, BottomOptionColorMax);
		}

		const json trainingCharacterDetection = config.value("TrainingCharacterDetection", json::object());
		TrainingCharacterColorRatioThreshold = trainingCharacterDetection.value("ColorRatioThreshold", TrainingCharacterColorRatioThreshold);
		if (trainingCharacterDetection.contains("ColorRange")) {
			ReadColorRange(trainingCharacterDetection["ColorRange"], TrainingCharacterColorMin, TrainingCharacterColorMax);
		}

		const json imageProcessing = config.value("ImageProcessing", json::object());
		AdaptiveThresholdBlockSize = imageProcessing.value("AdaptiveThresholdBlockSize", AdaptiveThresholdBlockSize);
		AdaptiveThresholdConstant = imageProcessing.value("AdaptiveThresholdConstant", AdaptiveThresholdConstant);
		OptionBinaryThreshold = imageProcessing.value("OptionBinaryThreshold", OptionBinaryThreshold);
		CharacterNameBinaryThreshold = imageProcessing.value("CharacterNameBinaryThreshold", CharacterNameBinaryThreshold);
		EventIconBinaryThreshold = imageProcessing.value("EventIconBinaryThreshold", EventIconBinaryThreshold);
		StatusBinaryThreshold = imageProcessing.value("StatusBinaryThreshold", StatusBinaryThreshold);
		EventIconContourApproximationRatio = imageProcessing.value("EventIconContourApproximationRatio", EventIconContourApproximationRatio);
		EventIconSquareTolerance = imageProcessing.value("EventIconSquareTolerance", EventIconSquareTolerance);
		EventIconMinimumWidthRatio = imageProcessing.value("EventIconMinimumWidthRatio", EventIconMinimumWidthRatio);

		const json tripRecognizer = config.value("TripRecognizer", json::object());
		TripTextBounds = ReadRectangle(tripRecognizer.value("TextBounds", json::object()), TripTextBounds);
		TripTitleBounds = ReadRectangle(tripRecognizer.value("TitleBounds", json::object()), TripTitleBounds);
		TripNameStartXRatio = tripRecognizer.value("NameStartXRatio", TripNameStartXRatio);
		TripNameWidthRatio = tripRecognizer.value("NameWidthRatio", TripNameWidthRatio);
		TripNameHeightRatio = tripRecognizer.value("NameHeightRatio", TripNameHeightRatio);
		TripResizeRatio = tripRecognizer.value("ResizeRatio", TripResizeRatio);
		TripBinaryThreshold = tripRecognizer.value("BinaryThreshold", TripBinaryThreshold);
		TripTextBlackRatioThreshold = tripRecognizer.value("TextBlackRatioThreshold", TripTextBlackRatioThreshold);
		TripDialogColorRatioThreshold = tripRecognizer.value("DialogColorRatioThreshold", TripDialogColorRatioThreshold);
		if (tripRecognizer.contains("TextBackgroundColor")) tripRecognizer["TextBackgroundColor"].get_to(TripTextBackgroundColor);
		if (tripRecognizer.contains("DialogColorRange")) {
			ReadColorRange(tripRecognizer["DialogColorRange"], TripDialogColorMin, TripDialogColorMax);
		}
	}
	catch (json::exception& ex) {
	}
}

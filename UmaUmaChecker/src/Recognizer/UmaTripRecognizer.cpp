#include "UmaTripRecognizer.h"

#include <wx/log.h>

#include "Config/RecognizerConfig.h"
#include "Tesseract/Tesseract.h"

UmaTripRecognizer::UmaTripRecognizer(const RecognizerConfig& config) : config(config)
{
}

UmaTripRecognizer::~UmaTripRecognizer()
{
}

bool UmaTripRecognizer::Detect(cv::Mat& src, std::vector<std::wstring>& vec)
{
	std::vector<std::vector<cv::Point>> contours;
	std::vector<cv::Vec4i> hierarchy;
	cv::Mat bin;

	if (!IsDialog(src)) return L"";

	auto img = cv::Mat(src, cv::Rect(config.TripTextBounds.x * src.size().width, config.TripTextBounds.y * src.size().height, config.TripTextBounds.width * src.size().width, config.TripTextBounds.height * src.size().height));
	
	cv::inRange(img,
		cv::Scalar(config.TripTextBackgroundColor.b, config.TripTextBackgroundColor.g, config.TripTextBackgroundColor.r),
		cv::Scalar(config.TripTextBackgroundColor.b, config.TripTextBackgroundColor.g, config.TripTextBackgroundColor.r),
		bin);
	cv::findContours(bin, contours, hierarchy, cv::RETR_TREE, cv::CHAIN_APPROX_SIMPLE);

	// 先頭は画像自体の枠なので削除
	contours.erase(contours.begin());
	
	std::vector<cv::Rect> rects;
	for (auto& contour : contours) {
		auto rect = cv::boundingRect(contour);
		rects.push_back(rect);
	}

	for (auto& rect : rects) {
		int start_x = rect.x + rect.width * config.TripNameStartXRatio;
		int start_y = rect.y;
		int width = rect.width * config.TripNameWidthRatio;
		int height = rect.height * config.TripNameHeightRatio;

		auto img_name = cv::Mat(img, cv::Rect(start_x, start_y, width, height));
		cv::Mat gray, bin;

		cv::resize(img_name, img_name, cv::Size(), config.TripResizeRatio, config.TripResizeRatio, cv::INTER_CUBIC);
		cv::cvtColor(img_name, gray, cv::COLOR_RGB2GRAY);
		cv::threshold(gray, bin, config.TripBinaryThreshold, 255, cv::THRESH_BINARY);

		double black_ratio = (bin.size().area() - cv::countNonZero(bin)) / (double)bin.size().area();

		if (black_ratio > config.TripTextBlackRatioThreshold) {
			std::wstring name = Tesseract::RecognizeAsRaw(bin);
			vec.push_back(name);
		}
	}

	return vec.size() > 0;
}

bool UmaTripRecognizer::IsDialog(cv::Mat& src)
{
	cv::Mat img = cv::Mat(src, cv::Rect(
		config.TripTitleBounds.x * src.size().width,
		config.TripTitleBounds.y * src.size().height,
		config.TripTitleBounds.width * src.size().width,
		config.TripTitleBounds.height * src.size().height
	));
	cv::Mat bin;
	cv::inRange(img,
		cv::Scalar(config.TripDialogColorMin.b, config.TripDialogColorMin.g, config.TripDialogColorMin.r),
		cv::Scalar(config.TripDialogColorMax.b, config.TripDialogColorMax.g, config.TripDialogColorMax.r),
		bin);
	double ratio = cv::countNonZero(bin) / (double)bin.size().area();

	return ratio > config.TripDialogColorRatioThreshold;
}

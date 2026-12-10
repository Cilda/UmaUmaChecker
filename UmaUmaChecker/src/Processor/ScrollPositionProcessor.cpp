#include "ScrollPositionProcessor.h"

#include <mutex>

#include <opencv2/opencv.hpp>


ScrollPositionProcessor::ScrollPositionProcessor(const cv::Mat& img, const SkillImageCombinerConfig& config) :
	config(config),
	valid(false)
{
	DetectScrollbar(img);
	//InitScrollInfo(img);
}

ScrollPositionProcessor::~ScrollPositionProcessor()
{
}

bool ScrollPositionProcessor::IsValid() const
{
	return valid;
}

int ScrollPositionProcessor::GetPos() const
{
	if (!valid) return 0;

	return BarRange.end().y();
}

int ScrollPositionProcessor::GetTotalLength() const
{
	if (!valid) return 0;

	return ScrollRange.end().y() - ScrollRange.start().y();
}

int ScrollPositionProcessor::GetBarLength() const
{
	if (!valid) return 0;

	return BarRange.end().y() - BarRange.start().y();
}

bool ScrollPositionProcessor::IsBegin() const
{
	if (!valid) return false;

	return ScrollRange.start().y() == BarRange.start().y();
}

bool ScrollPositionProcessor::IsEnd() const
{
	if (!valid) return false;

	return std::abs(ScrollRange.end().y() - BarRange.end().y()) <= 1;
}

void ScrollPositionProcessor::DetectScrollbar(const cv::Mat& img)
{
	valid = false;

	auto margin = GetMargin(img);
	if (margin[0].y() == 0 || margin[1].y() == 0)
		return;

	// スクロールバーの範囲が取れたのでスクロールバーの長さを取得
	auto bar = GetScrollBar(img, margin[0], margin[1]);
	if (bar[0].y() == 0 || bar[1].y() == 0)
		return;

	ScrollRange = Range<Point<int>>(margin[0], margin[1]);
	BarRange = Range<Point<int>>(bar[0], bar[1]);

	valid = true;
}

std::vector<Point<int>> ScrollPositionProcessor::GetMargin(const cv::Mat& img)
{
	auto start = Point<int>(img.size().width * config.ScrollbarScanLineStart.x, img.size().height * config.ScrollbarScanLineStart.y);
	auto end = Point<int>(img.size().width * config.ScrollbarScanLineEnd.x, img.size().height * config.ScrollbarScanLineEnd.y);

	std::once_flag once_start;
	Point<int> pos_start(start.x(), 0);
	Point<int> pos_end(start.x(), 0);
	bool scanning = false;

	for (int y = start.y(); y < end.y(); y++) {
		auto& c = img.at<cv::Vec3b>(y, start.x());
		if (c[0] >= config.ScrollColorMin.b && c[1] >= config.ScrollColorMin.g && c[2] >= config.ScrollColorMin.r &&
			c[0] <= config.ScrollColorMax.b && c[1] <= config.ScrollColorMax.g && c[2] <= config.ScrollColorMax.r) {
			std::call_once(once_start, [&] {
				pos_start.y(y);
			});
			pos_end.y(y);
			scanning = true;
		}
		else if (scanning) break;
	}

	return {
		pos_start,
		pos_end
	};
}

std::vector<Point<int>> ScrollPositionProcessor::GetScrollBar(const cv::Mat& img, const Point<int>& start, const Point<int>& end)
{
	std::once_flag once;
	Point<int> pos_start(start.x(), 0);
	Point<int> pos_end(start.x(), 0);
	bool scanning = false;

	for (int y = start.y(); y <= end.y(); y++) {
		auto& c = img.at<cv::Vec3b>(y, start.x());

		if (c[0] >= config.BarColorMin.b && c[1] >= config.BarColorMin.g && c[2] >= config.BarColorMin.r &&
			c[0] <= config.BarColorMax.b && c[1] <= config.BarColorMax.g && c[2] <= config.BarColorMax.r) {
			std::call_once(once, [&] {
				pos_start.y(y);
			});
			pos_end.y(y);
			scanning = true;
		}
		else if (scanning)
			break;
	}

	return {
		pos_start,
		pos_end
	};
}

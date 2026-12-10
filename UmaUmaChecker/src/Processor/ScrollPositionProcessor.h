#pragma once

#include <vector>

#include "Point.h"
#include "Range.h"
#include "Config/SkillImageCombinerConfig.h"

namespace cv {
	class Mat;
}

class ScrollPositionProcessor
{
public:
	ScrollPositionProcessor(const cv::Mat& img, const SkillImageCombinerConfig& config);
	~ScrollPositionProcessor();

	bool IsValid() const;
	int GetPos() const;
	int GetTotalLength() const;
	int GetBarLength() const;
	int GetBarLengthRatio() const;
	bool IsBegin() const;
	bool IsEnd() const;

private:
	void DetectScrollbar(const cv::Mat& img);

	std::vector<Point<int>> GetMargin(const cv::Mat& img);
	std::vector<Point<int>> GetScrollBar(const cv::Mat& img, const Point<int>& start, const Point<int>& end);
	
private:
	const SkillImageCombinerConfig& config;
	bool valid;

	Point<int> ScrollStart;
	Point<int> ScrollEnd;

	Range<Point<int>> ScrollRange;
	Range<Point<int>> BarRange;
};


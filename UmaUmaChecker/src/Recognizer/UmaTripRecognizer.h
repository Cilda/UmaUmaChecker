#pragma once

#include <string>

#include <opencv2/opencv.hpp>

class RecognizerConfig;

class UmaTripRecognizer
{
public:
	UmaTripRecognizer(const RecognizerConfig& config);
	virtual ~UmaTripRecognizer();

	bool Detect(cv::Mat& src, std::vector<std::wstring>& vec);

	bool IsDialog(cv::Mat& src);

private:
	const RecognizerConfig& config;
};


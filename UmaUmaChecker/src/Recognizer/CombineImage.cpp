#include "CombineImage.h"

#include <Windows.h>
#include <gdiplus.h>

#include <numeric>
#include <opencv2/core/types_c.h>
#include <wx/imagbmp.h>

#include "Config/Config.h"
#include"Utils/utility.h"
#include "Log/Log.h"

#include "Capture/UmaWindowCapture.h"
#include "Processor/ScrollPositionProcessor.h"
#include "Images/ImageTemplateMatcher.h"

#undef RGB


cv::Mat BitmapToCvMat(Gdiplus::Bitmap* image)
{
	assert(image->GetPixelFormat() == PixelFormat24bppRGB);
	Gdiplus::Rect rect(0, 0, image->GetWidth(), image->GetHeight());
	Gdiplus::BitmapData data;
	image->LockBits(&rect, Gdiplus::ImageLockMode::ImageLockModeRead, image->GetPixelFormat(), &data);

	cv::Mat mat = cv::Mat(image->GetHeight(), image->GetWidth(), CV_8UC3, data.Scan0, data.Stride);

	image->UnlockBits(&data);
	return mat;
}


CombineImage::CombineImage() :
	skillConfig(Config::GetInstance()->SkillImageCombiner),
	IsCapture(false), BarLength(0), CurrentScrollPos(0), msec(0)
{
}

CombineImage::~CombineImage()
{
	if (IsCapture) EndCapture();
}

void CombineImage::StartCapture()
{
	if (IsCapture) return;

	IsCapture = true;
	IsScanStarted = false;
	IsFirstScan = true;
	CurrentScrollPos = -1;
	DetectedY = -1;
	IsManualStop = false;
	RecognizePoint = cv::Point();
	IsSavedImage = false;

	TemplateImage = cv::Mat();
	PrevImage = cv::Mat();
	Images.clear();
	DetectedYLines.clear();
	BarLength = 0;
	Error = L"";

	LOG_DEBUG << L"[" << __FUNCTION__ << L"] ウマ娘詳細結合開始";

	while (IsCapture) {
		auto start = std::chrono::system_clock::now();
		Capture();
		auto end = std::chrono::system_clock::now();
		int progress_msec = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

		if (16 - progress_msec > 0) Sleep(16 - progress_msec);

		msec = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - start).count();
	}

	LOG_DEBUG << L"["<< __FUNCTION__ << L"] ウマ娘詳細結合終了";

	IsCapture = false;
	TemplateImage = cv::Mat();
	PrevImage = cv::Mat();
	Images.clear();
	DetectedYLines.clear();
}

void CombineImage::EndCapture()
{
	if (!IsCapture) return;

	IsManualStop = true;
	//_EndCapture();

	LOG_DEBUG << L"[" << __FUNCTION__ << L"] 結合停止";
}

bool CombineImage::Combine()
{
	LOG_DEBUG << L"[" << __FUNCTION__ << L"] 結合数=" << Images.size();

	if (Images.size() == 0) return false;
	
	cv::Mat concat;

	status = Combining;

	for (int i = 0; i < Images.size(); i++) {
		auto& info = DetectedYLines[i];

		if (i == 0) {
			cv::vconcat(cv::Mat(Images[i], cv::Rect(0, 0, Images[i].size().width, info.NextDetectedY)), concat);
		}
		else {
			cv::vconcat(concat, cv::Mat(Images[i], cv::Rect(0, info.StartY, Images[i].size().width, info.NextDetectedY != -1 ? info.NextDetectedY - info.StartY : Images[i].size().height - info.StartY)), concat);
		}
	}

	if (!concat.empty()) {
		Config* config = Config::GetInstance();

		std::wstring directory = config->ScreenshotSavePath + L"\\";
		if (config->ScreenshotSavePath.empty()) {
			directory = utility::GetExeDirectory() + L"\\Screenshots\\";
		}

		std::wstring filename = L"combine_" + utility::GetDateTimeString();
		std::wstring savename = directory + filename + config->GetImageExtension();

		cv::cvtColor(concat, concat, cv::COLOR_BGR2RGB);
		IplImage img = cvIplImage(concat);
		wxImage img1 = wxImage(img.width, img.height, (unsigned char*)img.imageData, true);
		IsSavedImage = true;
		return img1.SaveFile(savename.c_str(), config->GetImageMimeType());
	}

	return false;
}

void CombineImage::_EndCapture(const std::wstring& error)
{
	if (!IsCapture) return;

	Error = error;
	IsCapture = false;
	status = Stop;
}

void CombineImage::Capture()
{
	if (!IsCapture) return;

	Gdiplus::Bitmap* image = UmaWindowCapture::ScreenShot();
	if (!image) {
		LOG_DEBUG << L"[" << __FUNCTION__ << L"] 停止, !image";
		_EndCapture();
		return;
	}

	cv::Mat mat = BitmapToCvMat(image);

	ProcessDetection(mat);

	delete image;
}

void CombineImage::ProcessDetection(const cv::Mat& mat)
{
	ScrollPositionProcessor scroll(mat, skillConfig);

	if (BarLength == 0 && scroll.GetBarLength() > 0) BarLength = scroll.GetBarLength();

	if (!IsScanStarted) {
		if (!scroll.IsValid()) {
			LOG_DEBUG << L"[" << __FUNCTION__ << L"] 停止, !scroll.IsValid()";
			_EndCapture(L"スクロールバーを検出できませんでした。");
			return;
		}
		else if (scroll.IsBegin()) {
			IsScanStarted = true;
			status = Scanning;
		}
		else if (!scroll.IsBegin()) {
			status = WaitForMovingScrollbarOnTop;
		}
	}

	if (!PrevImage.empty() && (PrevImage.size().width != mat.size().width || PrevImage.size().height != mat.size().height)) {
		LOG_DEBUG << L"[" << __FUNCTION__ << L"] 停止, !PrevImage.empty() && (PrevImage.size().width != mat.size().width || PrevImage.size().height != mat.size().height)";
		_EndCapture(L"ウィンドウサイズが変更されました。");
		return;
	}
	else if (BarLength > 0 && std::abs(BarLength - scroll.GetBarLength()) > 1) {
		if (IsManualStop) {
			LOG_DEBUG << L"[" << __FUNCTION__ << L"] 停止, BarLength > 0 && std::abs(BarLength - scroll.GetBarLength()) > 1) && IsManualStop";
			_EndCapture(L"スクロールバーの大きさが変わっています。");
		}
		return;
	}

	if (RecognizePoint.x == 0 && RecognizePoint.y == 0) {
		RecognizePoint.x = skillConfig.SkillListStartCoord.x * mat.size().width;
		RecognizePoint.y = std::round(skillConfig.SkillListStartCoord.y * mat.size().height);
	}

	if (IsScanStarted) {
		bool IsLast = scroll.IsEnd() || IsManualStop;

		// テンプレートマッチを行う画像がある場合
		if (!TemplateImage.empty() && (IsLast || scroll.GetPos() > CurrentScrollPos)) {
			cv::Mat result;
			cv::Point MaxPt;
			double MaxVal = 0;

			cv::Mat gray, grayTemp;
			cv::cvtColor(mat, gray, cv::COLOR_BGR2GRAY);
			cv::cvtColor(TemplateImage, grayTemp, cv::COLOR_BGR2GRAY);

			cv::matchTemplate(gray, grayTemp, result, cv::TM_CCOEFF_NORMED);
			cv::minMaxLoc(result, NULL, &MaxVal, NULL, &MaxPt);

			double RoundedMaxVal = std::round(MaxVal * 100.0) / 100.0;

			LOG_DEBUG << L"[" << __FUNCTION__ << L"] matchTemplate結果: MaxVal=" << MaxVal << L", RoundedMaxVal=" << RoundedMaxVal << L", IsLast=" << IsLast << L", IsOutOfRange=" << (MaxPt.y < RecognizePoint.y);

			// 検出されなかったとき
			if (IsLast || RoundedMaxVal < skillConfig.SkillDetectThreshold || MaxPt.y < RecognizePoint.y) {
				if (IsLast || DetectedY != -1) {
					Images.push_back(IsLast ? mat.clone() : PrevImage);
					DetectedYLines.emplace_back(IsLast ? MaxPt.y : DetectedY, -1);
					// スクロールバーが途中かつ手動停止でない場合は次のマッチさせる画像を取得
					if (!IsLast) {
						int y = GetTemplateImage(PrevImage, TemplateImage);
						if (y != -1) {
							DetectedYLines.back().NextDetectedY = y;
							DetectedY = -1;
						}
					}
					else {
						_EndCapture();
						Combine();
					}
				}
			}
			else {
				if (DetectedY == -1 || MaxPt.y < DetectedY) {
					DetectedY = MaxPt.y;
				}
			}

			PrevImage = mat.clone();
			CurrentScrollPos = scroll.GetPos();
		}
		else if (TemplateImage.empty()) {
			int y = GetTemplateImage(mat, TemplateImage);
			if (y != -1) {
				if (IsFirstScan) {
					Images.push_back(mat.clone());
					DetectedYLines.emplace_back(0, y);
					IsFirstScan = false;
					CurrentScrollPos = scroll.GetPos();
					PrevImage = mat.clone();
				}
			}
		}
	}

	if (IsManualStop) {
		LOG_DEBUG << L"[" << __FUNCTION__ << L"] 停止, IsManualStop";
		_EndCapture();
	}
}

int CombineImage::GetTemplateImage(const cv::Mat& mat, cv::Mat& cut)
{
	cv::Mat bin;

	cv::inRange(mat,
		cv::Scalar(skillConfig.TemplateBackgroundColor.b, skillConfig.TemplateBackgroundColor.g, skillConfig.TemplateBackgroundColor.r),
		cv::Scalar(skillConfig.TemplateBackgroundColor.b, skillConfig.TemplateBackgroundColor.g, skillConfig.TemplateBackgroundColor.r),
		bin);

	cv::Rect rect(
		skillConfig.SkillListStartCoord.x * mat.size().width, std::round(skillConfig.SkillListStartCoord.y * mat.size().height),
		skillConfig.SkillListWidthRatio * mat.size().width, std::round(skillConfig.SkillListHeightRatio * mat.size().height)
	);

	int y = rect.y + rect.height;
	int start_y = y;
	int end_y;
	int count = 0;

	do {
		end_y = start_y;

		UINT8 last_color = bin.at<UINT8>(y, rect.x + rect.width / 4);
		if (last_color == 0) {
			while (y >= 0 && bin.at<UINT8>(y, rect.x + rect.width / 4) == 0) y--;
		}
		else {
			while (y >= 0 && bin.at<UINT8>(y, rect.x + rect.width / 4) == 255) y--;
			end_y = y;
			while (y >= 0 && bin.at<UINT8>(y, rect.x + rect.width / 4) == 0) y--;
		}

		if (y < 0) {
			cut = cv::Mat();
			return -1;
		}

		start_y = y;
		count++;
	} while (end_y - start_y <= skillConfig.MinimumTemplateBandHeight && count <= 1);

	

	// スクロールバーは除外したい
	cut = cv::Mat(mat, cv::Rect(rect.x, start_y + 1, rect.width - ((rect.x + rect.width) - (int)(skillConfig.SkillListRightEdgeRatio * mat.size().width) + 1), end_y - start_y)).clone();

	return start_y;
}

void CombineImage::CutRecognizeRange(const cv::Mat& mat, cv::Mat& out)
{
	out = cv::Mat(mat, cv::Rect(
		skillConfig.SkillListStartCoord.x * mat.size().width, std::round(skillConfig.SkillListStartCoord.y * mat.size().height),
		skillConfig.SkillListWidthRatio * mat.size().width, std::round(skillConfig.RecognitionRegionHeightRatio * mat.size().height)
	));
}

void CombineImage::CutScrollbar(const cv::Mat& src, cv::Mat& out)
{
	out = cv::Mat(src, cv::Rect(
		skillConfig.ScrollbarCropStartCoord.x * src.size().width, std::round(skillConfig.ScrollbarCropStartCoord.y * src.size().height),
		skillConfig.ScrollbarCropWidthRatio * src.size().width, std::round(skillConfig.ScrollbarCropHeightRatio * src.size().height) + 1
	));
}

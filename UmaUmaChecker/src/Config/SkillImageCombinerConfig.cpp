#include "SkillImageCombinerConfig.h"

#include <fstream>

#include <nlohmann/json.hpp>

using json = nlohmann::json;


SkillImageCombinerConfig::SkillImageCombinerConfig()
{
	ScrollbarThreshold = 0.01;
	ScrollbarScanLineStart.x = 0.967;
	ScrollbarScanLineStart.y = 0.4519;
	ScrollbarScanLineEnd.x = 0.967;
	ScrollbarScanLineEnd.y = 0.92;
	ScanMinCoord.x = 0.02452;
	ScanMinCoord.y = 0.46235;

	ScrollColorMin.r = 123;
	ScrollColorMin.g = 121;
	ScrollColorMin.b = 140;
	ScrollColorMax.r = 211;
	ScrollColorMax.g = 210;
	ScrollColorMax.b = 217;
	BarColorMin.r = 123;
	BarColorMin.g = 121;
	BarColorMin.b = 140;
	BarColorMax.r = 210;
	BarColorMax.g = 210;
	BarColorMax.b = 210;
	TemplateBackgroundColor.r = 242;
	TemplateBackgroundColor.g = 243;
	TemplateBackgroundColor.b = 242;

	SkillListStartCoord.x = 0.02452830188679245283018867924528;
	SkillListStartCoord.y = 0.46235418875927889713679745493107;
	SkillListWidthRatio = 0.95283018867924528301886792;
	SkillListHeightRatio = 0.40402969247083775185577942735949;
	SkillListRightEdgeRatio = 0.96544276457883369330453563714903;
	MinimumTemplateBandHeight = 10;
	RecognitionRegionHeightRatio = 0.40827147401908801696712619300106;
	ScrollbarCropStartCoord.x = 0.96544276457883369330453563714903;
	ScrollbarCropStartCoord.y = 0.47515151515151515151515151515152;
	ScrollbarCropWidthRatio = 0.00862068965517241379310344827586;
	ScrollbarCropHeightRatio = 0.38125;
	SkillDetectThreshold = 0.90;
}

SkillImageCombinerConfig::~SkillImageCombinerConfig()
{
}

void SkillImageCombinerConfig::Load(const std::filesystem::path& path)
{
	try {
		std::ifstream input(path);
		json config = json::parse(input, nullptr, false);
		if (config.is_discarded()) config = json(json::value_t::object);

		if (config.is_discarded() || !config.is_object()) return;

		const json scrollbar = config.value("ScrollbarInfo", json::object());
		ScrollbarThreshold = scrollbar.value("Threshold", ScrollbarThreshold);
		auto scanLine = scrollbar.value("ScanLine", json::array());
		if (scanLine.is_array() && scanLine.size() >= 2) {
			ScrollbarScanLineStart = scanLine[0].get<Coord>();
			ScrollbarScanLineEnd = scanLine[1].get<Coord>();
		}
		if (scrollbar.contains("ScanMinCoord")) ScanMinCoord = scrollbar["ScanMinCoord"].get<Coord>();
		if (scrollbar.contains("ScrollColorRange")) {
			ScrollColorMin = scrollbar["ScrollColorRange"]["min"].get<Color>();
			ScrollColorMax = scrollbar["ScrollColorRange"]["max"].get<Color>();
		}
		if (scrollbar.contains("BarColorRange")) {
			BarColorMin = scrollbar["BarColorRange"]["min"].get<Color>();
			BarColorMax = scrollbar["BarColorRange"]["max"].get<Color>();
		}
		if (config.contains("TemplateBackgroundColor")) TemplateBackgroundColor = config["TemplateBackgroundColor"].get<Color>();
		if (config.contains("SkillListStartPoint")) SkillListStartCoord = config["SkillListStartPoint"].get<Coord>();
		SkillListWidthRatio = config.value("SkillListWidthRatio", SkillListWidthRatio);
		SkillListHeightRatio = config.value("SkillListHeightRatio", SkillListHeightRatio);
		SkillListRightEdgeRatio = config.value("SkillListRightEdgeRatio", SkillListRightEdgeRatio);
		MinimumTemplateBandHeight = config.value("MinimumTemplateBandHeight", MinimumTemplateBandHeight);
		RecognitionRegionHeightRatio = config.value("RecognitionRegionHeightRatio", RecognitionRegionHeightRatio);
		if (config.contains("ScrollbarCrop")) {
			const json scrollbarCrop = config["ScrollbarCrop"];
			if (scrollbarCrop.contains("StartPoint")) ScrollbarCropStartCoord = scrollbarCrop["StartPoint"].get<Coord>();
			ScrollbarCropWidthRatio = scrollbarCrop.value("WidthRatio", ScrollbarCropWidthRatio);
			ScrollbarCropHeightRatio = scrollbarCrop.value("HeightRatio", ScrollbarCropHeightRatio);
		}
		SkillDetectThreshold = config.value("SkillDetectThreshold", SkillDetectThreshold);
	}
	catch (json::exception& ex) {
	}
}

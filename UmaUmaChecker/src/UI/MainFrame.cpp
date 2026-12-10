#include <winsock2.h>
#include <Windows.h>
#include <gdiplus.h>

#include "MainFrame.h"

#include <sstream>
#include <fstream>
#include <regex>
#include <nlohmann/json.hpp>

#include <wx/msgdlg.h>
#include <wx/dcclient.h>
#include <wx/log.h>

#include "System/SystemUsage.h"
#include "Utils/utility.h"

#include "UI/Dialogs/SettingDialog.h"
#include "UI/Dialogs/AboutDialog.h"
#include "GrandLiveMusicListFrame.h"
#include "DebugFrame.h"
#include "DebugImageCombineFrame.h"

#include "Theme/StdRenderer.h"
#include "Theme/DarkThemeRenderer.h"

#include "Log/Log.h"
#include "Capture/UmaWindowCapture.h"

#pragma comment(lib, "gdiplus.lib")

#define IDM_ALWAYSONTOP 10000

using json = nlohmann::json;


MainFrame::MainFrame(wxWindow* parent, const wxPoint& pos, const wxSize& size, long style) : ThemedWindowWrapper<wxFrame>(parent, wxID_ANY, app_title, pos, size, style), umaMgr(new Uma(this)), m_PreviewWindow(NULL)
{
	Config* config = Config::GetInstance();

	this->SetIcon(wxICON(AppIcon));
	this->SetFont(wxFont(config->FontSize, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL, false, config->FontName));
	this->SetDoubleBuffered(true);
	if (config->AlwaysOnTop) {
		this->SetWindowStyleFlag(this->GetWindowStyleFlag() | wxSTAY_ON_TOP);
	}

	AddToSystemMenu();

	ChangeTheme();

	wxBoxSizer* bSizerTop = new wxBoxSizer(wxVERTICAL);
	wxBoxSizer* bSizerButtons = new wxBoxSizer(wxHORIZONTAL);
	{
		m_toggleBtnStart = new ThemedButtonWrapper<wxToggleButton>(this, wxID_ANY, _("Start"), wxDefaultPosition, wxDefaultSize, 0);
		bSizerButtons->Add(m_toggleBtnStart, 0, wxALL, 5);

		m_buttonScreenshot = new ThemedButtonWrapper<wxBitmapButton>(this, wxID_ANY, wxIcon(wxT("ScreenShot"), wxBITMAP_TYPE_ICO_RESOURCE, 16, 16));
		m_buttonScreenshot->SetToolTip(_("Capture the Umamusume window.\nRight-click to open the save location."));
		bSizerButtons->Add(m_buttonScreenshot, wxSizerFlags().Proportion(0).Border(wxALL & ~wxRIGHT, 5));

		m_buttonCombine = new ThemedButtonWrapper<wxBitmapButton>(this, wxID_ANY, wxIcon(wxT("StartRecord"), wxBITMAP_TYPE_ICO_RESOURCE, 16, 16));
		m_buttonCombine->SetToolTip(_("Combine the Umamusume skill tab into a single image."));
		bSizerButtons->Add(m_buttonCombine, wxSizerFlags().Proportion(0).Border(wxALL & ~wxLEFT, 5));

		m_buttonPreview = new ThemedButtonWrapper<wxButton>(this, wxID_ANY, _("Preview"), wxDefaultPosition, wxDefaultSize, 0);
		bSizerButtons->Add(m_buttonPreview, wxSizerFlags().Proportion(0).Border(wxALL, 5));

		m_buttonSetting = new ThemedButtonWrapper<wxButton>(this, wxID_ANY, _("Settings"), wxDefaultPosition, wxDefaultSize, 0);
		bSizerButtons->Add(m_buttonSetting, wxSizerFlags().Proportion(0).Border(wxALL, 5));

		m_buttonAbout = new ThemedButtonWrapper<wxButton>(this, wxID_ANY, _("About"), wxDefaultPosition, wxDefaultSize, 0);
		bSizerButtons->Add(m_buttonAbout, wxSizerFlags().Proportion(0).Border(wxALL, 5));
	}
	bSizerTop->Add(bSizerButtons, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM, 5).Proportion(0));

	wxFlexGridSizer* sizerEventInfo = new wxFlexGridSizer(2, 2, 9, 9);
	{
		// 育成ウマ娘
		m_staticTextCharaName = new ThemedWrapper<wxStaticText>(this, wxID_ANY, _("Umamusume in training"));
		m_staticTextCharaName->Wrap(-1);
		sizerEventInfo->Add(m_staticTextCharaName, 0, wxALIGN_CENTER_VERTICAL);

		m_comboBoxUma = new ThemedComboBoxWrapper<DisabledComboBox>(this, wxID_ANY);
		sizerEventInfo->Add(m_comboBoxUma, 1, wxEXPAND);

		// イベント名
		m_staticTextEventName = new ThemedWrapper<wxStaticText>(this, wxID_ANY, _("Event Name"));
		m_staticTextEventName->Wrap(-1);
		sizerEventInfo->Add(m_staticTextEventName, 0, wxALIGN_CENTER_VERTICAL);

		m_textCtrlEventSource = new ThemedEditWrapper<wxTextCtrl>(this, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_READONLY);
		sizerEventInfo->Add(m_textCtrlEventSource, 1, wxEXPAND);
		sizerEventInfo->AddGrowableCol(1, 1);
	}
	bSizerTop->Add(sizerEventInfo, wxSizerFlags().Proportion(0).Expand().Border(wxLEFT | wxRIGHT, 15));

	// 選択肢
	wxStaticBoxSizer* sbSizerOptions = new wxStaticBoxSizer(new ThemedWrapper<wxStaticBox>(this, wxID_ANY, _("Choices")), wxVERTICAL);
	{
		std::vector<wxColour> bgColors = {
			wxColour(200, 255, 150),
			wxColour(255, 240, 140),
			wxColour(255, 200, 200),
			wxColour(106, 227, 255),
			wxColour(182, 193, 255),
			wxColour(231, 183, 255),
		};
		wxBoxSizer* sbOptionSizer = new wxBoxSizer(wxVERTICAL);

		for (int i = 0; i < EventOptionCount; i++) {
			wxBoxSizer* bSizerOption1 = new wxBoxSizer(wxHORIZONTAL);

			// 選択肢名
			wxTextCtrl* TitleCtrl = new wxTextCtrl(sbSizerOptions->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_READONLY);
			if (i < bgColors.size()) TitleCtrl->SetBackgroundColour(bgColors[i]);
			else TitleCtrl->SetBackgroundColour(*wxWHITE);
			bSizerOption1->Add(TitleCtrl, wxSizerFlags().Border(wxALL, 5).Proportion(2));

			// 効果
			wxUmaTextCtrl* OptionCtrl = new ThemedEditWrapper<wxUmaTextCtrl>(sbSizerOptions->GetStaticBox(), config->OptionMaxLine);
			bSizerOption1->Add(OptionCtrl, wxSizerFlags().Expand().Border(wxALL, 5).Proportion(3));

			sbOptionSizer->Add(bSizerOption1, wxSizerFlags().Expand().Proportion(1));

			m_textCtrlEventTitles.push_back(TitleCtrl);
			m_textCtrlEventOptions.push_back(OptionCtrl);
		}

		sbSizerOptions->Add(sbOptionSizer, wxSizerFlags().Expand().Proportion(1));
	}
	bSizerTop->Add(sbSizerOptions, 1, wxEXPAND | wxALL, 5);

	//
	//sbSizerOptions->Fit(this);

	m_statusBar = new wxStatusBar(this, wxID_ANY);
	int widths[] = { -2, -3, -4 };
	m_statusBar->SetFieldsCount(3, widths);
	m_statusBar->PushStatusText(wxT("CPU: 100.0%"), 0);
	m_statusBar->PushStatusText(wxT("MEM: 0.0 MB"), 1);
	m_statusBar->PushStatusText(_("Umamusume: Not detected"), 2);
	if (!config->IsShowStatusBar) m_statusBar->Hide();
	this->SetStatusBar(m_statusBar);

	m_comboPopup = new wxComboBoxPopup(this);

	this->SetSizerAndFit(bSizerTop);
	this->Centre(wxBOTH);

	this->SetSizeHints(wxSize(-1, this->GetSize().y), wxSize(-1, this->GetSize().y));
	this->SetSize(config->WindowWidth, this->GetSize().y);

	// イベントバインド
	this->Bind(wxEVT_CLOSE_WINDOW, &MainFrame::OnClose, this);
	m_toggleBtnStart->Bind(wxEVT_COMMAND_TOGGLEBUTTON_CLICKED, &MainFrame::OnClickStart, this);
	m_buttonScreenshot->Bind(wxEVT_COMMAND_BUTTON_CLICKED, &MainFrame::OnClickScreenShot, this);
	m_buttonScreenshot->Bind(wxEVT_RIGHT_DOWN, &MainFrame::OnRightClickScreenShot, this);
	m_buttonCombine->Bind(wxEVT_COMMAND_BUTTON_CLICKED, &MainFrame::OnClickCombine, this);
	m_buttonPreview->Bind(wxEVT_COMMAND_BUTTON_CLICKED, &MainFrame::OnClickPreview, this);
	m_buttonSetting->Bind(wxEVT_COMMAND_BUTTON_CLICKED, &MainFrame::OnClickSetting, this);
	m_comboBoxUma->Bind(wxEVT_COMMAND_COMBOBOX_SELECTED, &MainFrame::OnSelectedUma, this);
	for (int i = 0; i < EventOptionCount; i++) {
		m_textCtrlEventOptions[i]->Bind(wxEVT_ENTER_WINDOW, &MainFrame::OnEnterControl, this);
		m_textCtrlEventOptions[i]->Bind(wxEVT_LEAVE_WINDOW, &MainFrame::OnLeaveControl, this);
	}
	this->Bind(wxEVT_THREAD, &MainFrame::OnUmaThreadEvent, this);
	m_buttonAbout->Bind(wxEVT_COMMAND_BUTTON_CLICKED, &MainFrame::OnClickAbout, this);
	timer.Bind(wxEVT_TIMER, &MainFrame::OnTimer, this);
	this->Bind(wxEVT_DPI_CHANGED, &MainFrame::OnDPIChanged, this);

	// コンボボックスポップアップ用
	m_comboBoxUma->Bind(wxEVT_COMMAND_TEXT_UPDATED, &MainFrame::OnComboTextUpdate, this);
	m_comboPopup->Bind(wxEVT_HIDE, &MainFrame::OnSelectedListBoxItem, this);
	m_comboBoxUma->Bind(wxEVT_KEY_DOWN, &MainFrame::OnComboKeyDown, this);
	CombineTimer.Bind(wxEVT_TIMER, &MainFrame::OnCombineTimer, this);

	Bind(wxEVT_COMMAND_COMBINETHREAD_COMPLETED, &MainFrame::OnCombineThreadCompleted, this);
	Bind(wxEVT_COMMAND_COMBINETHREAD_COMBINE_STARTED, &MainFrame::OnCombineThreadStarted, this);
	Bind(wxEVT_COMMAND_COMBINETHREAD_COMBINE_WAIT, &MainFrame::OnCombineThredWait, this);

	if (config->WindowX != 0 || config->WindowY != 0) {
		this->Move(config->WindowX, config->WindowY);
	}

	if (config->IsShowStatusBar) timer.Start(1000);

	Init();
}

MainFrame::~MainFrame()
{
	Config* config = Config::GetInstance();
	int x, y;

	GetPosition(&x, &y);

	config->WindowX = x;
	config->WindowY = y;
	config->WindowWidth = GetSize().x;

	delete umaMgr;
}

void MainFrame::Init()
{
	umaMgr->Init();

	int r = 1;

	SetTrainingCharaComboBox();

#ifdef _DEBUG
	new wxLogWindow(this, wxT("ログ"));
	DebugFrame* debug = new DebugFrame(this);
	debug->Show();

	DebugImageCombineFrame* debug2 = new DebugImageCombineFrame(this);
	debug2->Show();
#endif

	if (Config::GetInstance()->EnabledAutoStartOnStartup) {
		umaMgr->Start();
		m_toggleBtnStart->SetValue(true);
		m_toggleBtnStart->SetLabelText(_("Stop"));
	}
}

void MainFrame::AddToSystemMenu()
{
	HMENU hMenu = GetSystemMenu(GetHWND(), FALSE);

	AppendMenu(hMenu, MF_SEPARATOR, 0, TEXT(""));
	AppendMenu(hMenu, MF_STRING | (Config::GetInstance()->AlwaysOnTop ? MFS_CHECKED : MFS_UNCHECKED), IDM_ALWAYSONTOP, _("Always on top"));
	DrawMenuBar(GetHWND());
}

void MainFrame::OnClose(wxCloseEvent& event)
{
	if (m_combineThread && m_combineThread->IsRunning()) {
		wxMessageBox(_("Please stop combining images before exiting."), _("Error"), wxICON_ERROR);
		return;
	}

	if (m_combineThread) {
		m_combineThread->Delete();
		m_combineThread = nullptr;
	}

	Destroy();
}

void MainFrame::OnClickStart(wxCommandEvent& event)
{
	if (!m_toggleBtnStart->GetValue()) {
		umaMgr->Stop();
		m_toggleBtnStart->SetLabelText(_("Start"));
	}
	else {
		umaMgr->Start();
		m_toggleBtnStart->SetLabelText(_("Stop"));
	}
}

void MainFrame::OnClickScreenShot(wxCommandEvent& event)
{
	Gdiplus::Bitmap* image = UmaWindowCapture::ScreenShot();
	if (image) {
		CLSID clsid;
		Config* config = Config::GetInstance();

		std::wstring directory = config->ScreenshotSavePath + L"\\";
		if (config->ScreenshotSavePath.empty()) {
			directory = utility::GetExeDirectory() + L"\\Screenshots\\";
		}

		std::wstring filename = L"screenshot_" + utility::GetDateTimeString();
		std::wstring savename = directory + filename + config->GetImageExtension();

		utility::GetEncoderClsid(config->GetImageMimeType().c_str(), &clsid);

		Gdiplus::EncoderParameters encoderParameters;
		ULONG quality = 100;

		encoderParameters.Count = 1;
		encoderParameters.Parameter[0].Guid = Gdiplus::EncoderQuality;
		encoderParameters.Parameter[0].Type = Gdiplus::EncoderParameterValueTypeLong;
		encoderParameters.Parameter[0].NumberOfValues = 1;
		encoderParameters.Parameter[0].Value = &quality;

		if (image->Save(savename.c_str(), &clsid, &encoderParameters) != Gdiplus::Ok) {
			wxMessageBox(_("Failed to save image."), _("UmaUmaChecker"), wxICON_ERROR);
		}

		delete image;
	}
	else {
		wxMessageBox(_("The Umamusume window was not found."), _("UmaUmaChecker"), wxICON_ERROR);
	}
}

void MainFrame::OnRightClickScreenShot(wxMouseEvent& event)
{
	auto config = Config::GetInstance();
	wxString command = wxString::Format(wxT("explorer /root,%s"), config->ScreenshotSavePath.empty() ? utility::GetExeDirectory() + L"\\screenshots" : config->ScreenshotSavePath);
	wxExecute(command, wxEXEC_ASYNC, NULL);
}

void MainFrame::OnClickCombine(wxCommandEvent& event)
{
	if (!UmaWindowCapture::GetUmaWindow()) {
		wxMessageBox(_("The Umamusume window was not found."), app_name, wxICON_ERROR);
		return;
	}

	if (!m_combineThread) {
		m_combineThread = new CombineThread(this);

		if (m_combineThread->Run() != wxTHREAD_NO_ERROR) {
			return;
		}
	}
	else {
		if (m_combineThread->IsRunning()) {
			m_combineThread->Delete();
		}
	}
}

void MainFrame::OnClickPreview(wxCommandEvent& event)
{
	if (m_PreviewWindow && m_PreviewWindow->IsShown()) return;

	if (!m_PreviewWindow) {
		m_PreviewWindow = new PreviewFrame(this);
		m_PreviewWindow->Bind(DROP_IMAGE, &MainFrame::OnPreviewDragFile, this);
	}

	wxPoint pos = this->GetPosition();
	wxSize size = this->GetSize();

	m_PreviewWindow->SetPosition(wxPoint(pos.x + size.x, pos.y));
	m_PreviewWindow->Show();
}

void MainFrame::OnClickSetting(wxCommandEvent& event)
{
	Config* config = Config::GetInstance();
	const bool characterNameAfterAlias = config->CharacterNameAfterAlias;
	const wxString selectedCharacterText = m_comboBoxUma->GetValue();
	const std::wstring selectedCharacter = GetTrainingCharacterName(selectedCharacterText.ToStdWstring());

	SettingDialog frame(this, config);
	if (frame.ShowModal() == 1) {
		if (!config->IsShowStatusBar) {
			timer.Stop();
			m_statusBar->Hide();
		}
		else if (!timer.IsRunning()) {
			m_statusBar->Show();
			PositionStatusBar();
			timer.Start(1000);
		}

		/*
		if (config->EnableDebug) {
			if (!m_DebugFrame) {
				m_DebugFrame = new DebugFrame(this);
				m_DebugFrame->Show();
			}
		}
		else {
			if (m_DebugFrame) {
				delete m_DebugFrame;
				m_DebugFrame = NULL;
			}
		}
		*/

		ChangeTheme();

		this->SetSizeHints(wxSize(this->GetSize().x, -1), wxDefaultSize);

		SetFontAllChildren(this, wxFont(config->FontSize, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL, false, config->FontName));
		for (auto ctrl : m_textCtrlEventOptions) {
			ctrl->SetHeightByLine(config->OptionMaxLine);
		}

		Fit();
		Layout();
		Refresh();

		this->SetSizeHints(wxSize(-1, this->GetSize().y), wxSize(-1, this->GetSize().y));

		if (characterNameAfterAlias != config->CharacterNameAfterAlias) {
			m_comboBoxUma->Clear();
			SetTrainingCharaComboBox();
			if (!selectedCharacter.empty()) {
				m_comboBoxUma->SetStringSelection(GetTrainingCharacterDisplayName(selectedCharacter));
				umaMgr->SetTrainingCharacter(selectedCharacter);
			}
			else {
				m_comboBoxUma->SetValue(selectedCharacterText);
			}
		}
	}

	if (frame.IsUpdated()) {
		const std::wstring selectedCharacter = GetTrainingCharacterName(m_comboBoxUma->GetStringSelection().ToStdWstring());
		m_comboBoxUma->Clear();
		umaMgr->Reload();
		SetTrainingCharaComboBox();

		if (!selectedCharacter.empty()) {
			if (umaMgr->SetTrainingCharacter(selectedCharacter)) {
				m_comboBoxUma->SetStringSelection(GetTrainingCharacterDisplayName(selectedCharacter));
			}
		}
	}
}

void MainFrame::OnSelectedUma(wxCommandEvent& event)
{
	const std::wstring name = GetTrainingCharacterName(m_comboBoxUma->GetValue().ToStdWstring());
	if (!umaMgr->SetTrainingCharacter(name)) {
		//m_comboBoxUma->SetSelection(-1);
	}
}

void MainFrame::OnUmaThreadEvent(wxThreadEvent& event)
{
	if (event.GetId() == 1) {
		Uma::UmaThreadData data = event.GetPayload<Uma::UmaThreadData>();

		if (data.event) {
			ChangeEventOptions(data.event.get());

			if (m_PreviewWindow) {
				BITMAP bmp;

				GetObject(data.hBitmap, sizeof(BITMAP), &bmp);
				m_PreviewWindow->SetImage(data.hBitmap, bmp.bmWidth, bmp.bmHeight);
			}
			else {
				DeleteObject(data.hBitmap);
			}
		}
	}
	else if (event.GetId() == 2) {
		LOG_INFO << L"Recognized Training Character: " << event.GetString();

		const std::wstring name = event.GetString().ToStdWstring();
		m_comboBoxUma->SetStringSelection(GetTrainingCharacterDisplayName(name));
		umaMgr->SetTrainingCharacter(name);
	}
}

void MainFrame::OnEnterControl(wxMouseEvent& event)
{
	wxTextCtrl* ctrl = (wxTextCtrl*)event.GetEventObject();
	wxSize clientSize = ctrl->GetClientSize();
	wxSize windowSize = ctrl->GetSize();
	wxString text = ctrl->GetValue();

	if (text.empty()) return;

	wxTextAttr attr = ctrl->GetDefaultStyle();
	wxClientDC dc(ctrl);
	dc.SetFont(attr.GetFont());
	wxSize size = dc.GetMultiLineTextExtent(text);

	int marginWidth = windowSize.x - clientSize.x;
	int marginHeight = windowSize.y - clientSize.y;

	if (size.x > clientSize.x || size.y > clientSize.y) {
		int width = size.x > clientSize.x ? size.x + marginWidth : clientSize.x;
		int height = size.y > clientSize.y ? size.y : clientSize.y;

		wxPoint pos = ctrl->ClientToScreen(wxPoint(-2, -2));
		wxTextPopupCtrl* m_textPopup = new wxTextPopupCtrl(this, wxSize(width + marginWidth, height + marginHeight));
		m_textPopup->Position(pos, wxSize(0, 0));
		m_textPopup->SetSize(wxSize(width + marginWidth, height + marginHeight));
		m_textPopup->SetText(text);
		m_textPopup->Popup();
	}
}

void MainFrame::OnLeaveControl(wxMouseEvent& event)
{
}

void MainFrame::OnClickAbout(wxCommandEvent& event)
{
	AboutDialog dialog(this);
	dialog.ShowModal();
}

void MainFrame::OnPreviewDragFile(wxCommandEvent& event)
{
	if (m_PreviewWindow) {
		const auto& image = m_PreviewWindow->GetImage();

		Gdiplus::Bitmap* gimage = Gdiplus::Bitmap::FromHBITMAP(image.GetHBITMAP(), NULL);
		cv::Mat mat = Uma::BitmapToCvMat(gimage);

		std::shared_ptr<EventSource> EventSrc = umaMgr->DetectEvent(mat);
		if (EventSrc) {
			auto AdjustEvent = umaMgr->AdjustRandomEvent(EventSrc, mat);
			if (AdjustEvent) {
				EventSrc = AdjustEvent;
			}
			ChangeEventOptions(EventSrc.get());
		}
#if _DEBUG
		else {
			EventRoot* root = umaMgr->DetectTrainingCharaName(mat);
			if (root) LOG_DEBUG << L"キャラ認識テスト[" << root->Name << L"]";
		}
#endif

		delete gimage;
	}
}

void MainFrame::OnTimer(wxTimerEvent& event)
{
	auto& usage = SystemUsage::Get();

	double cpu_usage = usage.GetCpuUsage();
	size_t memory_usage = usage.MemoryUsage();

	m_statusBar->SetStatusText(wxString::Format(wxT("CPU: %.1lf%%"), cpu_usage));
	m_statusBar->SetStatusText(wxString::Format(wxT("MEM: %0.1f MB"), memory_usage / 1024.0 / 1024.0), 1);

	RECT rc;

	if (UmaWindowCapture::GetUmaWindow()) {
		::GetClientRect(UmaWindowCapture::GetUmaWindow(), &rc);
		m_statusBar->SetStatusText(wxString::Format(_("Umamusume: %dx%d"), rc.right, rc.bottom), 2);
	}
	else {
		m_statusBar->SetStatusText(_("Umamusume: Not detected"), 2);
	}
}

void MainFrame::OnCombineTimer(wxTimerEvent& event)
{
	/*CombineStatus status = combine.GetStatus();
	switch (status) {
		case Stop:
			break;
		case WaitForMovingScrollbarOnTop:
		case Scanning:
		case Combining:
			if (combine.GetProgressTime() > 0)
				this->SetTitle(wxString::Format(wxT("%s [%d fps]"), app_title, 1000 / combine.GetProgressTime()));
			break;
	}*/
}

void MainFrame::OnCombineThreadCompleted(wxThreadEvent& event)
{
	if (m_combineThread) {
		if (m_combineThread->IsRunning()) m_combineThread->Delete();

		delete m_combineThread;
		m_combineThread = nullptr;
	}

	m_buttonCombine->SetBitmap(wxIcon(wxT("StartRecord"), wxBITMAP_TYPE_ICO_RESOURCE, 16, 16));
	m_buttonCombine->SetToolTip(_("Combine the Umamusume skill tab into a single image."));

	if (!event.GetString().empty()) {
		wxMessageBox(event.GetString(), app_name, wxICON_ERROR);
	}
}

void MainFrame::OnCombineThreadStarted(wxThreadEvent& event)
{
	m_buttonCombine->SetBitmap(wxIcon(wxT("StopRecord"), wxBITMAP_TYPE_ICO_RESOURCE, 16, 16));
	m_buttonCombine->SetToolTip(_("Stop combining images."));
}

void MainFrame::OnCombineThredWait(wxThreadEvent& event)
{
	m_buttonCombine->SetBitmap(wxIcon(wxT("WaitRecord"), wxBITMAP_TYPE_ICO_RESOURCE, 16, 16));
	m_buttonCombine->SetToolTip(_("Stop combining images."));
}

void MainFrame::OnComboTextUpdate(wxCommandEvent& event)
{
	if (m_comboBoxUma->GetCurrentSelection() != wxNOT_FOUND) return;

	if (!event.GetString().empty()) {
		wxString value = event.GetString();

		if (!m_comboPopup->IsShown()) {
			wxPoint pos = m_comboBoxUma->ClientToScreen(wxPoint(0, m_comboBoxUma->GetSize().y));
			m_comboPopup->Position(pos, wxSize(0, 0));
			m_comboPopup->SetSize(wxSize(m_comboBoxUma->GetSize().x, this->FromDIP(100)));
			m_comboPopup->Popup(m_comboPopup);
		}

		m_comboPopup->ClearList();
		for (auto& chara : umaMgr->GetCharacters()) {
			const std::wstring displayName = GetTrainingCharacterDisplayName(chara->Name);
			if (displayName.find(value.ToStdWstring()) != std::wstring::npos) {
				m_comboPopup->AddString(displayName);
			}
		}
	}
	else if (m_comboPopup->IsShown()) {
		m_comboPopup->Hide();
	}
}

void MainFrame::OnSelectedListBoxItem(wxCommandEvent& event)
{
	wxString name = event.GetString();
	m_comboBoxUma->SetStringSelection(name);
	umaMgr->SetTrainingCharacter(GetTrainingCharacterName(m_comboBoxUma->GetValue().ToStdWstring()));
}

void MainFrame::OnComboKeyDown(wxKeyEvent& event)
{
	if (m_comboPopup->IsShown()) {
		if (event.m_keyCode == WXK_UP) {
			int index = m_comboPopup->m_listBox->GetSelection();
			if (index != wxNOT_FOUND) {
				if (index >= 1) {
					m_comboPopup->m_listBox->SetSelection(index - 1);
				}
			}
			else {
				if (m_comboPopup->m_listBox->GetCount() > 0) m_comboPopup->m_listBox->SetSelection(0);
			}
			return;
		}
		else if (event.m_keyCode == WXK_DOWN) {
			int index = m_comboPopup->m_listBox->GetSelection();
			if (index != wxNOT_FOUND) {
				const unsigned int nextIndex = static_cast<unsigned int>(index) + 1;
				if (nextIndex < m_comboPopup->m_listBox->GetCount()) {
					m_comboPopup->m_listBox->SetSelection(static_cast<int>(nextIndex));
				}
			}
			else {
				if (m_comboPopup->m_listBox->GetCount() > 0) m_comboPopup->m_listBox->SetSelection(0);
			}
			return;
		}
		else if (event.m_keyCode == WXK_RETURN) {
			int index = m_comboPopup->m_listBox->GetSelection();
			if (index != wxNOT_FOUND) {
				wxString value = m_comboPopup->m_listBox->GetStringSelection();
				m_comboBoxUma->SetStringSelection(value);
				umaMgr->SetTrainingCharacter(GetTrainingCharacterName(value.ToStdWstring()));
				m_comboPopup->Dismiss();
				return;
			}
		}
	}

	event.Skip();
}

void MainFrame::OnDPIChanged(wxDPIChangedEvent& event)
{
	LOG_INFO << "DPI was changed (NEW DPI -> " << event.GetNewDPI().x << ")";

	this->SetSizeHints(wxSize(this->GetSize().x, -1), wxDefaultSize);

	for (auto ctrl : m_textCtrlEventOptions) {
		ctrl->SetHeightByLine(Config::GetInstance()->OptionMaxLine);
		ctrl->Layout();
	}

	this->Fit();
	this->Layout();

	this->SetSizeHints(wxSize(-1, this->GetSize().y), wxSize(-1, this->GetSize().y));
}

bool MainFrame::MSWTranslateMessage(WXMSG* msg)
{
	if (msg->message == WM_SYSCOMMAND) {
		switch (msg->wParam) {
			case IDM_ALWAYSONTOP: {
				MENUITEMINFO mii;

				ZeroMemory(&mii, sizeof(mii));
				mii.cbSize = sizeof(MENUITEMINFO);
				mii.fMask = MIIM_STATE;

				GetMenuItemInfo(GetSystemMenu(GetHWND(), FALSE), IDM_ALWAYSONTOP, FALSE, &mii);

				if (mii.fState == MFS_CHECKED) {
					this->SetWindowStyleFlag(this->GetWindowStyleFlag() & ~wxSTAY_ON_TOP);
				}
				else {
					this->SetWindowStyleFlag(this->GetWindowStyleFlag() | wxSTAY_ON_TOP);
				}

				mii.fState = mii.fState == MFS_CHECKED ? MFS_UNCHECKED : MFS_CHECKED;
				Config::GetInstance()->AlwaysOnTop = mii.fState == MFS_CHECKED;
				SetMenuItemInfo(GetSystemMenu(GetHWND(), FALSE), IDM_ALWAYSONTOP, FALSE, &mii);

				return true;
			}
		}
	}

	return wxFrame::MSWTranslateMessage(msg);
}

void MainFrame::ChangeEventOptions(EventSource* event)
{
	if (event) {
		Config* config = Config::GetInstance();
		bool bShow = config->IsHideNoneChoise ? false : true;
		if (config->IsHideNoneChoise) {
			for (auto& option : event->Options) {
				if (!option->Title.empty() && option->Title != L"選択肢なし") {
					bShow = true;
					break;
				}
			}
		}

		if (!bShow) return;

		m_textCtrlEventSource->SetValue(event->Name);

		for (int i = 0; i < EventOptionCount; i++) {
			if (i < event->Options.size()) {
				std::wstring skill = GetSkillDescFromOption(event->Options[i]->Effect);

				m_textCtrlEventTitles[i]->SetValue(event->Options[i]->Title);
				if (skill.empty()) m_textCtrlEventOptions[i]->SetValue(event->Options[i]->Effect);
				else m_textCtrlEventOptions[i]->SetValue(event->Options[i]->Effect + L"\n==========================\n" + skill);

				
			}
			else {
				m_textCtrlEventTitles[i]->SetValue(wxT(""));
				m_textCtrlEventOptions[i]->SetValue(wxT(""));
			}
		}
	}
}

std::wstring MainFrame::GetSkillDescFromOption(const std::wstring& option)
{
	auto begin = option.begin();
	auto end = option.end();
	std::wregex regex(L"『(.+?)』");
	std::wsmatch match;
	std::wstring desc;
	std::set<std::wstring> SkillSet;

	while (std::regex_search(begin, end, match, regex)) {
		begin = match[0].second;
		auto name = match[1].str();

		if (SkillSet.find(name) == SkillSet.end() && EventLib.SkillMap.find(name) != EventLib.SkillMap.end()) {
			if (!desc.empty()) desc += L"\n\n";
			desc += L"《" + match[1].str() + L"》\n" + EventLib.SkillMap.at(name);
			SkillSet.insert(name);
		}
	}

	return desc;
}

void MainFrame::ChangeTheme()
{
	auto config = Config::GetInstance();

	switch (config->Theme) {
		case 0:
		default:
			ThemeManager::SetTheme(wxCLASSINFO(StdRenderer));
			break;
		case 1:
			ThemeManager::SetTheme(wxCLASSINFO(DarkThemeRenderer));
			break;
	}
}

void MainFrame::SetTrainingCharaComboBox()
{
	for (const auto& group : umaMgr->GetCharacterGroups()) {
		const int groupIndex = m_comboBoxUma->Append(std::wstring(L"☆") + group.Name);
		if (groupIndex != wxNOT_FOUND) {
			m_comboBoxUma->EnableItem(static_cast<unsigned int>(groupIndex), false);
		}
		for (const auto& character : group.Roots) {
			m_comboBoxUma->Append(GetTrainingCharacterDisplayName(character->Name));
		}
	}
}

std::wstring MainFrame::GetTrainingCharacterDisplayName(const std::wstring& name) const
{
	if (!Config::GetInstance()->CharacterNameAfterAlias || name.empty() || name.front() != L'［') return name;

	const size_t aliasEnd = name.find(L'］');
	if (aliasEnd == std::wstring::npos || aliasEnd == 1 || aliasEnd + 1 >= name.size()) return name;

	return name.substr(aliasEnd + 1) + name.substr(0, aliasEnd + 1);
}

std::wstring MainFrame::GetTrainingCharacterName(const std::wstring& displayName) const
{
	for (const auto& character : umaMgr->GetCharacters()) {
		if (character->Name == displayName || GetTrainingCharacterDisplayName(character->Name) == displayName) {
			return character->Name;
		}
	}

	return L"";
}

void MainFrame::SetFontAllChildren(wxWindow* parent, const wxFont& font)
{
	if (!parent) return;

	parent->SetFont(font);

	wxWindowList& children = parent->GetChildren();

	for (wxWindowList::Node* node = children.GetFirst(); node; node = node->GetNext()) {
		wxWindow* current = node->GetData();
		SetFontAllChildren(current, font);
	}
}

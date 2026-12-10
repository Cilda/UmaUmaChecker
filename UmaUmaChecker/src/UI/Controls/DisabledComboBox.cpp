#include "DisabledComboBox.h"

#include <chrono>

#include <wx/brush.h>
#include <wx/dc.h>
#include <wx/pen.h>
#include <wx/settings.h>

class UmaUmaCheckerDisabledComboBoxPopup : public wxVListBoxComboPopup
{
public:
	explicit UmaUmaCheckerDisabledComboBoxPopup(DisabledComboBox* combo)
		: m_combo(combo)
	{
	}

	virtual bool Create(wxWindow* parent) wxOVERRIDE
	{
		if (!wxVListBoxComboPopup::Create(parent)) {
			return false;
		}

		UpdateThemeColours();
		return true;
	}

	virtual void OnPopup() wxOVERRIDE
	{
		UpdateThemeColours();
		wxVListBoxComboPopup::OnPopup();
		if (!m_combo->IsItemEnabled(static_cast<unsigned int>(GetSelection()))) {
			SetSelection(wxNOT_FOUND);
		}
	}

	void OnItemEnabledChanged(unsigned int item, bool enabled)
	{
		if (!enabled && (GetSelection() == static_cast<int>(item) ||
			wxVListBox::GetSelection() == static_cast<int>(item))) {
			SetSelection(wxNOT_FOUND);
		}

		Refresh();
	}

	bool IsItemHighlighted(int item) const
	{
		return item >= 0 && item == wxVListBox::GetSelection();
	}

	void OnMouseMove(wxMouseEvent& event)
	{
		const int item = FindItemAtPosition(event.GetPosition());
		if (item != wxNOT_FOUND && !m_combo->IsItemEnabled(static_cast<unsigned int>(item))) {
			return;
		}

		wxVListBoxComboPopup::OnMouseMove(event);
	}

	void OnLeftUp(wxMouseEvent& event)
	{
		const int item = FindItemAtPosition(event.GetPosition());
		if (item == wxNOT_FOUND) {
			wxVListBoxComboPopup::OnLeftClick(event);
			return;
		}

		if (!m_combo->IsItemEnabled(static_cast<unsigned int>(item))) {
			return;
		}

		SetSelection(item);
		DismissWithEvent();
	}

	void OnKeyDown(wxKeyEvent& event)
	{
		if (!HandleKey(event)) {
			event.Skip();
		}
	}

	void OnChar(wxKeyEvent& event)
	{
		if (event.GetKeyCode() == WXK_BACK) {
			HandleTypeAhead(event);
			return;
		}

		const wxChar character = event.GetUnicodeKey();
		if (character == WXK_NONE || character < 32 || event.ControlDown() || event.AltDown() || event.MetaDown()) {
			event.Skip();
			return;
		}

		HandleTypeAhead(event);
	}

	virtual void OnComboKeyEvent(wxKeyEvent& event) wxOVERRIDE
	{
		if (!HandleKey(event)) {
			event.Skip();
		}
	}

	virtual void OnComboCharEvent(wxKeyEvent& event) wxOVERRIDE
	{
		if (m_combo->HasFlag(wxCB_READONLY)) {
			HandleTypeAhead(event);
			return;
		}

		event.Skip();
	}

	virtual void OnComboDoubleClick() wxOVERRIDE
	{
		if (!m_combo->HasFlag(wxODCB_DCLICK_CYCLES) || !m_combo->HasFlag(wxCB_READONLY)) {
			return;
		}

		int selection = m_combo->IsPopupShown() ? wxVListBox::GetSelection() : m_combo->GetSelection();
		if (selection == wxNOT_FOUND) {
			selection = GetSelection();
		}

		const int next = FindEnabledItem(selection, 1);
		if (next == wxNOT_FOUND) {
			return;
		}

		if (m_combo->IsPopupShown()) {
			SetSelection(next);
		}
		else {
			m_combo->SetSelection(next);
			SendComboBoxEvent(next);
		}
	}

private:
	int FindItemAtPosition(const wxPoint& position) const
	{
		int y = position.y;
		const int fromBottom = GetClientSize().y - y;
		const size_t lineMax = GetVisibleEnd();
		for (size_t line = GetVisibleBegin(); line < lineMax; ++line) {
			y -= OnGetRowHeight(line);
			if (y < 0 && y + fromBottom >= 0) {
				return static_cast<int>(line);
			}
		}

		return wxNOT_FOUND;
	}

	bool HandleKey(wxKeyEvent& event)
	{
		const int keyCode = event.GetKeyCode();
		if (keyCode == WXK_ESCAPE) {
			if (m_combo->IsPopupShown()) {
				Dismiss();
				return true;
			}

			return false;
		}

		if (keyCode == WXK_RETURN || keyCode == WXK_NUMPAD_ENTER) {
			const bool popupShown = m_combo->IsPopupShown();
			const int selection = popupShown ? wxVListBox::GetSelection() : m_combo->GetSelection();
			if (popupShown && m_combo->IsItemEnabled(static_cast<unsigned int>(selection))) {
				DismissWithEvent();
			}
			else if (popupShown) {
				Dismiss();
			}

			return popupShown;
		}

		if (m_combo->IsKeyPopupToggle(event)) {
			if (m_combo->IsPopupShown()) {
				Dismiss();
				return true;
			}

			return false;
		}
		if (!m_combo->IsPopupShown() && !m_combo->HasFlag(wxCB_READONLY) &&
			(keyCode == WXK_PAGEUP || keyCode == WXK_PAGEDOWN || keyCode == WXK_HOME || keyCode == WXK_END)) {
			return false;
		}

		int direction = 0;
		int steps = 1;
		bool selectFirst = false;
		bool selectLast = false;

		switch (keyCode) {
			case WXK_UP:
			case WXK_NUMPAD_UP:
				direction = -1;
				break;
			case WXK_DOWN:
			case WXK_NUMPAD_DOWN:
				direction = 1;
				break;
			case WXK_PAGEUP:
				direction = -1;
				steps = GetPageStep();
				break;
			case WXK_PAGEDOWN:
				direction = 1;
				steps = GetPageStep();
				break;
			case WXK_HOME:
				selectFirst = true;
				break;
			case WXK_END:
				selectLast = true;
				break;
			default:
				return false;
		}

		int selection = m_combo->IsPopupShown() ? wxVListBox::GetSelection() : m_combo->GetSelection();
		if (selection == wxNOT_FOUND) {
			selection = GetSelection();
		}

		if (selectFirst) {
			selection = FindEnabledItem(-1, 1);
		}
		else if (selectLast) {
			selection = FindEnabledItem(static_cast<int>(m_combo->GetCount()), -1);
		}
		else {
			for (int step = 0; step < steps; ++step) {
				const int start = selection == wxNOT_FOUND && direction < 0
					? static_cast<int>(m_combo->GetCount())
					: selection;
				const int next = FindEnabledItem(start, direction);
				if (next == wxNOT_FOUND) {
					break;
				}

				selection = next;
			}
		}

		if (selection != wxNOT_FOUND) {
			if (m_combo->IsPopupShown()) {
				SetSelection(selection);
			}
			else {
				m_combo->SetSelection(selection);
				SendComboBoxEvent(selection);
			}
		}

		return true;
	}

	int FindEnabledItem(int start, int direction) const
	{
		for (int item = start + direction; item >= 0 && item < static_cast<int>(m_combo->GetCount()); item += direction) {
			if (m_combo->IsItemEnabled(static_cast<unsigned int>(item))) {
				return item;
			}
		}

		return wxNOT_FOUND;
	}

	int GetPageStep() const
	{
		const wxCoord lineHeight = m_combo->GetCharHeight();
		if (lineHeight <= 0) {
			return 1;
		}

		return wxMax(1, GetClientSize().GetHeight() / lineHeight);
	}

	void HandleTypeAhead(wxKeyEvent& event)
	{
		const wxChar character = event.GetUnicodeKey();
		if (character == WXK_NONE || character < 32 || event.ControlDown() || event.AltDown() || event.MetaDown()) {
			if (event.GetKeyCode() == WXK_BACK && !m_typeAhead.empty()) {
				m_typeAhead = m_typeAhead.Left(m_typeAhead.length() - 1);
				if (!m_typeAhead.empty()) {
					SelectTypeAheadItem(FindMatchingEnabledItem(m_typeAhead));
				}
			}

			return;
		}

		const auto now = std::chrono::steady_clock::now();
		const bool timedOut = now - m_lastTypeAhead > std::chrono::milliseconds(1000);
		wxString key;
		key += character;
		if (timedOut || m_typeAhead.empty()) {
			m_typeAhead = key;
		}
		else if (m_typeAhead.length() == 1 && m_typeAhead.CmpNoCase(key) == 0) {
			// 同じ文字の連続入力では、前方一致候補を次へ進める。
		}
		else {
			m_typeAhead += key;
		}
		m_lastTypeAhead = now;

		int selection = FindMatchingEnabledItem(m_typeAhead);
		if (selection == wxNOT_FOUND && m_typeAhead != key) {
			m_typeAhead = key;
			selection = FindMatchingEnabledItem(m_typeAhead);
		}

		SelectTypeAheadItem(selection);
	}

	void UpdateThemeColours()
	{
		SetBackgroundColour(m_combo->GetBackgroundColour());
		SetForegroundColour(m_combo->GetForegroundColour());
	}

	int FindMatchingEnabledItem(const wxString& prefix) const
	{
		int current = m_combo->IsPopupShown() ? wxVListBox::GetSelection() : m_combo->GetSelection();
		if (current == wxNOT_FOUND) {
			current = GetSelection();
		}

		for (unsigned int offset = 1; offset <= m_combo->GetCount(); ++offset) {
			const unsigned int item = static_cast<unsigned int>((current + static_cast<int>(offset)) % static_cast<int>(m_combo->GetCount()));
			if (!m_combo->IsItemEnabled(item)) {
				continue;
			}

			const wxString text = m_combo->GetString(item);
			if (text.Left(prefix.length()).CmpNoCase(prefix) == 0) {
				return static_cast<int>(item);
			}
		}

		return wxNOT_FOUND;
	}

	void SelectTypeAheadItem(int selection)
	{
		if (selection == wxNOT_FOUND) {
			return;
		}

		if (m_combo->IsPopupShown()) {
			SetSelection(selection);
		}
		else {
			m_combo->SetSelection(selection);
			SendComboBoxEvent(selection);
		}
	}

	DisabledComboBox* m_combo;
	wxString m_typeAhead;
	std::chrono::steady_clock::time_point m_lastTypeAhead = std::chrono::steady_clock::now();

protected:
	virtual void OnDrawBg(wxDC& dc, const wxRect& rect, int item, int flags) const wxOVERRIDE
	{
		const wxColour background = m_combo->GetBackgroundColour();
		wxColour itemBackground = background;
		const bool selected = (flags & wxODCB_PAINTING_SELECTED) != 0;
		const bool currentItem = item >= 0 && item == wxVListBox::GetSelection();
		if ((selected || currentItem) &&
			(item < 0 || m_combo->IsItemEnabled(static_cast<unsigned int>(item)))) {
			itemBackground = wxSystemSettings::GetColour(wxSYS_COLOUR_HIGHLIGHT);
		}

		dc.SetPen(wxPen(itemBackground));
		dc.SetBrush(wxBrush(itemBackground));
		dc.DrawRectangle(rect);
	}

private:
	wxDECLARE_EVENT_TABLE();
};

wxBEGIN_EVENT_TABLE(UmaUmaCheckerDisabledComboBoxPopup, wxVListBoxComboPopup)
	EVT_MOTION(UmaUmaCheckerDisabledComboBoxPopup::OnMouseMove)
	EVT_LEFT_UP(UmaUmaCheckerDisabledComboBoxPopup::OnLeftUp)
	EVT_KEY_DOWN(UmaUmaCheckerDisabledComboBoxPopup::OnKeyDown)
	EVT_CHAR(UmaUmaCheckerDisabledComboBoxPopup::OnChar)
wxEND_EVENT_TABLE()

DisabledComboBox::DisabledComboBox()
	: wxOwnerDrawnComboBox()
{
	SetPopupControl(new UmaUmaCheckerDisabledComboBoxPopup(this));
}

DisabledComboBox::DisabledComboBox(wxWindow* parent, wxWindowID id, const wxString& value, const wxPoint& pos, const wxSize& size, int n, const wxString choices[], long style, const wxValidator& validator, const wxString& name)
	: DisabledComboBox()
{
	Create(parent, id, value, pos, size, n, choices, style, validator, name);
}

DisabledComboBox::DisabledComboBox(wxWindow* parent, wxWindowID id, const wxString& value, const wxPoint& pos, const wxSize& size, const wxArrayString& choices, long style, const wxValidator& validator, const wxString& name)
	: DisabledComboBox()
{
	Create(parent, id, value, pos, size, choices, style, validator, name);
}

wxString DisabledComboBox::GetStringSelection() const
{
	return wxItemContainerImmutable::GetStringSelection();
}

int DisabledComboBox::GetCurrentSelection() const
{
	if (IsPopupShown()) {
		return GetVListBoxComboPopup()->GetSelection();
	}

	const int selection = GetSelection();
	if (selection == wxNOT_FOUND || GetValue() != GetString(static_cast<unsigned int>(selection))) {
		return wxNOT_FOUND;
	}

	return selection;
}

void DisabledComboBox::Select(int item)
{
	if (item != wxNOT_FOUND && !IsItemEnabled(static_cast<unsigned int>(item))) {
		return;
	}

	wxOwnerDrawnComboBox::Select(item);
}

void DisabledComboBox::SetSelection(int item)
{
	Select(item);
}

bool DisabledComboBox::EnableItem(unsigned int item, bool enable)
{
	if (item >= m_itemEnabled.size()) {
		return false;
	}

	m_itemEnabled[item] = enable;
	if (!enable && GetSelection() == static_cast<int>(item)) {
		wxOwnerDrawnComboBox::Select(wxNOT_FOUND);
	}

	Refresh();
	if (IsPopupShown()) {
		static_cast<UmaUmaCheckerDisabledComboBoxPopup*>(GetVListBoxComboPopup())->OnItemEnabledChanged(item, enable);
	}

	return true;
}

bool DisabledComboBox::IsItemEnabled(unsigned int item) const
{
	return item < m_itemEnabled.size() && m_itemEnabled[item];
}

int DisabledComboBox::DoInsertItems(const wxArrayStringsAdapter& items, unsigned int pos, void** clientData, wxClientDataType type)
{
	int lastInserted = wxNOT_FOUND;
	for (unsigned int i = 0; i < items.GetCount(); ++i) {
		const wxArrayStringsAdapter item(items[i]);
		void** itemClientData = clientData == nullptr ? nullptr : clientData + i;
		lastInserted = wxOwnerDrawnComboBox::DoInsertItems(item, pos + i, itemClientData, type);
		if (lastInserted == wxNOT_FOUND) {
			return wxNOT_FOUND;
		}

		m_itemEnabled.insert(m_itemEnabled.begin() + lastInserted, true);
	}

	return lastInserted;
}

void DisabledComboBox::DoDeleteOneItem(unsigned int item)
{
	wxOwnerDrawnComboBox::DoDeleteOneItem(item);
	m_itemEnabled.erase(m_itemEnabled.begin() + item);
}

void DisabledComboBox::DoClear()
{
	wxOwnerDrawnComboBox::DoClear();
	m_itemEnabled.clear();
}

void DisabledComboBox::OnDrawItem(wxDC& dc, const wxRect& rect, int item, int flags) const
{
	if (item < 0 || (flags & wxODCB_PAINTING_CONTROL) != 0) {
		wxOwnerDrawnComboBox::OnDrawItem(dc, rect, item, flags);
		return;
	}

	if (!IsItemEnabled(static_cast<unsigned int>(item))) {
		const wxColour foreground = GetForegroundColour();
		const wxColour background = GetBackgroundColour();
		dc.SetTextForeground(wxColour(
			static_cast<unsigned char>((foreground.Red() + background.Red()) / 2),
			static_cast<unsigned char>((foreground.Green() + background.Green()) / 2),
			static_cast<unsigned char>((foreground.Blue() + background.Blue()) / 2)));
	}
	else if ((flags & wxODCB_PAINTING_SELECTED) != 0 ||
		static_cast<UmaUmaCheckerDisabledComboBoxPopup*>(GetVListBoxComboPopup())->IsItemHighlighted(item)) {
		dc.SetTextForeground(wxSystemSettings::GetColour(wxSYS_COLOUR_HIGHLIGHTTEXT));
	}
	else {
		dc.SetTextForeground(GetForegroundColour());
	}

	wxOwnerDrawnComboBox::OnDrawItem(dc, rect, item, flags);
}

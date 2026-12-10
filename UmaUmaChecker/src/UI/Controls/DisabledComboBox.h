#pragma once

#include <vector>

#include <wx/odcombo.h>

class DisabledComboBox : public wxOwnerDrawnComboBox
{
public:
	DisabledComboBox();
	DisabledComboBox(wxWindow* parent, wxWindowID id, const wxString& value, const wxPoint& pos, const wxSize& size, int n, const wxString choices[], long style = 0, const wxValidator& validator = wxDefaultValidator, const wxString& name = "comboBox");
	DisabledComboBox(wxWindow* parent, wxWindowID id, const wxString& value = wxEmptyString, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxDefaultSize, const wxArrayString& choices = wxArrayString(), long style = 0, const wxValidator& validator = wxDefaultValidator, const wxString& name = "comboBox");

	using wxOwnerDrawnComboBox::SetSelection;

	virtual wxString GetStringSelection() const;
	virtual int GetCurrentSelection() const;
	virtual void Select(int item) wxOVERRIDE;
	virtual void SetSelection(int item) wxOVERRIDE;

	bool EnableItem(unsigned int item, bool enable = true);
	bool IsItemEnabled(unsigned int item) const;

protected:
	virtual int DoInsertItems(const wxArrayStringsAdapter& items, unsigned int pos, void** clientData, wxClientDataType type) wxOVERRIDE;
	virtual void DoDeleteOneItem(unsigned int item) wxOVERRIDE;
	virtual void DoClear() wxOVERRIDE;
	virtual void OnDrawItem(wxDC& dc, const wxRect& rect, int item, int flags) const wxOVERRIDE;

private:
	std::vector<bool> m_itemEnabled;
};

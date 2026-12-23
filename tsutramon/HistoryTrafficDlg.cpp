// HistoryTrafficDlg.cpp : tệp triển khai
//

#include "stdafx.h"
#include "TsuTramon.h"
#include "HistoryTrafficDlg.h"
#include "afxdialogex.h"
#include "HistoryCsv.h"
#include "FileDialogEx.h"
#include <fstream>


// Hộp thoại CHistoryTrafficDlg

IMPLEMENT_DYNAMIC(CHistoryTrafficDlg, CBaseDialog)

CHistoryTrafficDlg::CHistoryTrafficDlg(deque<HistoryTraffic>& history_traffics, CWnd* pParent /*=NULL*/)
    : CBaseDialog(IDD_HISTORY_TRAFFIC_DIALOG, pParent), m_history_traffics(history_traffics), m_tab1_dlg(history_traffics, this), m_tab2_dlg(history_traffics, this)
{

}

CHistoryTrafficDlg::~CHistoryTrafficDlg()
{
}


CString CHistoryTrafficDlg::GetDialogName() const
{
    return _T("HistoryTrafficDlg");
}

void CHistoryTrafficDlg::DoDataExchange(CDataExchange* pDX)
{
    CBaseDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_TAB1, m_tab);
}

void CHistoryTrafficDlg::SetTabWndSize()
{
    CRect rect;
    m_tab.GetClientRect(rect);
    CRect rcTabItem;
    m_tab.GetItemRect(0, rcTabItem);
    rect.top += rcTabItem.Height() + 4;
    rect.left += 4;
    rect.bottom -= 4;
    rect.right -= 4;
    m_tab1_dlg.MoveWindow(&rect);
    m_tab2_dlg.MoveWindow(&rect);
}


BEGIN_MESSAGE_MAP(CHistoryTrafficDlg, CBaseDialog)
    ON_WM_GETMINMAXINFO()
    ON_NOTIFY(TCN_SELCHANGE, IDC_TAB1, &CHistoryTrafficDlg::OnTcnSelchangeTab1)
    ON_WM_SIZE()
    ON_BN_CLICKED(IDC_HISTORY_EXPORT_CSV_BUTTON, &CHistoryTrafficDlg::OnBnClickedExportCsv)
END_MESSAGE_MAP()


// Trình xử lý thông điệp của CHistoryTrafficDlg


BOOL CHistoryTrafficDlg::OnInitDialog()
{
    CBaseDialog::OnInitDialog();

    // TODO:  Thêm khởi tạo bổ sung tại đây
    SetIcon(theApp.GetMenuIcon(IDI_STATISTICS), FALSE);		// Thiết lập biểu tượng nhỏ

    //Chèn thẻ (tab)
    m_tab.InsertItem(0, CCommon::LoadText(IDS_LIST_VIEW));
    m_tab.InsertItem(1, CCommon::LoadText(IDS_CALENDAR_VIEW));
    //Tạo hộp thoại con
    m_tab1_dlg.Create(IDD_HISTORY_TRAFFIC_LIST_DIALOG, &m_tab);
    m_tab2_dlg.Create(IDD_HISTORY_TRAFFIC_CALENDAR_DIALOG, &m_tab);
    //Điều chỉnh kích thước và vị trí của hộp thoại con
    SetTabWndSize();
    //Thiết lập thẻ được chọn mặc định
    switch (m_tab_selected)
    {
    case 0:
        m_tab1_dlg.ShowWindow(SW_SHOW);
        break;
    case 1:
        m_tab2_dlg.ShowWindow(SW_SHOW);
        break;
    }
    m_tab.SetCurFocus(m_tab_selected);

    return TRUE;  // return TRUE unless you set the focus to a control
                  // Ngoại lệ: trang thuộc tính OCX phải trả về FALSE
}



BOOL CHistoryTrafficDlg::PreTranslateMessage(MSG* pMsg)
{
    // TODO: Thêm mã chuyên biệt và/hoặc gọi lớp cơ sở tại đây
    //if (GetKeyState(VK_CONTROL) & 0x80)
    //{
    //	if (pMsg->wParam == 'D')
    //	{
    //		HistoryTraffic h{};
    //		h.year = 2018;
    //		h.month = 4;
    //		h.day = 29;
    //		auto iter = std::lower_bound(m_history_traffics.begin(), m_history_traffics.end(), h, HistoryTraffic::DateGreater);
    //		int index = iter - m_history_traffics.begin();
    //	}
    //}

    return CBaseDialog::PreTranslateMessage(pMsg);
}

void CHistoryTrafficDlg::OnTcnSelchangeTab1(NMHDR* pNMHDR, LRESULT* pResult)
{
    // TODO: Thêm mã xử lý thông báo của điều khiển tại đây
    m_tab_selected = m_tab.GetCurSel();
    switch (m_tab_selected)
    {
    case 0:
        m_tab1_dlg.ShowWindow(SW_SHOW);
        m_tab2_dlg.ShowWindow(SW_HIDE);
        m_tab1_dlg.SetFocus();
        break;
    case 1:
        m_tab2_dlg.ShowWindow(SW_SHOW);
        m_tab1_dlg.ShowWindow(SW_HIDE);
        m_tab2_dlg.SetFocus();
        break;
    }
    *pResult = 0;
}


void CHistoryTrafficDlg::OnSize(UINT nType, int cx, int cy)
{
    CBaseDialog::OnSize(nType, cx, cy);

    // TODO: Thêm mã xử lý thông điệp tại đây
    if (nType != SIZE_MINIMIZED && m_tab1_dlg.GetSafeHwnd() != NULL && m_tab2_dlg.GetSafeHwnd() != NULL)
    {
        SetTabWndSize();
    }
}


// Xuất lịch sử lưu lượng ra CSV (P10): chạy hoàn toàn trên máy, người dùng chọn nơi lưu.
// Logic định dạng ở HistoryCsv.h (có test); ở đây chỉ hỏi đường dẫn và ghi tệp.
void CHistoryTrafficDlg::OnBnClickedExportCsv()
{
    ExportCsv(GetSafeHwnd(), m_history_traffics);
}

void CHistoryTrafficDlg::ExportCsv(HWND parent, const deque<HistoryTraffic>& traffics)
{
    std::vector<HistoryCsv::Row> rows;
    rows.reserve(traffics.size());
    for (const HistoryTraffic& h : traffics)
    {
        HistoryCsv::Row row;
        row.year = h.year;
        row.month = h.month;
        row.day = h.day;
        row.up_kb = h.up_kBytes;
        row.down_kb = h.down_kBytes;
        row.mixed = h.mixed;
        rows.push_back(row);
    }
    HistoryCsv::Header header;
    header.date = CCommon::UnicodeToStr(CCommon::LoadText(IDS_HISTORY_CSV_HEADER_DATE), true);
    header.upload = CCommon::UnicodeToStr(CCommon::LoadText(IDS_HISTORY_CSV_HEADER_UPLOAD), true);
    header.download = CCommon::UnicodeToStr(CCommon::LoadText(IDS_HISTORY_CSV_HEADER_DOWNLOAD), true);
    header.total = CCommon::UnicodeToStr(CCommon::LoadText(IDS_HISTORY_CSV_HEADER_TOTAL), true);

    SYSTEMTIME now{};
    GetLocalTime(&now);
    const CString default_name(HistoryCsv::DefaultFileName(now.wYear, now.wMonth, now.wDay).c_str());
    // CFileDialogEx (IFileDialog) thay CFileDialog: CFileDialog của MFC rơi về hộp thoại kiểu Windows XP trong ứng dụng này
    CFileDialogEx dlg(FALSE, L"csv", CCommon::LoadText(IDS_HISTORY_CSV_FILTER));
    dlg.SetFileName(default_name);
    if (dlg.DoModal(parent) != 1)
        return;
    const CString path(dlg.GetPathName().c_str());
    if (path.IsEmpty())
        return;

    const HistoryCsv::Result result = HistoryCsv::Build(std::move(rows), header);
    bool ok = false;
    {
        std::ofstream file(path.GetString(), std::ios::binary | std::ios::trunc);
        if (file)
        {
            file.write(result.content.data(), static_cast<std::streamsize>(result.content.size()));
            file.close();
            ok = !file.fail();
        }
    }
    if (ok)
        ::MessageBoxW(parent, CCommon::LoadTextFormat(IDS_HISTORY_CSV_SAVED, { static_cast<int>(result.rows_written), path }), APP_NAME, MB_ICONINFORMATION | MB_OK);
    else
        ::MessageBoxW(parent, CCommon::LoadTextFormat(IDS_HISTORY_CSV_SAVE_FAILED, { path }), APP_NAME, MB_ICONERROR | MB_OK);
}

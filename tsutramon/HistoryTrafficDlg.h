#pragma once
#include "afxcmn.h"
#include "Common.h"
#include "HistoryTrafficListDlg.h"
#include "HistoryTrafficCalendarDlg.h"
#include "BaseDialog.h"

// Hộp thoại CHistoryTrafficDlg

class CHistoryTrafficDlg : public CBaseDialog
{
    DECLARE_DYNAMIC(CHistoryTrafficDlg)

public:
    CHistoryTrafficDlg(deque<HistoryTraffic>& history_traffics, CWnd* pParent = NULL);   // Hàm khởi tạo chuẩn
    virtual ~CHistoryTrafficDlg();

    // Dữ liệu hộp thoại
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_HISTORY_TRAFFIC_DIALOG };
#endif

public:
    CHistoryTrafficListDlg m_tab1_dlg;
    CHistoryTrafficCalendarDlg m_tab2_dlg;

protected:
    deque<HistoryTraffic>& m_history_traffics;

    CTabCtrl m_tab;
    int m_tab_selected;

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // Hỗ trợ DDX/DDV
    void SetTabWndSize();
    virtual CString GetDialogName() const override;

    DECLARE_MESSAGE_MAP()
public:
    virtual BOOL OnInitDialog();
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    afx_msg void OnTcnSelchangeTab1(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnBnClickedExportCsv();
    //Hỏi nơi lưu rồi ghi lịch sử ra CSV; cũng dùng cho nút "Xuất dữ liệu" của modal cập nhật
    static void ExportCsv(HWND parent, const deque<HistoryTraffic>& traffics);
};

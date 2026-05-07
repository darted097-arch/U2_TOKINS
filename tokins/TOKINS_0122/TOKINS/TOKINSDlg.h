// TOKINSDlg.h : 헤더 파일
//

#pragma once
#include <winsock.h>
#include <winsock2.h>
#include "SHM.h"
#include "afxwin.h"

#define	MAXBUF		50000
#define LM_TRAY_TIP_MESSAGE            28000


// CTOKINSDlg 대화 상자
class CTOKINSDlg : public CDialog
{
// 생성입니다.
public:
	CTOKINSDlg(CWnd* pParent = NULL);	// 표준 생성자입니다.
	CSHM simple_shm;

// 대화 상자 데이터입니다.
	enum { IDD = IDD_TOKINS_DIALOG };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV 지원입니다.

	void GetSetting();
	void StartTCP();
	void StartUDP();
	void WriteLogFile();
	void DeleteLogFile();
	void GetErdsPID();
	void AddLbItem();
	//BOOL EnableInternet();

	int checkInternet;

// 구현입니다.
protected:
	HICON m_hIcon;

	// 생성된 메시지 맵 함수
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	afx_msg void OnClose();
	CListBox m_List;
	//afx_msg void OnLbnDblclkList();
	afx_msg void OnBnClickedBtnLog();
//	afx_msg void OnLbnDblclkList();
//	afx_msg void OnRButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnContextMenu(CWnd* /*pWnd*/, CPoint /*point*/);
	afx_msg void OnChangetextcolor();
	afx_msg void OnDestroy();

	void TrayStateSetup(int parm_command, const char *parm_tip_string);
	LRESULT OnTrayMessage(WPARAM wParam, LPARAM lParam);
	void OnSize(UINT nType, int cx, int cy);
	void OnMenuExit();
	void OnMenuShow();
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
};

// AdvanceDlg.cpp : implementation file
//

#include "stdafx.h"
#include "CTCCell.h"
#include "AdvanceDlg.h"
#include "afxdialogex.h"


// CAdvanceDlg dialog

IMPLEMENT_DYNAMIC(CAdvanceDlg, CDialogEx)

CAdvanceDlg::CAdvanceDlg(CWnd* pParent /*=NULL*/)
	: CDialogEx(CAdvanceDlg::IDD, pParent)
{
	m_page1.m_sConfig = &m_sConfig;
	m_page2.m_sConfig = &m_sConfig;
}

CAdvanceDlg::~CAdvanceDlg()
{
}

void CAdvanceDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_TAB1, m_AdvTab);
}


BEGIN_MESSAGE_MAP(CAdvanceDlg, CDialogEx)
	ON_NOTIFY(TCN_SELCHANGE, IDC_TAB1, &CAdvanceDlg::OnTcnSelchangeTab1)
	ON_BN_CLICKED(IDOK, &CAdvanceDlg::OnBnClickedOk)
END_MESSAGE_MAP()


// CAdvanceDlg message handlers

BOOL CAdvanceDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	m_AdvTab.InsertItem(0, _T("FirstPage"));
	m_page1.Create(IDD_CONFIG, &m_AdvTab);

	m_AdvTab.InsertItem(1, _T("SecondPage"));
	m_page2.Create(IDD_PAGE_SETTING, &m_AdvTab);

	CRect rc;

	m_AdvTab.GetClientRect(rc);//获得m_tab对话框举行尺寸
	rc.top += 30;
	rc.bottom -= 15;
	rc.left += 20;
	rc.right -= 25;

	m_page1.MoveWindow(&rc);//移动对话框
	m_page2.MoveWindow(&rc);

	m_AdvTab.SetCurSel(0);
	m_page1.ShowWindow(SW_SHOW);
	return TRUE;  
}


void CAdvanceDlg::OnTcnSelchangeTab1(NMHDR *pNMHDR, LRESULT *pResult)
{
	// TODO: Add your control notification handler code here
	int CurSel= m_AdvTab.GetCurSel();
	if(CurSel==0)
	{
		m_page1.ShowWindow(SW_SHOW);
		m_page2.ShowWindow(SW_HIDE);

	}
	else
	{
		m_page1.ShowWindow(SW_HIDE);
		m_page2.ShowWindow(SW_SHOW);
	}
	*pResult = 0;

}


void CAdvanceDlg::OnBnClickedOk()
{
	// TODO: Add your control notification handler code here
	CDialogEx::OnOK();
	m_page1.UpdateCfgData();
	m_page2.UpdateCfgData();
}

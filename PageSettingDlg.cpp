// PageSettingDlg.cpp : implementation file
//

#include "stdafx.h"
#include "CTCCell.h"
#include "PageSettingDlg.h"
#include "afxdialogex.h"


// CPageSettingDlg dialog

IMPLEMENT_DYNAMIC(CPageSettingDlg, CDialogEx)

CPageSettingDlg::CPageSettingDlg(CWnd* pParent /*=NULL*/)
	: CDialogEx(CPageSettingDlg::IDD, pParent)
	, m_nMaxRow(1)
	, m_MaxCol(1)
	, m_IgSlotNum(0)
{

}

CPageSettingDlg::~CPageSettingDlg()
{
}

void CPageSettingDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_MAX_ROW, m_nMaxRow);
	DDV_MinMaxInt(pDX, m_nMaxRow, 1, 100);
	DDX_Text(pDX, IDC_MAX_COL, m_MaxCol);
	DDV_MinMaxInt(pDX, m_MaxCol, 1, 100);
	DDX_Text(pDX, IDC_IG_SLOT_NUM, m_IgSlotNum);
}


BEGIN_MESSAGE_MAP(CPageSettingDlg, CDialogEx)
END_MESSAGE_MAP()


// CPageSettingDlg message handlers
BOOL CPageSettingDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	m_MaxCol = m_sConfig->nMaxCols;
	m_nMaxRow = m_sConfig->nMaxRows;
	m_IgSlotNum = m_sConfig->nIgnoreNum;
	this->UpdateData(false);
	return TRUE;
}

void CPageSettingDlg::UpdateCfgData()
{
	this->UpdateData();
	m_sConfig->nMaxCols = m_MaxCol;
	m_sConfig->nMaxRows = m_nMaxRow;
	m_sConfig->nIgnoreNum = m_IgSlotNum;
}
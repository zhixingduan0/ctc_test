// LogDlg.cpp : implementation file
//

#include "stdafx.h"
#include "CTCCell.h"
#include "LogDlg.h"
#include "afxdialogex.h"


// CLogDlg dialog

IMPLEMENT_DYNAMIC(CLogDlg, CDialogEx)

CLogDlg::CLogDlg(CWnd* pParent /*=NULL*/)
	: CDialogEx(CLogDlg::IDD, pParent)
{

}

CLogDlg::~CLogDlg()
{
}

void CLogDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_EDT_OUTPUT, m_edtLog);
}


BEGIN_MESSAGE_MAP(CLogDlg, CDialogEx)
END_MESSAGE_MAP()


// CLogDlg message handlers

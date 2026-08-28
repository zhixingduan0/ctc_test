// ConfigDlg.cpp : implementation file
//

#include "stdafx.h"
#include "CTCCell.h"
#include "ConfigDlg.h"
#include "afxdialogex.h"


// CConfigDlg dialog

IMPLEMENT_DYNAMIC(CConfigDlg, CDialogEx)

CConfigDlg::CConfigDlg(CWnd* pParent /*=NULL*/)
	: CDialogEx(CConfigDlg::IDD, pParent)
{

}

CConfigDlg::~CConfigDlg()
{
}

void CConfigDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_CLRBOX, m_picBox);
	DDX_Control(pDX, IDC_CLRBOX_FITC, m_picBoxFitc);
	DDX_Control(pDX, IDC_COMBO1, m_dapiLW);
	DDX_Control(pDX, IDC_COMBO2, m_fitcLW);
}


BEGIN_MESSAGE_MAP(CConfigDlg, CDialogEx)
	ON_STN_CLICKED(IDC_CLRBOX, &CConfigDlg::OnStnClickedClrbox)
	ON_WM_PAINT()
	ON_STN_CLICKED(IDC_CLRBOX_FITC, &CConfigDlg::OnStnClickedClrboxFitc)
	ON_BN_CLICKED(IDOK, &CConfigDlg::OnBnClickedOk)
END_MESSAGE_MAP()


BOOL CConfigDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	if (m_sConfig->m_nDLineWidth==-1)
		m_dapiLW.SetCurSel(0);
	else if (m_sConfig->m_nDLineWidth==1)
		m_dapiLW.SetCurSel(1);
	else if (m_sConfig->m_nDLineWidth==2)
		m_dapiLW.SetCurSel(2);
	else if (m_sConfig->m_nDLineWidth==3)
		m_dapiLW.SetCurSel(3);
	else
		m_dapiLW.SetCurSel(1);


	if (m_sConfig->m_nFLineWidth==-1)
		m_fitcLW.SetCurSel(0);
	else if (m_sConfig->m_nFLineWidth==1)
		m_fitcLW.SetCurSel(1);
	else if (m_sConfig->m_nFLineWidth==2)
		m_fitcLW.SetCurSel(2);
	else if (m_sConfig->m_nFLineWidth==3)
		m_fitcLW.SetCurSel(3);
	else
		m_fitcLW.SetCurSel(1);



	m_clrDAPI = RGB(m_sConfig->m_DLineColor[2],m_sConfig->m_DLineColor[1],m_sConfig->m_DLineColor[0]);
	m_clrFITC = RGB(m_sConfig->m_FLineColor[2],m_sConfig->m_FLineColor[1],m_sConfig->m_FLineColor[0]);

	return TRUE;  
}

void CConfigDlg::OnStnClickedClrbox()
{
	// TODO: Add your control notification handler code here
	CColorDialog m_setClrDlg;
	m_setClrDlg.m_cc.Flags |= CC_FULLOPEN|CC_RGBINIT;   
	m_setClrDlg.m_cc.rgbResult = m_clrDAPI;   
	if(IDOK ==m_setClrDlg.DoModal())
	{
		m_clrDAPI = m_setClrDlg.m_cc.rgbResult;       
		this->Invalidate();
	}
}


void CConfigDlg::OnPaint()
{
	CPaintDC dc(this); // device context for painting
	CRect prect;

	m_picBox.GetClientRect(&prect);
	FillRect(m_picBox.GetDC()->GetSafeHdc(),&prect,CBrush(m_clrDAPI));

	m_picBoxFitc.GetClientRect(&prect);
	FillRect(m_picBoxFitc.GetDC()->GetSafeHdc(),&prect,CBrush(m_clrFITC));
}


void CConfigDlg::OnStnClickedClrboxFitc()
{
	// TODO: Add your control notification handler code here
	CColorDialog m_setClrDlg;
	m_setClrDlg.m_cc.Flags |= CC_FULLOPEN|CC_RGBINIT;   
	m_setClrDlg.m_cc.rgbResult = m_clrFITC;        
	if(IDOK ==m_setClrDlg.DoModal())
	{
		m_clrFITC = m_setClrDlg.m_cc.rgbResult;        
		this->Invalidate();
	}
}


void CConfigDlg::OnBnClickedOk()
{
	// TODO: Add your control notification handler code here
	CDialogEx::OnOK();

}

void CConfigDlg::UpdateCfgData()
{
	int DIdx = m_dapiLW.GetCurSel();
	int FIdx = m_fitcLW.GetCurSel();
	if (DIdx==0)
		DIdx = -1;
	if (FIdx==0)
		FIdx = -1;
	m_sConfig->m_nDLineWidth = DIdx;
	m_sConfig->m_nFLineWidth = FIdx;
	m_sConfig->m_DLineColor = Scalar(GetBValue(m_clrDAPI),GetGValue(m_clrDAPI),GetRValue(m_clrDAPI));
	m_sConfig->m_FLineColor = Scalar(GetBValue(m_clrFITC),GetGValue(m_clrFITC),GetRValue(m_clrFITC));

}

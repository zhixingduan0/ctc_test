// DlgMerge.cpp : implementation file
//

#include "stdafx.h"
#include "CTCCell.h"
#include "DlgMerge.h"
#include "afxdialogex.h"
#include "opencv2/core/core.hpp"
#include "opencv2/highgui/highgui.hpp"
#include "opencv2/imgproc/imgproc.hpp"
#include "cv.h"


// CDlgMerge dialog

IMPLEMENT_DYNAMIC(CDlgMerge, CDialogEx)

CDlgMerge::CDlgMerge(CWnd* pParent /*=NULL*/)
	: CDialogEx(CDlgMerge::IDD, pParent)
	, m_nHOverlap(0)
	, m_nVOverlap(0)
	, m_edtThresh(0)
{

}

CDlgMerge::~CDlgMerge()
{
}

void CDlgMerge::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_EDT_OVERLAP, m_nHOverlap);
	DDX_Text(pDX, IDC_EDT_OVERLAP_V, m_nVOverlap);
	DDX_Text(pDX, IDC_EDT_THRESH, m_edtThresh);
}


BEGIN_MESSAGE_MAP(CDlgMerge, CDialogEx)
	ON_BN_CLICKED(IDC_BUTTON1, &CDlgMerge::OnBnClickedButton1)
	ON_BN_CLICKED(IDC_BUTTON4, &CDlgMerge::OnBnClickedButton4)
END_MESSAGE_MAP()


// CDlgMerge message handlers


BOOL CDlgMerge::OnInitDialog()
{
	CDialogEx::OnInitDialog();


	m_nHOverlap = m_of.m_nHMoveInterval;
	m_nVOverlap = m_of.m_nVMoveInterval;
	m_edtThresh = 75; //75 red
	UpdateData(FALSE);

	CButton* pBtn = (CButton*)GetDlgItem(IDC_CHK_COVER);
	pBtn->SetCheck(0);
	pBtn = (CButton*)GetDlgItem(IDC_CHK_DLINE01);
	pBtn->SetCheck(0);
	pBtn = (CButton*)GetDlgItem(IDC_CHK_DLINE02);
	pBtn->SetCheck(0);

	return TRUE;  // return TRUE unless you set the focus to a control

}


void CDlgMerge::OnBnClickedButton1()
{
	// TODO: Add your control notification handler code here
	/*
	 BROWSEINFO bi;            //BROWSEINFO结构体
	 TCHAR Buffer[512]="";
	 TCHAR FullPath[512]="";
	 bi.hwndOwner = m_hWnd;   //m_hWnd你的程序主窗口
	 bi.pidlRoot = NULL;
	 bi.pszDisplayName = Buffer; //返回选择的目录名的缓冲区
	 bi.lpszTitle = "Selection"; //弹出的窗口的文字提示
	 bi.ulFlags = BIF_RETURNONLYFSDIRS ; //只返回目录。其他标志看MSDN
	 bi.lpfn = NULL;                         //回调函数，有时很有用
	 bi.lParam = 0;
	 bi.iImage = 0;
	 ITEMIDLIST* pidl = ::SHBrowseForFolder (&bi); //显示弹出窗口，ITEMIDLIST很重要
	 if(::SHGetPathFromIDList (pidl,FullPath))     //在ITEMIDLIST中得到目录名的整个路径
	 {
		m_strDAPIPath = FullPath;
	 }
	 else
	 {
		 m_strDAPIPath = "";
		 //失败
	 }
	 */
	CFileDialog  fDlg(TRUE,NULL,NULL,OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,"TIF Files(*.tif;*.tiff)|*.tif;*.tiff|JPG Files(*.jpg;*.jpeg)|*.jpg;*.jpeg|BMP Files(*.bmp)|*.bmp|PNG files(*.png)|*.png|All Files(*.*)|*.*||");//TRUE,NULL,NULL,OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,"TXT Files(*.txt)|*.txt|All Files(*.*)|*.*");
	//打开文件
	if(fDlg.DoModal() == IDOK)//是否打开成功
	{
		m_strDAPIPath =  fDlg.GetPathName();//取得文件路径及文件名
	}
}


void CDlgMerge::OnBnClickedButton4()
{
	// TODO: Add your control notification handler code here
	CString strDirec;
	TCHAR direc[MAX_PATH] = {0};
	GetCurrentDirectory(MAX_PATH,direc);
	strDirec=(direc);
	strDirec.Append("\\MergeResult");
	UpdateData(TRUE);
	m_of.m_nOverlapTotal = 0;
	m_of.m_nHMoveInterval = m_nHOverlap;
	m_of.m_nVMoveInterval = m_nVOverlap;
	//strImagePath = m_strDAPIPath + "\\%02d-20170209 B1774-B-10_p%02dc3.TIF";
	m_of.SetCombileThresh(m_edtThresh);//m_edtThresh 250
	//m_of.CombinePictures(m_strDAPIPath.GetBuffer(),strDirec.GetBuffer(),
//	IsDlgButtonChecked(IDC_CHK_COVER),IsDlgButtonChecked(IDC_CHK_DLINE01),IsDlgButtonChecked( IDC_CHK_DLINE02 ));

	IsDlgButtonChecked(IDC_CHK_DRAWBLOB);

	CString strTemp;
	strTemp.Format("Finished! ol total = %d",m_of.m_nOverlapTotal);
	AfxMessageBox(strTemp);

}

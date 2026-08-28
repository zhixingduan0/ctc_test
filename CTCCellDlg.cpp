
// CTCCellDlg.cpp : implementation file
//

#include "stdafx.h"
#include "CTCCell.h"
#include "CTCCellDlg.h"
#include "afxdialogex.h"

#include "DlgMerge.h"
#include "WaterSpread.h"
#include <stdio.h>  
#include <stdlib.h>  
#include <iostream>

using namespace std;

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// CAboutDlg dialog used for App About

std::vector<ImageSpreadBlobs> g_ptarray;

class CAboutDlg : public CDialogEx
{
public:
	CAboutDlg();

// Dialog Data
	enum { IDD = IDD_ABOUTBOX };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialogEx(CAboutDlg::IDD)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()


// CCTCCellDlg dialog



CCTCCellDlg::CCTCCellDlg(CWnd* pParent /*=NULL*/)
	: CDialogEx(CCTCCellDlg::IDD, pParent)
	, m_viewprocess(_T(""))
	, m_edtDKey(_T(""))
	, m_edtFKey(_T(""))
	, m_edtSplitValue(5)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);

	DAPIFilePathName.Empty();
	FITCFilePathName.Empty();
	dlgOriginalRect.bottom = 0;
	nProcessType = 0;
}

void CCTCCellDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_VIEWPIC, m_staticView);
	DDX_Control(pDX, IDC_PREVIEW_COMBO, mComboPreview);
	//DDX_Text(pDX, IDC_OUTPUT, m_viewprocess);
	DDX_Control(pDX, IDC_PROGRESS1, m_processAll);
	DDX_Text(pDX, IDC_EDT_DKEY, m_edtDKey);
	DDX_Text(pDX, IDC_EDT_FKEY, m_edtFKey);
	DDX_Text(pDX, IDC_EDT_SPLIT, m_edtSplitValue);
	DDV_MinMaxInt(pDX, m_edtSplitValue, 1, 20);
	DDX_Control(pDX, IDC_LIST3, m_ResultList);
}

BEGIN_MESSAGE_MAP(CCTCCellDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(ID_CONFIG, &CCTCCellDlg::OnBnClickedConfig)
	ON_BN_CLICKED(ID_PROC, &CCTCCellDlg::OnBnClickedProc)
	ON_WM_SIZE()
	ON_WM_HSCROLL()
	ON_EN_CHANGE(IDC_EDIT_DAPITHRESHOLD, &CCTCCellDlg::OnChangeEditDAPIThreshold)
	ON_BN_CLICKED(ID_LOAD_DAPI, &CCTCCellDlg::OnBnClickedLoadDAPI)
	ON_BN_CLICKED(ID_LOAD_FITC, &CCTCCellDlg::OnBnClickedLoadFITC)
	ON_EN_CHANGE(IDC_EDIT_FITCTHRESHOLD, &CCTCCellDlg::OnEnChangeEditFITCThreshold)
	ON_EN_CHANGE(IDC_EDIT_DAPI_MIN, &CCTCCellDlg::OnEnChangeEditDAPIMin)
	ON_EN_CHANGE(IDC_EDIT_DAPI_MAX, &CCTCCellDlg::OnEnChangeEditDAPIMax)
	ON_NOTIFY(UDN_DELTAPOS, IDC_SPIN_DAPI_MIN, &CCTCCellDlg::OnDeltaposSpinDAPIMin)
	ON_NOTIFY(UDN_DELTAPOS, IDC_SPIN_DAPI_MAX, &CCTCCellDlg::OnDeltaposSpinDAPIMax)
	ON_EN_CHANGE(IDC_EDIT_FITC_MIN, &CCTCCellDlg::OnEnChangeEditFITCMin)
	ON_EN_CHANGE(IDC_EDIT_FITC_MAX, &CCTCCellDlg::OnEnChangeEditFITCMax)
	ON_NOTIFY(UDN_DELTAPOS, IDC_SPIN_FITC_MIN, &CCTCCellDlg::OnDeltaposSpinFITCMin)
	ON_NOTIFY(UDN_DELTAPOS, IDC_SPIN_FITC_MAX, &CCTCCellDlg::OnDeltaposSpinFITCMax)
	ON_CBN_SELCHANGE(IDC_PREVIEW_COMBO, &CCTCCellDlg::OnCbnSelchangePreviewCombo)
	ON_BN_CLICKED(IDOK, &CCTCCellDlg::OnBnClickedOk)
	ON_BN_CLICKED(ID_SAVEPROFILE, &CCTCCellDlg::OnBnClickedSaveprofile)
	ON_BN_CLICKED(ID_LOADPROFILE, &CCTCCellDlg::OnBnClickedLoadprofile)
	//ON_BN_CLICKED(IDC_BUTTON1, &CCTCCellDlg::OnBnClickedButton1)
	ON_MESSAGE(WM_OUTPUT_MSG,OnMsgShowLogs)
	ON_BN_CLICKED(IDC_BUTTON2, &CCTCCellDlg::OnBnClickedButton2)
	ON_BN_CLICKED(IDC_BTN_SAVEIMAGE, &CCTCCellDlg::OnBnClickedBtnSaveimage)
	ON_BN_CLICKED(IDC_BUTTON4, &CCTCCellDlg::OnBnClickedButton4)
	ON_BN_CLICKED(IDC_BUTTON5, &CCTCCellDlg::OnBnClickedButton5)
	ON_BN_CLICKED(IDC_PROCESSALL, &CCTCCellDlg::OnBnClickedProcessall)
	ON_BN_CLICKED(IDC_BTN_PRC_DAPI, &CCTCCellDlg::OnBnClickedBtnPrcDapi)
	ON_BN_CLICKED(IDC_BTN_PRC_FITC, &CCTCCellDlg::OnBnClickedBtnPrcFitc)
	ON_BN_CLICKED(IDC_BUTTON3, &CCTCCellDlg::OnBnClickedButton3)
	ON_STN_CLICKED(IDC_VIEWPIC, &CCTCCellDlg::OnStnClickedViewpic)
	ON_NOTIFY(NM_DBLCLK, IDC_LIST3, &CCTCCellDlg::OnNMDblclkList3)
	ON_BN_CLICKED(IDC_BTNLOG, &CCTCCellDlg::OnBnClickedBtnlog)
	ON_BN_CLICKED(IDC_LOAD_GREEN, &CCTCCellDlg::OnBnClickedLoadGreen)
	ON_BN_CLICKED(IDC_BTN_P3, &CCTCCellDlg::OnBnClickedBtnP3)
	ON_EN_CHANGE(IDC_EDIT_CD45TH, &CCTCCellDlg::OnEnChangeEditCd45th)
	ON_EN_CHANGE(IDC_EDIT_CD45_MIN, &CCTCCellDlg::OnEnChangeEditCd45Min)
	ON_EN_CHANGE(IDC_EDIT_CD45_MAX, &CCTCCellDlg::OnEnChangeEditCd45Max)
	ON_BN_CLICKED(IDC_CLEAR, &CCTCCellDlg::OnBnClickedClear)
END_MESSAGE_MAP()

BOOL CreateFolder(CString strPath)
{
    SECURITY_ATTRIBUTES attrib;
    attrib.bInheritHandle = FALSE;
    attrib.lpSecurityDescriptor = NULL;
    attrib.nLength = sizeof(SECURITY_ATTRIBUTES);
    return ::CreateDirectory(strPath, &attrib);
}

BOOL FolderExist(CString strPath)
{
    WIN32_FIND_DATA wfd;
    BOOL rValue = FALSE;
    HANDLE hFind = FindFirstFile(strPath, &wfd);
    if ((hFind!=INVALID_HANDLE_VALUE) &&
         (wfd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY))
    {
        rValue = TRUE;
    }
    FindClose(hFind);
    return rValue;
}
/*
void test(InputOutputArray image, OutputArrayOfArrays cs)
{
	Mat src = image.getMat();
	std::vector<std::vector<cv::Point>> contours;
	contours.push_back(cs);
}*/

// CCTCCellDlg message handlers

BOOL CALLBACK EnumWindowsProc(
	HWND hwnd, 
	LPARAM lParam)
{

	TCHAR caption[MAX_PATH];
	memset(caption, 0, sizeof(caption));
	::GetWindowText(hwnd, caption, MAX_PATH);

	CString strCap = caption;
	BOOL* p = (BOOL*)lParam;
	if(strCap.Find("AI_Check") != -1)
		*p = TRUE;

	return TRUE;
}

BOOL CCTCCellDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// Add "About..." menu item to system menu.

	// IDM_ABOUTBOX must be in the system command range.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != NULL)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
		ASSERT(bNameValid);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	// TODO: Add extra initialization here
	m_strAgenita01.LoadString(IDS_AGENITA01);
	m_strAgenita02.LoadString(IDS_AGENITA02);



	Rect rcAI = Rect(1592,1392,5,8);
	int NdR = rcAI.height > rcAI.width ? rcAI.height : rcAI.width;
	rcAI.height = rcAI.width = NdR;

	rcAI += Point(1, 1); //raw pic size is 1598 not 1600
	rcAI += Point(-2, -2); 
	rcAI += Size(4, 4); 
	if (rcAI.x<0) rcAI.x = 0;
	if (rcAI.y<0) rcAI.y = 0;

	int nXoffset = 0,nYoffset = 0;
	nXoffset = (rcAI.width+rcAI.x)-1598;
	nYoffset = (rcAI.height+rcAI.y)-1598;
	if (nXoffset>0)
		rcAI.x -= nXoffset;
	if (nYoffset>0)
		rcAI.y -= nYoffset;

	Rect rect1(10,10,500,500), rect2(5,5,100,100);
	Rect rect = rect1 | rect2;

	m_strVer.LoadString(IDS_VERSION);
	CWnd* pDlgItem = GetDlgItem(IDC_VERSION);
	pDlgItem->SetWindowText(m_strVer);


	SetDlgItemInt(IDC_EDIT_DAPITHRESHOLD, 50);
	SetDlgItemInt(IDC_EDIT_HOECHSTMAXTH, 150);
	SetDlgItemInt(IDC_EDIT_FITCTHRESHOLD, 50);
	SetDlgItemInt(IDC_EDIT_EPCAMMAXTH, 80);
	SetDlgItemInt(IDC_EDIT_CD45TH, 50);
	SetDlgItemInt(IDC_EDIT_CD45MAXTH, 100);

	SetDlgItemInt(IDC_EDIT_DAPI_MIN, 20);
	nCellSizeDAPIMin = 20;
	SetDlgItemInt(IDC_EDIT_DAPI_MAX, 300);
	nCellSizeDAPIMax = 600;

	SetDlgItemInt(IDC_EDIT_FITC_MIN, 20);
	nCellSizeFITCMin = 20;
	SetDlgItemInt(IDC_EDIT_FITC_MAX, 600);
	nCellSizeFITCMax = 600;

	SetDlgItemInt(IDC_EDIT_CD45_MIN, 20);
	nCellSizeGreenMin = 20;
	SetDlgItemInt(IDC_EDIT_CD45_MAX, 600);
	nCellSizeGreenMax = 600;

	SetDlgItemInt(IDC_EDIT_FB, 35);
	SetDlgItemInt(IDC_EDIT_DB, 40);

	mComboPreview.InsertString(0,"Hoechst Original");
	mComboPreview.InsertString(1,"Epcam Original");
	mComboPreview.InsertString(2,"Hoechst Result");
	mComboPreview.InsertString(3,"Epcam Result");
	mComboPreview.InsertString(4,"Link Result");
	mComboPreview.InsertString(5,"Green Result");


	m_of.SetParentHWD(this->GetSafeHwnd());
	
	m_of.SetRawDataSize(m_of.m_sConfig.nMaxRows,m_of.m_sConfig.nMaxCols,
		m_of.m_sConfig.nPicWidth,m_of.m_sConfig.nPicHeight,30,m_of.m_sConfig.nIgnoreNum);

	//m_edtDKey = "檢體*_DAPI*.tif";
	//m_edtFKey = "檢體*_FITC*.tif";
	m_edtDKey = "*.tif";
	m_edtFKey = "*.tif";
	UpdateData(false);
	m_processAll.SetRange(0,89);

	CString strDirec;
	TCHAR direc[MAX_PATH] = {0};
	GetCurrentDirectory(MAX_PATH,direc);
	strDirec=(direc);
	strDirec.Append("\\MergeResult");
	if(!FolderExist(strDirec))
	CreateFolder(strDirec);

	strDirec=(direc);
	strDirec.Append("\\Data");
	if(!FolderExist(strDirec))
	CreateFolder(strDirec);

	strDirec=(direc);
	strDirec.Append("\\ProcessImage");
	if(!FolderExist(strDirec))
	CreateFolder(strDirec);

	strDirec=(direc);
	strDirec.Append("\\ProcessAllData");
	if(!FolderExist(strDirec))
		CreateFolder(strDirec);

	m_logDlg = new CLogDlg();   
	m_logDlg->Create(IDD_LOGDLG, this);  
	m_logDlg->ShowWindow(SW_HIDE);   

	char** outbuf = NULL;
	outbuf = new char *[10];
	for (int i=0;i<10;i++)
	{
		outbuf[i] = new char[100];
		memset(outbuf[i],i,100*sizeof(char));
	}
	byte **pBCotData = (byte**)outbuf;

	vector<vector<Mat> >  m_Matrix = vector<vector<Mat> >(10, vector<Mat>(5));
	int nL = m_Matrix.size();
	int nM = m_Matrix[0].size();
	for (int nR =0;nR<m_Matrix.size();nR++)
	{
		for (int nC=0;nC<nM;nC++)
		{
			m_Matrix[nR][nC].release();
		}
		m_Matrix[nR].clear();
	}
	m_Matrix.clear();
	nL = m_Matrix.size();
	ULONGLONG size;
	CFileStatus fileStatus;
	CString FileName;
	if (CFile::GetStatus("testlog.txt", fileStatus)){
		size = fileStatus.m_size;  //9740480
		if (size>6000000)
		{
			COleDateTime t = COleDateTime::GetCurrentTime();
			FileName.Format("TestLog_%s.txt",t.Format("%Y%m%d"));
			CFile::Rename("testlog.txt",FileName);
		}
	} 
	return TRUE;  // return TRUE  unless you set the focus to a control
}

void CCTCCellDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialogEx::OnSysCommand(nID, lParam);
	}
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CCTCCellDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CCTCCellDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}



void CCTCCellDlg::OnBnClickedLoadDAPI()
{
	// TODO: 在此加入控制項告知處理常式程式碼
	CFileDialog  fDlg(TRUE,NULL,NULL,OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,"TIF Files(*.tif;*.tiff)|*.tif;*.tiff|JPG Files(*.jpg;*.jpeg)|*.jpg;*.jpeg|BMP Files(*.bmp)|*.bmp|PNG files(*.png)|*.png|All Files(*.*)|*.*||");//TRUE,NULL,NULL,OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,"TXT Files(*.txt)|*.txt|All Files(*.*)|*.*");
	//打开文件
	if(fDlg.DoModal() == IDOK)//是否打开成功
	{
		DAPIFilePathName =  fDlg.GetPathName();//取得文件路径及文件名
		//FITCFilePathName.Empty();
		OutputString.Empty();
		OutputString += DAPIFilePathName;
		m_of.m_DAPIFileName = fDlg.GetFileName();
		//m_srcDAPIImg = imread(DAPIFilePathName.GetBuffer());
		m_srcDAPIImg = m_of.ofImageRead(DAPIFilePathName.GetBuffer());
		/*
		int m_nPicWidth = 1598,m_nPicHeight = 1598;
		Rect rcCTC(1593,0,5,10);
		int NdR = rcCTC.height > rcCTC.width ? rcCTC.height : rcCTC.width;
		rcCTC.height = rcCTC.width = NdR;
		Rect rcAI = rcCTC;
		rcAI += Point(-2, -2); 
		rcAI += Size(4, 4); 
		if (rcAI.x<0) rcAI.x = 0;
		if (rcAI.y<0) rcAI.y = 0;

		int nXoffset = 0,nYoffset = 0;
		nXoffset = (rcAI.width+rcAI.x)-m_nPicWidth;
		nYoffset = (rcAI.height+rcAI.y)-m_nPicHeight;
		if (nXoffset>0)
			rcAI.x -= nXoffset;
		if (nXoffset>0)
			rcAI.y -= nYoffset;

		Mat AI_ROI = m_srcDAPIImg(rcAI);//addWResult
		*/
		//putText(m_srcDAPIImg, "aaa", Point(300,300), CV_FONT_HERSHEY_SIMPLEX ,1, cvScalar(0, 255, 255),2);  
		if (m_srcDAPIImg.cols != 0)
		{
			m_staticView.SetImage(m_srcDAPIImg);
			m_staticView.UpdateWindow();
			mComboPreview.SetCurSel(0);
		}
		else
		{

		}
	}
}

void CCTCCellDlg::OnBnClickedLoadFITC()
{
	// TODO: 在此加入控制項告知處理常式程式碼
	CFileDialog  fDlg(TRUE,NULL,NULL,OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,"TIF Files(*.tif;*.tiff)|*.tif;*.tiff|JPG Files(*.jpg;*.jpeg)|*.jpg;*.jpeg|BMP Files(*.bmp)|*.bmp|PNG files(*.png)|*.png|All Files(*.*)|*.*||");//TRUE,NULL,NULL,OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,"TXT Files(*.txt)|*.txt|All Files(*.*)|*.*");
	//打开文件
	if(fDlg.DoModal() == IDOK)//是否打开成功
	{
		FITCFilePathName =  fDlg.GetPathName();//取得文件路径及文件名
		OutputString += _T("\r\n");
		OutputString += FITCFilePathName.GetBuffer();
		m_of.m_FITCFileName = fDlg.GetFileName();
		//m_srcFITCImg =  cvLoadImage(FITCFilePathName.GetBuffer(), CV_LOAD_IMAGE_COLOR); 
		m_srcFITCImg = m_of.ofImageRead(FITCFilePathName.GetBuffer());
		if (m_srcFITCImg.cols != 0)
		{
			m_staticView.SetImage(m_srcFITCImg);
			m_staticView.UpdateWindow();
			mComboPreview.SetCurSel(1);
		}
		else
		{

		}		 
	}
}

void TestNew(Mat src1, Mat src2)
{
	cv::Mat grayimage1,grayimage2;
	cvtColor(src1,grayimage1,CV_BGR2GRAY);
	cvtColor(src2,grayimage2,CV_BGR2GRAY);

	for( int x = 0; x < grayimage1.rows; x++ ) {
		for( int y = 0; y < grayimage1.cols; y++ ) {
			if ( grayimage2.at<BYTE>(x, y) > 70 ) {
				grayimage1.at<BYTE>(x, y) = 0;
			}
		}
	}
	return;
}


void CCTCCellDlg::OnBnClickedConfig()
{
	//TestNew(m_srcFITCImg,m_srcGreenImg);
	//return;
	int nRet = m_advDlg.DoModal();

	if ( nRet == IDOK)  
	{
		m_of.m_sConfig = m_advDlg.m_sConfig;
		m_of.SetRawDataSize(m_of.m_sConfig.nMaxRows,m_of.m_sConfig.nMaxCols,
			m_of.m_sConfig.nPicWidth,m_of.m_sConfig.nPicHeight,30,-1);
	}

	
	// TODO: Add your control notification handler code here
}

int  CCTCCellDlg::ProcessDAPI(int idx = -1)
{
/*
	MSG msg; 
	while (m_bBusy)
	{
		while (PeekMessage(&msg, this->GetSafeHwnd(),  0, 0, PM_REMOVE)) 
		{
			TranslateMessage (&msg) ;        
            DispatchMessage (&msg) ;
		}
	}
	m_bBusy = true;
	int nDAPIThreshold = GetDlgItemInt(IDC_EDIT_DAPITHRESHOLD);
	IplImage * img;
	img = m_of.ofProcessDAPI(lpSrcDAPIImg,lpDispsrc,lpSrcDAPIBlackImg,&m_staticView,nDAPIThreshold,nCellSizeDAPIMin,nCellSizeDAPIMax);
	m_bBusy = false;
	return img;
*/
	UpdateOfConfigData();
	m_of.m_nCellSizeSplit = m_edtSplitValue;
	int nDAPIThreshold = GetDlgItemInt(IDC_EDIT_DAPITHRESHOLD);
	Mat blacktemp;
	m_of.ofProcessDAPI(m_srcDAPIImg,"",blacktemp,nDAPIThreshold,nCellSizeDAPIMin,nCellSizeDAPIMax,idx);
	m_staticView.SetImage(m_of.m_curDAPIProcess);
	return 0;
}

int CCTCCellDlg::ProcessFITC()
{
/*
	MSG msg; 
	while (m_bBusy)
	{
		while (PeekMessage(&msg, this->GetSafeHwnd(),  0, 0, PM_REMOVE)) 
		{
			TranslateMessage (&msg) ;        
            DispatchMessage (&msg) ;
		}
	}
	m_bBusy = true;
	int nFITCThreshold = GetDlgItemInt(IDC_EDIT_FITCTHRESHOLD);
	IplImage * img;
	img = m_of.ofProcessFITC(lpSrcFITCImg,lpDispsrc,lpSrcFITCBlackImg,&m_staticView,nFITCThreshold,nCellSizeFITCMin,nCellSizeFITCMax);
	m_bBusy = false;
	return img;
*/
	UpdateOfConfigData();

	m_of.m_nCellSizeSplit = m_edtSplitValue;
	int nFITCThreshold = GetDlgItemInt(IDC_EDIT_FITCTHRESHOLD);
	Mat blacktemp;
	m_of.ofProcessFITC(m_srcFITCImg,"",blacktemp,nFITCThreshold,nCellSizeFITCMin,nCellSizeFITCMax);
	m_staticView.SetImage(m_of.m_curFITCProcess);
	return 0;
}

int CCTCCellDlg::ProcessGreen()
{
	UpdateOfConfigData();

	m_of.m_nCellSizeSplit = m_edtSplitValue;
	int nThreshold = GetDlgItemInt(IDC_EDIT_CD45TH);
	Mat blacktemp;

	m_of.ofProcessGreen(m_srcGreenImg,"",blacktemp,nThreshold,nCellSizeGreenMin,nCellSizeGreenMax);
	m_staticView.SetImage(m_of.m_curGreenProcess);
	return 0;
}


void CCTCCellDlg::ProcessCTC(int idx = -1)
{

	int nDAPIThreshold = GetDlgItemInt(IDC_EDIT_DAPITHRESHOLD);
	int nFITCThreshold = GetDlgItemInt(IDC_EDIT_FITCTHRESHOLD);
	int nGreenThreshold = GetDlgItemInt(IDC_EDIT_CD45TH);
	UpdateOfConfigData();

	m_of.m_nCellSizeSplit = m_edtSplitValue;
	Mat blackDAPI,blackFITC,blackGreen;
	m_of.ofProcessDAPI(m_srcDAPIImg,"",blackDAPI,nDAPIThreshold,nCellSizeDAPIMin,nCellSizeDAPIMax);
	m_of.ofProcessFITC(m_srcFITCImg,"",blackFITC,nFITCThreshold,nCellSizeFITCMin,nCellSizeFITCMax);
	CString strOutPut;

	m_of.ofProcessLINK(m_srcDAPIImg,m_srcFITCImg,blackDAPI,blackFITC,"",nCellSizeDAPIMin,idx);
	m_staticView.SetImage(m_of.m_finalResD);

}

void CCTCCellDlg::ProcessCTCwithGreen(int idx = -1)
{
	UpdateOfConfigData();

	int nDAPIThreshold = GetDlgItemInt(IDC_EDIT_DAPITHRESHOLD);
	int nFITCThreshold = GetDlgItemInt(IDC_EDIT_FITCTHRESHOLD);
	int nGreenThreshold = GetDlgItemInt(IDC_EDIT_CD45TH);

	m_of.m_nCellSizeSplit = m_edtSplitValue;
	Mat blackDAPI,blackFITC,blackGreen;
	m_of.ofProcessDAPI(m_srcDAPIImg,"",blackDAPI,nDAPIThreshold,nCellSizeDAPIMin,nCellSizeDAPIMax);
	m_of.ofProcessFITC(m_srcFITCImg,"",blackFITC,nFITCThreshold,nCellSizeFITCMin,nCellSizeFITCMax);
	m_of.ofProcessGreen(m_srcGreenImg,"",blackGreen,nGreenThreshold,nCellSizeGreenMin,nCellSizeGreenMax);
	CString strOutPut;

	m_of.ofProcessLINK(m_srcDAPIImg,m_srcFITCImg,m_srcGreenImg,blackDAPI,blackFITC,blackGreen,"",nCellSizeDAPIMin,idx);
	m_staticView.SetImage(m_of.m_finalResD);

}

void CCTCCellDlg::UpdateOfConfigData()
{
	m_of.m_fDAPICellConfidence = (float)GetDlgItemInt(IDC_EDIT_DB)/100;
	m_of.m_fFITCCellConfidence = (float)GetDlgItemInt(IDC_EDIT_FB)/100;

	m_of.m_nDAPIThresholdMax = (int)GetDlgItemInt(IDC_EDIT_HOECHSTMAXTH);
	m_of.m_nFITCThresholdMax = (int)GetDlgItemInt(IDC_EDIT_EPCAMMAXTH);
	m_of.m_nGreenThresholdMax = (int)GetDlgItemInt(IDC_EDIT_CD45MAXTH);
	UpdateData(true);
}

Mat gray2pseudocolor(const Mat& scaledGray)
{
	Mat outputPseudocolor(scaledGray.size(), CV_8UC3);
	unsigned char grayValue;
	for (int y = 0; y < scaledGray.rows; y++)
	{
		for (int x = 0; x < scaledGray.cols; x++)
		{
			grayValue = scaledGray.at<uchar>(y, x);
			Vec3b & pixel = outputPseudocolor.at<Vec3b>(y, x);
			//pixel[0] = abs(255 - grayValue);
			//pixel[1] = abs(127 - grayValue);
			//pixel[2] = abs(0 - grayValue);
			pixel[0] = abs(0);//B
			pixel[1] = abs(grayValue);//G
			pixel[2] = abs(grayValue);//R
		}
	}
	return outputPseudocolor;
}


Mat gray2pseudocolor3(const Mat& GrayBlue,const Mat& GrayRed,const Mat& GrayGreen)
{
	Mat outputPseudocolor(GrayBlue.size(), CV_8UC3);
	unsigned char grayValueBlue,grayValueRed,grayValueGreen;
	for (int y = 0; y < GrayBlue.rows; y++)
	{
		for (int x = 0; x < GrayBlue.cols; x++)
		{
			grayValueBlue = GrayBlue.at<uchar>(y, x);
			grayValueRed = GrayRed.at<uchar>(y, x);
			grayValueGreen = GrayGreen.at<uchar>(y, x);
			Vec3b & pixel = outputPseudocolor.at<Vec3b>(y, x);
			//pixel[0] = abs(255 - grayValue);
			//pixel[1] = abs(127 - grayValue);
			//pixel[2] = abs(0 - grayValue);
			pixel[0] = abs(grayValueBlue);
			pixel[1] = 0;//G
			pixel[2] = abs(grayValueRed);//
		}
	}
	return outputPseudocolor;
}




void CCTCCellDlg::OnBnClickedProc()
{
	//MergePics(m_srcGreenImg);
	Mat grayB,grayR,grayG;
	cvtColor(m_srcDAPIImg,grayB,CV_BGR2GRAY);
	cvtColor(m_srcFITCImg,grayR,CV_BGR2GRAY);
	cvtColor(m_srcGreenImg,grayG,CV_BGR2GRAY);
	Mat blueDAPI,redFITC,greenCD45,addWResult;
	double alpha = 0.5; 
	double beta =  0.5;
	Mat result1 = gray2pseudocolor(grayG);
	Mat result = gray2pseudocolor3(grayB,grayR,grayG);
	Mat blue(grayB.rows,grayB.cols,CV_8UC3,Scalar(255,0,0));
	Mat red(grayB.rows,grayB.cols,CV_8UC3,Scalar(0,0,255));
	Mat green(grayB.rows,grayB.cols,CV_8UC3,Scalar(0,255,0));
	cv::bitwise_and(blue,m_srcDAPIImg,blueDAPI);
	cv::bitwise_and(red,m_srcFITCImg,redFITC);
	addWeighted( result, alpha, result1, beta, 0.0,addWResult);
	ProcessCTC();

}


void CCTCCellDlg::OnSize(UINT nType, int cx, int cy)
{
	RECT dlgRect;
	if(dlgOriginalRect.bottom != 0)
	{
		GetClientRect(&dlgRect);
		if(dlgRect.bottom < (dlgOriginalRect.bottom - 45) || dlgRect.right < (dlgOriginalRect.right- 60))
			return;
	}
	CDialogEx::OnSize(nType, cx, cy);

	// TODO: 在此加入您的訊息處理常式程式碼
	if(nType==SIZE_RESTORED||nType==SIZE_MAXIMIZED)//窗体大小发生变动。处理函数resize
	{
		RECT ItemRect;
		LONG Height, Width;
		CWnd* pDlgItem;

		GetClientRect(&dlgRect);
		if(dlgOriginalRect.bottom == 0)
		{
			dlgOriginalRect = dlgRect;
			dlgPreviousRect = dlgRect;
		}
		else
		{
			Height = dlgRect.bottom - dlgPreviousRect.bottom;
			Width = dlgRect.right - dlgPreviousRect.right;
			dlgPreviousRect = dlgRect;
		}

		pDlgItem = GetDlgItem(IDC_STATICGROUP);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_STATIC_PREVIEW);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_STATIC_DAPITHRESHOLD);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_STATIC_FITCTHRESHOLD);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_CD45_THRESH);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}
		pDlgItem = GetDlgItem(IDC_EDIT_CD45MAXTH);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}
		pDlgItem = GetDlgItem(IDC_EDIT_HOECHSTMAXTH);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}
		pDlgItem = GetDlgItem(IDC_EDIT_EPCAMMAXTH);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		


		pDlgItem = GetDlgItem(IDC_STATIC_DAPI_MIN);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_STATIC_DAPI_MAX);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_STATIC_FITC_MIN);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_STATIC_FITC_MAX);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_STATIC_CD45_SIZE);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_PREVIEW_COMBO);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_EDIT_DAPITHRESHOLD);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_EDIT_FITCTHRESHOLD);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_EDIT_CD45TH);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_EDIT_CD45_MAX);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_STATIC_1);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_STATIC_2);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_STATIC_3);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_EDIT_CD45_MIN);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_EDIT_DAPI_MIN);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_SPIN_DAPI_MIN);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_EDIT_DAPI_MAX);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}
		pDlgItem = GetDlgItem(IDC_STATIC_DAPITHRESHOLD2);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}
		pDlgItem = GetDlgItem(IDC_STATIC_DAPITHRESHOLD3);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}		
		pDlgItem = GetDlgItem(IDC_EDIT_DB);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}				
		pDlgItem = GetDlgItem(IDC_EDIT_FB);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}				
		pDlgItem = GetDlgItem(IDC_STATIC_FDBRNG);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}				
			
		//========================================
		pDlgItem = GetDlgItem(IDC_BUTTON3);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}
		pDlgItem = GetDlgItem(IDC_BUTTON4);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}
		pDlgItem = GetDlgItem(IDC_BUTTON5);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}
		pDlgItem = GetDlgItem(IDC_BTN_PRC_DAPI);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}
		pDlgItem = GetDlgItem(IDC_BTN_PRC_FITC);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}		
		pDlgItem = GetDlgItem(IDC_SPIN_DAPI_MAX);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_EDIT_FITC_MIN);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_SPIN_FITC_MIN);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_EDIT_FITC_MAX);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_SPIN_FITC_MAX);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(ID_LOADPROFILE);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(ID_SAVEPROFILE);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(ID_PROC);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.top += Height;
			ItemRect.bottom += Height;
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_BTN_P3);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.top += Height;
			ItemRect.bottom += Height;
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}	

		pDlgItem = GetDlgItem(IDC_EDT_DKEY);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.top += Height;
			ItemRect.bottom += Height;
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}
		pDlgItem = GetDlgItem(IDC_EDT_FKEY);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.top += Height;
			ItemRect.bottom += Height;
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}
		pDlgItem = GetDlgItem(IDC_PROCESSALL);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.top += Height;
			ItemRect.bottom += Height;
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(ID_LOAD_DAPI);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.top += Height;
			ItemRect.bottom += Height;
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}
		
		pDlgItem = GetDlgItem(ID_LOAD_FITC);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.top += Height;
			ItemRect.bottom += Height;
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_STATIC_ACTION);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.top += Height;
			ItemRect.bottom += Height;
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_LOAD_GREEN);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.top += Height;
			ItemRect.bottom += Height;
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_CLEAR);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.top += Height;
			ItemRect.bottom += Height;
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(ID_CONFIG);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.top += Height;
			ItemRect.bottom += Height;
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}
		pDlgItem = GetDlgItem(IDC_BTNLOG);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.top += Height;
			ItemRect.bottom += Height;
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}
		pDlgItem = GetDlgItem(IDOK);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.top += Height;
			ItemRect.bottom += Height;
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_VERSION);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.top += Height;
			ItemRect.bottom += Height;
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_BTN_SAVEIMAGE);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.top += Height;
			ItemRect.bottom += Height;
			ItemRect.left += Width;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}
		
		pDlgItem = GetDlgItem(IDC_VIEWPIC);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.bottom += Height;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		pDlgItem = GetDlgItem(IDC_PROGRESS);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.top += Height;
			ItemRect.bottom += Height;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}


		pDlgItem = GetDlgItem(IDC_EDT_OUTPUT);
		//pDlgItem = GetDlgItem(IDC_LIST3);
		if(pDlgItem!=NULL)
		{
			pDlgItem->GetWindowRect(&ItemRect);  
			ScreenToClient(&ItemRect);
			ItemRect.top += Height;
			ItemRect.bottom += Height;
			ItemRect.right += Width;
			pDlgItem->MoveWindow(&ItemRect,1);
		}

		InvalidateRect(&dlgRect, TRUE);
//		if(DAPIFilePathName.IsEmpty()==FALSE && FITCFilePathName.IsEmpty()==FALSE)
//			OnBnClickedProc();
	}
}


void CCTCCellDlg::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
	// TODO: 在此加入您的訊息處理常式程式碼和 (或) 呼叫預設值

	CDialogEx::OnHScroll(nSBCode, nPos, pScrollBar);
}


void CCTCCellDlg::OnChangeEditDAPIThreshold()
{
	int pos = GetDlgItemInt(IDC_EDIT_DAPITHRESHOLD);
	if(DAPIFilePathName.IsEmpty()==FALSE && FITCFilePathName.IsEmpty()==FALSE)
	{
		mComboPreview.SetCurSel(2);
		ProcessDAPI();
	}
}

void CCTCCellDlg::OnEnChangeEditFITCThreshold()
{
	int pos = GetDlgItemInt(IDC_EDIT_FITCTHRESHOLD);
	if(DAPIFilePathName.IsEmpty()==FALSE && FITCFilePathName.IsEmpty()==FALSE)
	{
		mComboPreview.SetCurSel(3);
		ProcessFITC();
	}
}


void CCTCCellDlg::OnEnChangeEditDAPIMin()
{
	nCellSizeDAPIMin = GetDlgItemInt(IDC_EDIT_DAPI_MIN);
	if(DAPIFilePathName.IsEmpty()==FALSE && FITCFilePathName.IsEmpty()==FALSE)
	{
		mComboPreview.SetCurSel(2);
		ProcessDAPI();
	}
}


void CCTCCellDlg::OnEnChangeEditDAPIMax()
{
	nCellSizeDAPIMax = GetDlgItemInt(IDC_EDIT_DAPI_MAX);
	if(DAPIFilePathName.IsEmpty()==FALSE && FITCFilePathName.IsEmpty()==FALSE)
	{
		mComboPreview.SetCurSel(2);
		ProcessDAPI();
	}
}

void CCTCCellDlg::OnEnChangeEditFITCMin()
{
	nCellSizeFITCMin = GetDlgItemInt(IDC_EDIT_FITC_MIN);
	if(DAPIFilePathName.IsEmpty()==FALSE && FITCFilePathName.IsEmpty()==FALSE)
	{
		mComboPreview.SetCurSel(3);
		ProcessFITC();
	}
}


void CCTCCellDlg::OnEnChangeEditFITCMax()
{
	nCellSizeFITCMax = GetDlgItemInt(IDC_EDIT_FITC_MAX);
	if(DAPIFilePathName.IsEmpty()==FALSE && FITCFilePathName.IsEmpty()==FALSE)
	{
		mComboPreview.SetCurSel(3);
		ProcessFITC();
	}
}

void CCTCCellDlg::OnEnChangeEditCd45Min()
{
	// TODO:  Add your control notification handler code here
	nCellSizeGreenMin = GetDlgItemInt(IDC_EDIT_CD45_MIN);
}


void CCTCCellDlg::OnEnChangeEditCd45Max()
{
	// TODO:  Add your control notification handler code here
	nCellSizeGreenMax = GetDlgItemInt(IDC_EDIT_CD45_MAX);
}


void CCTCCellDlg::OnEnChangeEditCd45th()
{
	// TODO:  Add your control notification handler code here

}



void CCTCCellDlg::OnDeltaposSpinDAPIMin(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMUPDOWN pNMUpDown = reinterpret_cast<LPNMUPDOWN>(pNMHDR);
	*pResult = 0;
	// TODO: 在此加入控制項告知處理常式程式碼
	if(pNMUpDown->iDelta == -1) 
	{
		nCellSizeDAPIMin++;
		SetDlgItemInt(IDC_EDIT_DAPI_MIN, nCellSizeDAPIMin);  
		if(DAPIFilePathName.IsEmpty()==FALSE && FITCFilePathName.IsEmpty()==FALSE)
		{
			mComboPreview.SetCurSel(2);
			ProcessDAPI();
		}
	}
	else if(pNMUpDown->iDelta == 1) 
	{
		nCellSizeDAPIMin--;
		if(nCellSizeDAPIMin < 0)
			nCellSizeDAPIMin = 0;
		SetDlgItemInt(IDC_EDIT_DAPI_MIN, nCellSizeDAPIMin);  
		if(DAPIFilePathName.IsEmpty()==FALSE && FITCFilePathName.IsEmpty()==FALSE)
		{
			mComboPreview.SetCurSel(2);
			ProcessDAPI();
		}
	}
	*pResult = 0;
}


void CCTCCellDlg::OnDeltaposSpinDAPIMax(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMUPDOWN pNMUpDown = reinterpret_cast<LPNMUPDOWN>(pNMHDR);
	*pResult = 0;
	// TODO: 在此加入控制項告知處理常式程式碼
	if(pNMUpDown->iDelta == -1) 
	{
		nCellSizeDAPIMax++;
		SetDlgItemInt(IDC_EDIT_DAPI_MAX, nCellSizeDAPIMax);
		if(DAPIFilePathName.IsEmpty()==FALSE && FITCFilePathName.IsEmpty()==FALSE)
		{
			mComboPreview.SetCurSel(2);
			ProcessDAPI();
		}
	}
	else if(pNMUpDown->iDelta == 1) 
	{
		nCellSizeDAPIMax--;
		if(nCellSizeDAPIMax < 0)
			nCellSizeDAPIMax = 0;
		SetDlgItemInt(IDC_EDIT_DAPI_MAX, nCellSizeDAPIMax);
		if(DAPIFilePathName.IsEmpty()==FALSE && FITCFilePathName.IsEmpty()==FALSE)
		{
			mComboPreview.SetCurSel(2);
			ProcessDAPI();
		}
	}
	*pResult = 0;
}




void CCTCCellDlg::OnDeltaposSpinFITCMin(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMUPDOWN pNMUpDown = reinterpret_cast<LPNMUPDOWN>(pNMHDR);
	*pResult = 0;
	// TODO: 在此加入控制項告知處理常式程式碼
	if(pNMUpDown->iDelta == -1) 
	{
		nCellSizeFITCMin++;
		SetDlgItemInt(IDC_EDIT_FITC_MIN, nCellSizeFITCMin);  
		if(DAPIFilePathName.IsEmpty()==FALSE && FITCFilePathName.IsEmpty()==FALSE)
		{
			mComboPreview.SetCurSel(3);
			ProcessFITC();
		}
	}
	else if(pNMUpDown->iDelta == 1) 
	{
		nCellSizeFITCMin--;
		if(nCellSizeFITCMin < 0)
			nCellSizeFITCMin = 0;
		SetDlgItemInt(IDC_EDIT_FITC_MIN, nCellSizeFITCMin);  
		if(DAPIFilePathName.IsEmpty()==FALSE && FITCFilePathName.IsEmpty()==FALSE)
		{
			mComboPreview.SetCurSel(3);
			ProcessFITC();
		}
	}
	*pResult = 0;
}


void CCTCCellDlg::OnDeltaposSpinFITCMax(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMUPDOWN pNMUpDown = reinterpret_cast<LPNMUPDOWN>(pNMHDR);
	*pResult = 0;
	// TODO: 在此加入控制項告知處理常式程式碼
	// TODO: 在此加入控制項告知處理常式程式碼
	if(pNMUpDown->iDelta == -1) 
	{
		nCellSizeFITCMax++;
		SetDlgItemInt(IDC_EDIT_FITC_MAX, nCellSizeFITCMax);
		if(DAPIFilePathName.IsEmpty()==FALSE && FITCFilePathName.IsEmpty()==FALSE)
		{
			mComboPreview.SetCurSel(3);
			ProcessFITC();
		}
	}
	else if(pNMUpDown->iDelta == 1) 
	{
		nCellSizeFITCMax--;
		if(nCellSizeFITCMax < 0)
			nCellSizeFITCMax = 0;
		SetDlgItemInt(IDC_EDIT_FITC_MAX, nCellSizeFITCMax);
		if(DAPIFilePathName.IsEmpty()==FALSE && FITCFilePathName.IsEmpty()==FALSE)
		{
			mComboPreview.SetCurSel(3);
			ProcessFITC();
		}
	}
	*pResult = 0;
}


void CCTCCellDlg::OnCbnSelchangePreviewCombo()
{
	// TODO: 在此加入控制項告知處理常式程式碼
	switch(mComboPreview.GetCurSel())
	{
		case 0:
			if(m_srcDAPIImg.cols>0)
			{
				m_staticView.SetImage(m_srcDAPIImg);
			}
			break;
		case 1:
			if(m_srcFITCImg.cols>0)
			{
				m_staticView.SetImage(m_srcFITCImg);
			}
			break;
		case 2:
			if(m_srcDAPIImg.cols>0)
			{
				ProcessDAPI();
				//m_staticView.SetImage(m_of.m_curDAPIProcess);
			}
			break;
		case 3:
			if(m_srcFITCImg.cols>0)
			{
				ProcessFITC();
				//m_staticView.SetImage(m_of.m_curFITCProcess);
			}
			break;
		case 4:
			if(m_srcDAPIImg.cols>0 && m_srcFITCImg.cols>0)
			{
				OnBnClickedProc();
			}
			break;
		case 5:
			if(m_srcGreenImg.cols>0)
			{
				ProcessGreen();
				//m_staticView.SetImage(m_of.m_curGreenProcess);
			}
			break;
		default:
			break;

	}
}




void CCTCCellDlg::OnBnClickedOk()
{
	// TODO: 在此加入控制項告知處理常式程式碼
	CDialogEx::OnOK();
/*
	if(lpSrcImg!=NULL)
		cvReleaseImage(&lpSrcImg);
	if(lpSrcDAPIImg!=NULL)
		cvReleaseImage(&lpSrcDAPIImg);
	if(lpSrcFITCImg!=NULL)
		cvReleaseImage(&lpSrcFITCImg);
*/
}

void CCTCCellDlg::saveProFile(CString strFilePath)
{
	if(strFilePath.Find(".cfg") == -1)
		strFilePath += _T(".cfg");

	CFile cf;
	CFileException fe;
	TCHAR szWriteBuf[100];
	int number;
	if(cf.Open(strFilePath,CFile::modeCreate|CFile::modeWrite,&fe) != 0)
	{
		strcpy(szWriteBuf,_T("Hoechst Threshold:"));
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		number = GetDlgItemInt(IDC_EDIT_DAPITHRESHOLD);
		_itoa(number,szWriteBuf,10);
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		cf.Write(_T("\r\n"),2);

		strcpy(szWriteBuf,_T("EpCAM Threshold:"));
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		number = GetDlgItemInt(IDC_EDIT_FITCTHRESHOLD);
		_itoa(number,szWriteBuf,10);
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		cf.Write(_T("\r\n"),2);

		strcpy(szWriteBuf,_T("CD45 Threshold:"));
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		number = GetDlgItemInt(IDC_EDIT_CD45TH);
		_itoa(number,szWriteBuf,10);
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		cf.Write(_T("\r\n"),2);

		strcpy(szWriteBuf,_T("Hoechst Threshold Max:"));
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		number = GetDlgItemInt(IDC_EDIT_HOECHSTMAXTH);
		_itoa(number,szWriteBuf,10);
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		cf.Write(_T("\r\n"),2);

		strcpy(szWriteBuf,_T("EpCAM Threshold Max:"));
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		number = GetDlgItemInt(IDC_EDIT_EPCAMMAXTH);
		_itoa(number,szWriteBuf,10);
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		cf.Write(_T("\r\n"),2);

		strcpy(szWriteBuf,_T("CD45 Threshold Max:"));
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		number = GetDlgItemInt(IDC_EDIT_CD45MAXTH);
		_itoa(number,szWriteBuf,10);
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		cf.Write(_T("\r\n"),2);

		strcpy(szWriteBuf,_T("Hoechst Cell Size(Min):"));
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		number = GetDlgItemInt(IDC_EDIT_DAPI_MIN);
		_itoa(number,szWriteBuf,10);
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		cf.Write(_T("\r\n"),2);

		strcpy(szWriteBuf,_T("Hoechst Cell Size(Max):"));
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		number = GetDlgItemInt(IDC_EDIT_DAPI_MAX);
		_itoa(number,szWriteBuf,10);
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		cf.Write(_T("\r\n"),2);

		strcpy(szWriteBuf,_T("EpCAM Cell Size(Min):"));
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		number = GetDlgItemInt(IDC_EDIT_FITC_MIN);
		_itoa(number,szWriteBuf,10);
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		cf.Write(_T("\r\n"),2);

		strcpy(szWriteBuf,_T("EpCAM Cell Size(Max):"));
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		number = GetDlgItemInt(IDC_EDIT_FITC_MAX);
		_itoa(number,szWriteBuf,10);
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		cf.Write(_T("\r\n"),2);

		strcpy(szWriteBuf,_T("CD45 Cell Size(Min):"));
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		number = GetDlgItemInt(IDC_EDIT_CD45_MIN);
		_itoa(number,szWriteBuf,10);
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		cf.Write(_T("\r\n"),2);

		strcpy(szWriteBuf,_T("CD45 Cell Size(Max):"));
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		number = GetDlgItemInt(IDC_EDIT_CD45_MAX);
		_itoa(number,szWriteBuf,10);
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		cf.Write(_T("\r\n"),2);

		strcpy(szWriteBuf,_T("EpCAM Cell Confidence:"));
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		number = GetDlgItemInt(IDC_EDIT_FB);
		_itoa(number,szWriteBuf,10);
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		cf.Write(_T("\r\n"),2);

		strcpy(szWriteBuf,_T("Hoechst Cell Confidence:"));
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		number = GetDlgItemInt(IDC_EDIT_DB);
		_itoa(number,szWriteBuf,10);
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		cf.Write(_T("\r\n"),2);

		strcpy(szWriteBuf,_T("Ignore Slot Num:"));
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		number = m_of.m_sConfig.nIgnoreNum;//GetDlgItemInt(IDC_EDIT_DB);
		_itoa(number,szWriteBuf,10);
		cf.Write(szWriteBuf,strlen(szWriteBuf));
		cf.Write(_T("\r\n"),2);

		cf.Close();
	}
}

void CCTCCellDlg::OnBnClickedSaveprofile()
{
	// TODO: 在此加入控制項告知處理常式程式碼
	CString strFilePath;
	CFileDialog  fDlg(FALSE,NULL,NULL,OFN_CREATEPROMPT | OFN_OVERWRITEPROMPT,"Config Files(*.cfg)|*.cfg||");
	if(fDlg.DoModal() == IDOK)//是否打开成功
	{
		strFilePath =  fDlg.GetPathName();//取得文件路径及文件名
		saveProFile(strFilePath);
	}
}


void CCTCCellDlg::OnBnClickedLoadprofile()
{
	// TODO: 在此加入控制項告知處理常式程式碼
	CString strFilePath;
	CFileDialog  fDlg(TRUE,NULL,NULL,OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,"Config Files(*.cfg)|*.cfg||");
	if(fDlg.DoModal() == IDOK)//是否打开成功
	{
		strFilePath =  fDlg.GetPathName();//取得文件路径及文件名
		CFile cf;
		CFileException fe;
		TCHAR szReadBuf[1000];
		CString strReadBuf, subString;
		int number, valueCfg;
		if(cf.Open(strFilePath,CFile::modeRead,&fe) != 0)
		{
			memset(szReadBuf,0,1000);
			cf.Read(szReadBuf,1000);
			strReadBuf = szReadBuf;

			number = strReadBuf.Find(_T("Hoechst Threshold:"))+strlen(_T("Hoechst Threshold:"));
			number = strReadBuf.GetLength() - number;
			subString = strReadBuf.Right(number);
			number = subString.Find(_T("\r\n"));
			subString.Left(number);
			valueCfg = atoi(subString.GetBuffer());
			SetDlgItemInt(IDC_EDIT_DAPITHRESHOLD,valueCfg),

			number = strReadBuf.Find(_T("EpCAM Threshold:"))+strlen(_T("EpCAM Threshold:"));
			number = strReadBuf.GetLength() - number;
			subString = strReadBuf.Right(number);
			number = subString.Find(_T("\r\n"));
			subString.Left(number);
			valueCfg = atoi(subString.GetBuffer());
			SetDlgItemInt(IDC_EDIT_FITCTHRESHOLD,valueCfg),

			number = strReadBuf.Find(_T("CD45 Threshold:"))+strlen(_T("CD45 Threshold:"));
			number = strReadBuf.GetLength() - number;
			subString = strReadBuf.Right(number);
			number = subString.Find(_T("\r\n"));
			subString.Left(number);
			valueCfg = atoi(subString.GetBuffer());
			SetDlgItemInt(IDC_EDIT_CD45TH,valueCfg),

			number = strReadBuf.Find(_T("Hoechst Threshold Max:"))+strlen(_T("Hoechst Threshold Max:"));
			number = strReadBuf.GetLength() - number;
			subString = strReadBuf.Right(number);
			number = subString.Find(_T("\r\n"));
			subString.Left(number);
			valueCfg = atoi(subString.GetBuffer());
			SetDlgItemInt(IDC_EDIT_HOECHSTMAXTH,valueCfg),

			number = strReadBuf.Find(_T("EpCAM Threshold Max:"))+strlen(_T("EpCAM Threshold Max:"));
			number = strReadBuf.GetLength() - number;
			subString = strReadBuf.Right(number);
			number = subString.Find(_T("\r\n"));
			subString.Left(number);
			valueCfg = atoi(subString.GetBuffer());
			SetDlgItemInt(IDC_EDIT_EPCAMMAXTH,valueCfg),

			number = strReadBuf.Find(_T("CD45 Threshold Max:"))+strlen(_T("CD45 Threshold Max:"));
			number = strReadBuf.GetLength() - number;
			subString = strReadBuf.Right(number);
			number = subString.Find(_T("\r\n"));
			subString.Left(number);
			valueCfg = atoi(subString.GetBuffer());
			SetDlgItemInt(IDC_EDIT_CD45MAXTH,valueCfg),

			number = strReadBuf.Find(_T("Hoechst Cell Size(Min):"))+strlen(_T("Hoechst Cell Size(Min):"));
			number = strReadBuf.GetLength() - number;
			subString = strReadBuf.Right(number);
			number = subString.Find(_T("\r\n"));
			subString.Left(number);
			valueCfg = atoi(subString.GetBuffer());
			SetDlgItemInt(IDC_EDIT_DAPI_MIN,valueCfg),

			number = strReadBuf.Find(_T("Hoechst Cell Size(Max):"))+strlen(_T("Hoechst Cell Size(Max):"));
			number = strReadBuf.GetLength() - number;
			subString = strReadBuf.Right(number);
			number = subString.Find(_T("\r\n"));
			subString.Left(number);
			valueCfg = atoi(subString.GetBuffer());
			SetDlgItemInt(IDC_EDIT_DAPI_MAX,valueCfg),

			number = strReadBuf.Find(_T("EpCAM Cell Size(Min):"))+strlen(_T("EpCAM Cell Size(Min):"));
			number = strReadBuf.GetLength() - number;
			subString = strReadBuf.Right(number);
			number = subString.Find(_T("\r\n"));
			subString.Left(number);
			valueCfg = atoi(subString.GetBuffer());
			SetDlgItemInt(IDC_EDIT_FITC_MIN,valueCfg),

			number = strReadBuf.Find(_T("EpCAM Cell Size(Max):"))+strlen(_T("EpCAM Cell Size(Max):"));
			number = strReadBuf.GetLength() - number;
			subString = strReadBuf.Right(number);
			number = subString.Find(_T("\r\n"));
			subString.Left(number);
			valueCfg = atoi(subString.GetBuffer());
			SetDlgItemInt(IDC_EDIT_FITC_MAX,valueCfg),

			number = strReadBuf.Find(_T("CD45 Cell Size(Min):"))+strlen(_T("CD45 Cell Size(Min):"));
			number = strReadBuf.GetLength() - number;
			subString = strReadBuf.Right(number);
			number = subString.Find(_T("\r\n"));
			subString.Left(number);
			valueCfg = atoi(subString.GetBuffer());
			SetDlgItemInt(IDC_EDIT_CD45_MIN,valueCfg),

			number = strReadBuf.Find(_T("CD45 Cell Size(Max):"))+strlen(_T("CD45 Cell Size(Max):"));
			number = strReadBuf.GetLength() - number;
			subString = strReadBuf.Right(number);
			number = subString.Find(_T("\r\n"));
			subString.Left(number);
			valueCfg = atoi(subString.GetBuffer());
			SetDlgItemInt(IDC_EDIT_CD45_MAX,valueCfg),

			number = strReadBuf.Find(_T("EpCAM Cell Confidence:"))+strlen(_T("EpCAM Cell Confidence:"));
			number = strReadBuf.GetLength() - number;
			subString = strReadBuf.Right(number);
			number = subString.Find(_T("\r\n"));
			subString.Left(number);
			valueCfg = atoi(subString.GetBuffer());
			if(valueCfg>=10 && valueCfg<101)
				SetDlgItemInt(IDC_EDIT_FB,valueCfg),

			number = strReadBuf.Find(_T("Hoechst Cell Confidence:"))+strlen(_T("Hoechst Cell Confidence:"));
			number = strReadBuf.GetLength() - number;
			subString = strReadBuf.Right(number);
			number = subString.Find(_T("\r\n"));
			subString.Left(number);
			valueCfg = atoi(subString.GetBuffer());
			if(valueCfg>=10 && valueCfg<101)
				SetDlgItemInt(IDC_EDIT_DB,valueCfg),

			number = strReadBuf.Find(_T("Ignore Slot Num:"))+strlen(_T("Ignore Slot Num:"));
			number = strReadBuf.GetLength() - number;
			subString = strReadBuf.Right(number);
			number = subString.Find(_T("\r\n"));
			subString.Left(number);
			valueCfg = atoi(subString.GetBuffer());
			if(valueCfg>10 && valueCfg<101)
				m_of.m_sConfig.nIgnoreNum = valueCfg,
			cf.Close();

			m_of.ClearCellProfile(0);
			m_of.ClearCellProfile(1);
			m_of.ClearCellProfile(2);
			m_of.ClearCellProfile(3);
		}
	}
}

/*
void CCTCCellDlg::OnBnClickedButton1()
{

}
*/

LRESULT CCTCCellDlg::OnMsgShowLogs(WPARAM wp,LPARAM lp)
{
	// TODO: Add your control notification handler code here

	CString strLogs = (char*)lp;

	strLogs += "\r\n";
  
	m_viewprocess += strLogs;  
  
	//GetDlgItem(IDC_EDIT_LOG)->SetFont(&typeNameFont); //设置字体  
	GetDlgItemText(IDC_EDT_OUTPUT, m_viewprocess);  
	long len=m_viewprocess.GetLength();  
	((CEdit*)GetDlgItem(IDC_EDT_OUTPUT))->SetSel(len,len,true);  
	((CEdit*)GetDlgItem(IDC_EDT_OUTPUT))->ReplaceSel(strLogs);  

	len=m_viewprocess.GetLength();
	m_logDlg->m_edtLog.SetSel(len,len,true);
	m_logDlg->m_edtLog.ReplaceSel(strLogs);

	//GetDlgItem(IDC_EDT_OUTPUT)->UpdateWindow();  
	return 0;
}

void CCTCCellDlg::OnBnClickedButton2()
{
	// TODO: Add your control notification handler code here
	((CEdit*)GetDlgItem(IDC_EDT_OUTPUT))->SetWindowText("");
}


void CCTCCellDlg::OnBnClickedBtnSaveimage()
{
	// TODO: Add your control notification handler code here
	SaveLogFile("OnBnClickedBtnSaveimage in");
	CString strFileName;
	COleDateTime t = COleDateTime::GetCurrentTime();
	strFileName.Format("%s",t.Format("%Y%m%d-%M%S"));

	CString strDirec;
	TCHAR direc[MAX_PATH] = {0};
	 
	GetCurrentDirectory(MAX_PATH,direc);
	strDirec=(direc);
	strDirec.Append("\\ProcessImage");
	if(!FolderExist(strDirec))
	CreateFolder(strDirec);

	int nPos = DAPIFilePathName.ReverseFind('\\');
	CString sDFileName=DAPIFilePathName.Right(DAPIFilePathName.GetLength()-nPos-1);   
	if(m_of.m_curDAPIProcess.cols>0){
		Mat a = m_of.m_curDAPIProcess;
		CString strImagePath = strDirec+"\\DAPI_"+strFileName+sDFileName;
		imwrite(strImagePath.GetBuffer(),m_of.m_curDAPIProcess);   
		//return;
	}

	if(m_of.m_curFITCProcess.cols>0){
		CString strImagePath = strDirec+"\\FITC_"+strFileName+sDFileName;
		imwrite(strImagePath.GetBuffer(),m_of.m_curFITCProcess);  
		//return;
	}

	if(m_of.m_curGreenProcess.cols>0){
		CString strImagePath = strDirec+"\\CD45_"+strFileName+sDFileName;
		imwrite(strImagePath.GetBuffer(),m_of.m_curGreenProcess);  
		//return;
	}

	if(m_of.m_finalResD.cols>0)
	{
		CString strImagePath = strDirec+"\\Result_"+strFileName+"_D"+sDFileName;
		imwrite(strImagePath.GetBuffer(),m_of.m_finalResD);  
	}
	if(m_of.m_finalResF.cols>0)
	{
		CString strImagePath = strDirec+"\\Result_"+strFileName+"_F"+sDFileName;
		imwrite(strImagePath.GetBuffer(),m_of.m_finalResF);  
	}
	//return;
	SaveLogFile("OnBnClickedBtnSaveimage out");


}

void getHSV(Mat src)
{
      Mat src0=src;  
      Mat src1=src;  
      Mat m=src;;   
  
//分离出H S V 各个分量  
      Mat h_plane;  
      Mat s_plane;  
      Mat v_plane;  
      Mat dst;  
//把RGB图像转化为HSV图  
      blur(src,src,Size(3,3),Point(-1,-1));  
      cvtColor(src, dst, CV_RGB2HSV )   ;   
      cvtColor(src, src, CV_RGB2GRAY );  
      h_plane.create(src.size(),src.type());  
      s_plane.create(src.size(),src.type());  
      v_plane.create(src.size(),src.type());  
//提取HSV中的各分量，然后对图像进行二值化处理  
      vector<Mat>hsv_planes;  
      split(dst, hsv_planes );  
      h_plane=hsv_planes[0];  
      s_plane=hsv_planes[1];  
      v_plane=hsv_planes[2];  
}

void CCTCCellDlg::OnBnClickedButton4()
{
	// TODO: Add your control notification handler code here
	if(m_srcDAPIImg.cols==0)
		return;
	Mat DAPIImage = m_srcDAPIImg.clone();
	//getHSV(DAPIImage);



	Mat DAPIImageGray;
	cvtColor(DAPIImage,DAPIImage,CV_BGR2GRAY);
	//blur( DAPIImage, DAPIImage, Size(3,3) );
	MatND hist;
	const int channels[1]={0};
	const int histSize[1]={256};
	float hranges[2]={0,255};
	const float* ranges[1]={hranges};
	calcHist(&DAPIImage,1,channels,Mat(),hist,1,histSize,ranges);
	Mat histimg = m_of.getHistImg(hist);
	//imshow("histIMG", histimg);
	int nTh = m_of.IAC_GetOptimalThresh(DAPIImage);
	Mat dst1,dst2;
	//adaptiveThreshold(DAPIImage,dst1,255,ADAPTIVE_THRESH_MEAN_C,THRESH_BINARY,5,2);
	//adaptiveThreshold(DAPIImage,dst2,255,ADAPTIVE_THRESH_GAUSSIAN_C,THRESH_BINARY,5,2);
	//m_of.deepFind(DAPIImage,30,50,20);
	//int nTh1 = m_of.IAC_GetOptimalThresh(imgResult);
	if(nTh==0)
		nTh = 5;
	mComboPreview.SetCurSel(2);
	SetDlgItemInt(IDC_EDIT_DAPITHRESHOLD, nTh);  
	ProcessDAPI();
}


void CCTCCellDlg::OnBnClickedButton5()
{
	// TODO: Add your control notification handler code here
	// cvSmooth(lpSrcFITCImg,lpSrcFITCImg,CV_GAUSSIAN,3,3,0,0);
	if(m_srcFITCImg.cols==0)
		return;

	cv::Mat th,th1,dilation, erosion,blurdst;
	Mat FITCImage = m_srcFITCImg.clone();
	cvtColor(FITCImage,FITCImage,CV_BGR2GRAY);
	blur(FITCImage,blurdst,Size(3,3),Point(-1,-1));


	//threshold(FITCImage,th,25,255,cv::THRESH_BINARY);
	threshold(blurdst,th1,19,255,cv::THRESH_BINARY);

   //cv::dilate(FITCImage, dilation, cv::Mat(), cv::Point(-1,-1), 3);
   //cv::erode(dilation, erosion, cv::Mat());
   //cv::Mat border(FITCImage.size(), CV_8U, cv::Scalar(0));
   //border = dilation - erosion;

	cv::erode(th1,erosion,cv::Mat());//腐蚀
    cv::dilate(erosion,dilation,cv::Mat());//膨胀
	
	
	int nTh = m_of.IAC_GetOptimalThresh(FITCImage);
	//nTh = m_of.IAC_GetOptimalThresh(dilation);
	if(nTh==0)
		nTh = 35;
	//threshold(FITCImage,FITCImage,nTh,255,cv::THRESH_BINARY);
	SetDlgItemInt(IDC_EDIT_FITCTHRESHOLD, nTh);  
	mComboPreview.SetCurSel(3);
	ProcessFITC();
}

//檢體1_DAPI1
CString GetFileLRName(CString str,CString &strLeft, CString &strRight)
{
	int nPos = str.ReverseFind('\\');
	CString sPath=str.Left(nPos);   
	CString sFileName = str.Right(str.GetLength()-nPos-1);
	//nPos = sFileName.Find("p01");
	nPos = sFileName.ReverseFind('0');
	strLeft = sFileName.Left(nPos);
	strRight = sFileName.Right(sFileName.GetLength()-nPos-2);
	return sPath;
}

bool SortbyNumASC1(const CString& x, const CString& y)  
{  
	WCHAR buf1[255] = {0};
	WCHAR buf2[255] = {0};
	CStringW strWide1 = CT2CW(x); 
	wcscpy(buf1, strWide1); 

	CStringW strWide2 = CT2CW(y); 
	wcscpy(buf2, strWide2); 

	int nRet = StrCmpLogicalW(buf1,buf2);
	if(nRet==-1)
		return true;  
	else
		return false;
}  


CString CCTCCellDlg::GetFileNameByKeyWord(CString str, CString strKey, std::vector<CString> &fls)
{
	if (str.GetLength()<1)
		return "";
	int nPos = str.ReverseFind('\\');
	CString sPath=str.Left(nPos);   

	CFileFind finder;  

	BOOL bHaveFiles = finder.FindFile(sPath+'\\'+strKey);  
	while (bHaveFiles)  
	{  
		bHaveFiles = finder.FindNextFile();  
		fls.push_back(finder.GetFileName());  
	}  
	sort(fls.begin(), fls.end(), SortbyNumASC1); 
	
	int nMaxRows = m_of.m_nMaxRows;
	int nMaxCols = m_of.m_nMaxCols;

	if (fls.size()!=nMaxRows*nMaxCols)
	{
		fls.clear();
		std::vector<CString>(fls).swap(fls);
		return "";
	}
		

	for (int i=1;i<=nMaxRows;i++)
	{
		int nBeginIdx = (i-1)*nMaxCols;
		for (int cols=0;cols<nMaxCols/2;cols++)
		{
			if(i%2==0)
			{
				CString strTemp = fls[nBeginIdx+cols];
				fls[nBeginIdx+cols] = fls[nBeginIdx+nMaxCols-cols-1];
				fls[nBeginIdx+nMaxCols-cols-1] = strTemp;
			}
		}

	}

	return sPath;
}


void SaveLogForWin10(CString strlog )
{
	CStdioFile file;
	BOOL ret = file.Open("LogSarah.txt",CFile::modeCreate | CFile::modeNoTruncate | CFile::modeWrite);
	if(ret==0)
		return;

	int nErr = ::GetLastError();
	if(nErr==32)
	{
		return;
	}

	if(nErr!=183)
	{
		CString strHEAD = "==================================Log Start============================================= \n";
		file.WriteString(strHEAD);
	}
	file.SeekToEnd();

	file.WriteString(strlog+L"\r\n");
	file.Close();
}
/*
Mat CCTCCellDlg::IACImRead(CString strPath)
{
	Mat cutRes;
	Mat src_img = imread(strPath.GetBuffer());
	cutRes = src_img(Range(1,src_img.rows-1),Range(1,src_img.cols-1));
	m_of.m_nPicWidth = src_img.cols-1-1;
	m_of.m_nPicHeight = src_img.rows-1-1;
	return cutRes;
	//return src_img;
}
*/
bool IsIgnroe(int index)
{
	int nFilterNum[] = {1,3,16,18,20,24,26,29,31,35,37,39,43,48,52,54,56,71};
	for (int i=0;i<18;i++)
	{
		if (nFilterNum[i]==index)
			return true;
	}
	return false;
}

void DoEvents()
{
	MSG msg; //定义一个MSG类型的变量
	while(PeekMessage(&msg,NULL,0,0,PM_REMOVE)) //获取消息并把该消息从消息队列中移除（防止重复响应）。
	{
		TranslateMessage(&msg);//翻译消息 在合适的机会产生char消息
		DispatchMessage(&msg); //将消息移交给过程函数
	}
}

void CCTCCellDlg::ProcessImageAll()
{
	CTime time;
	time = CTime::GetCurrentTime();
	CString sTime = time.Format("test start: %H:%M:%S:"); //ex: 9:12:02
	SaveLogFile(sTime);
	UpdateData();
	CString strFileName;
	COleDateTime t = COleDateTime::GetCurrentTime();
	CString strSampleName = "NA";
	int nPos = DAPIFilePathName.ReverseFind('\\');
	if (nPos!=-1)
	{
		CString strTemp = DAPIFilePathName.Left(nPos);
		nPos = strTemp.ReverseFind('\\');
		strTemp = strTemp.Left(nPos);

		int nPos0 = strTemp.ReverseFind('\\');
		if (nPos0!=-1)
			strSampleName = strTemp.Mid(nPos0,nPos-nPos0);
	}
	strFileName.Format("%s_TR_%s",strSampleName,t.Format("%Y%m%d-%M%S"));

	CString strDirec;
	TCHAR direc[MAX_PATH] = {0};
	 
	GetCurrentDirectory(MAX_PATH,direc);
	strDirec=(direc);
	strDirec.Append("\\ProcessAllData");
	strDirec.Append(strFileName);
	if(!FolderExist(strDirec))
	CreateFolder(strDirec);

	CreateFolder(strDirec+"\\Hoechst");
	CreateFolder(strDirec+"\\EpCAM");
	CreateFolder(strDirec+"\\CD45");
	CreateFolder(strDirec+"\\RESULT");

	m_of.Init();
	m_of.CTC_AI_Init();
	std::vector<CString> fileListDAPI,fileListFITC,fileListGreen;  

	CString strDAPIPath,strFITCPath,strGreenPath;
	if((nProcessType==0) ||(nProcessType==1))
		strDAPIPath = GetFileNameByKeyWord(DAPIFilePathName,m_edtDKey,fileListDAPI);//"檢體*_DAPI*.tif"
	if((nProcessType==0) ||(nProcessType==2))
		strFITCPath = GetFileNameByKeyWord(FITCFilePathName,m_edtFKey,fileListFITC);//"檢體*_FITC*.tif"
	
	strGreenPath = GetFileNameByKeyWord(GreenFilePathName,m_edtFKey,fileListGreen);

	if(fileListFITC.size()==0 && fileListDAPI.size()==0)
		return;

	if((fileListFITC.size()==0 || fileListDAPI.size()==0) && nProcessType==0)
		return;

	int nSize = m_of.m_nMaxCols * m_of.m_nMaxRows;
	//if ((nSize!=fileListFITC.size() || nSize!=fileListDAPI.size()) && nProcessType==0)
	//	return;

	for(int i=0;i<nSize;i++)
	{
		m_processAll.SetPos(i);
		DoEvents();
		if(fileListDAPI.size()>0)
		{
			CString strTemp = strDAPIPath+"\\"+fileListDAPI[i];
			//m_srcDAPIImg = imread(strTemp.GetBuffer());
			m_srcDAPIImg = m_of.ofImageRead(strTemp.GetBuffer());
			if(m_srcDAPIImg.cols==0)
				break;
			m_of.m_DAPIFileName= fileListDAPI[i];
		}
		if(fileListFITC.size()>0)
		{	
			CString strTemp = strFITCPath+"\\"+fileListFITC[i];
			//m_srcFITCImg = imread(strTemp.GetBuffer());
			m_srcFITCImg = m_of.ofImageRead(strTemp.GetBuffer());
			if(m_srcFITCImg.cols==0)
				break;
			m_of.m_FITCFileName = fileListFITC[i];
		}

		if(fileListGreen.size()>0)
		{	
			CString strTemp = strGreenPath+"\\"+fileListGreen[i];
			m_srcGreenImg = m_of.ofImageRead(strTemp.GetBuffer());
			if(m_srcGreenImg.cols==0)
				break;
			m_of.m_GreenFileName = fileListGreen[i];
		}
		
		if(nProcessType==0)
		{
			if (m_srcGreenImg.cols>0)
				ProcessCTCwithGreen(i);
			else
				ProcessCTC(i);
		}
		else if(nProcessType==1)
			ProcessDAPI();
		else
			ProcessFITC();

		CString strMergeImageName;
		strMergeImageName.Format(strDirec+"\\%02d",i+1);

		//if (IsIgnroe(i+1))
		{
			if(fileListDAPI.size()>0)
				m_of.SaveResultImage(strDirec+"\\", fileListDAPI[i],nProcessType);
			else
				m_of.SaveResultImage(strDirec+"\\", fileListFITC[i],nProcessType);
		}


		int DAPImeanAllCellBH = 0, DAPIaverAllCellSize = 0,FITCmeanAllCellBH = 0, FITCaverAllCellSize = 0;

		if(m_of.m_ceList[CTC_BLUE].arrCells.size()>0)
		{
			for(int idx=0;idx<m_of.m_ceList[CTC_BLUE].arrCells.size();idx++)
			{
				DAPIaverAllCellSize += m_of.m_ceList[CTC_BLUE].arrCells[idx].nCellSize;
				DAPImeanAllCellBH += m_of.m_ceList[CTC_BLUE].arrCells[idx].nCellMeanLight;
			}
			DAPIaverAllCellSize /= m_of.m_ceList[CTC_BLUE].arrCells.size();
			DAPImeanAllCellBH /= m_of.m_ceList[CTC_BLUE].arrCells.size();
		}

		if(m_of.m_ceList[CTC_RED].arrCells.size()>0)
		{
			for(int idx=0;idx<m_of.m_ceList[CTC_RED].arrCells.size();idx++)
			{
				FITCaverAllCellSize += m_of.m_ceList[CTC_RED].arrCells[idx].nCellSize;
				FITCmeanAllCellBH += m_of.m_ceList[CTC_RED].arrCells[idx].nCellMeanLight;
			}
			FITCaverAllCellSize /= m_of.m_ceList[CTC_RED].arrCells.size();
			FITCmeanAllCellBH /= m_of.m_ceList[CTC_RED].arrCells.size();
		}

		m_of.IacSaveOneSightData(strDirec + strFileName +".csv");
		m_of.IacSaveAllCellsData(CTC_BLUE,i,strDirec + strFileName+"_Hoechst.csv");
		m_of.IacSaveAllCellsData(CTC_RED,i,strDirec + strFileName+"_Epcam.csv");
		if(nProcessType==0)
			m_of.IacSaveCTCData(strDirec + strFileName+"_CTC.csv");
	}

	int nMCount = m_of.AnalyzeMergedPictures(strDirec+ strFileName+"_Merge.tif",CTC_RESULT);
	m_of.IacSaveOneSightData(strDirec+ strFileName +".csv",true);
	m_processAll.SetPos(100);

	/*
	bool bret = m_of.CheckIfRepeat(21,76);
	bret = m_of.CheckIfRepeat(21,77);
	bret = m_of.CheckIfRepeat(21,78);
	*/
	saveProFile(strDirec + "\\" + "01.cfg");

	CString strMSG;
	strMSG.Format("Hoechst: %d, EpCAM: %d, EpCAM+cd45-(Debris-): %d, Repeat: %d, Debris: %d, CTC: %d, Green: %d, AverTH: %d, %d",
					m_of.m_nAllDAPISum,m_of.m_nAllFITCSum,m_of.m_nCtc_BRSum,
					nMCount,m_of.m_nDebrisSum,(m_of.m_nCtc_BRSum-m_of.m_nRepeatCtcBRCount), m_of.m_nAllGreenSum,
					m_of.m_nAutoAverDAPITH/nSize,m_of.m_nAutoAverFITCTH/nSize);
	SendMessage(WM_OUTPUT_MSG,0,(LPARAM)(strMSG.GetBuffer(0)));

	time = CTime::GetCurrentTime();
	sTime = time.Format("test end: %H:%M:%S:"); //ex: 9:12:02
	SaveLogFile(sTime);
	AfxMessageBox("Finished");
}

void CCTCCellDlg::ProcessImageHoechstAll()
{
	UpdateData();
	CString strFileName;
	COleDateTime t = COleDateTime::GetCurrentTime();
	CString strSampleName = "NA";
	int nPos = DAPIFilePathName.ReverseFind('\\');
	if (nPos!=-1)
	{
		CString strTemp = DAPIFilePathName.Left(nPos);
		nPos = strTemp.ReverseFind('\\');
		strTemp = strTemp.Left(nPos);

		int nPos0 = strTemp.ReverseFind('\\');
		if (nPos0!=-1)
			strSampleName = strTemp.Mid(nPos0,nPos-nPos0);
	}
	strFileName.Format("%s_TR_%s",strSampleName,t.Format("%Y%m%d-%M%S"));

	CString strDirec;
	TCHAR direc[MAX_PATH] = {0};
	 
	GetCurrentDirectory(MAX_PATH,direc);
	strDirec=(direc);
	strDirec.Append("\\ProcessAllData");
	strDirec.Append(strFileName);
	if(!FolderExist(strDirec))
	CreateFolder(strDirec);

	CreateFolder(strDirec+"\\Hoechst");
	CreateFolder(strDirec+"\\EpCAM");
	CreateFolder(strDirec+"\\CD45");
	CreateFolder(strDirec+"\\RESULT");

	m_of.Init();

	std::vector<CString> fileListDAPI,fileListFITC,fileListGreen;  

	CString strDAPIPath,strFITCPath,strGreenPath;
	if((nProcessType==1))
		strDAPIPath = GetFileNameByKeyWord(DAPIFilePathName,m_edtDKey,fileListDAPI);//"檢體*_DAPI*.tif"

	if(fileListDAPI.size()==0)
		return;

	int nSize = m_of.m_nMaxCols * m_of.m_nMaxRows;
	//if ((nSize!=fileListFITC.size() || nSize!=fileListDAPI.size()) && nProcessType==0)
	//	return;

	for(int i=0;i<nSize;i++)
	{
		m_processAll.SetPos(i);
		DoEvents();
		if(fileListDAPI.size()>0)
		{
			CString strTemp = strDAPIPath+"\\"+fileListDAPI[i];
			//m_srcDAPIImg = imread(strTemp.GetBuffer());
			m_srcDAPIImg = m_of.ofImageRead(strTemp.GetBuffer());
			if(m_srcDAPIImg.cols==0)
				break;
			m_of.m_DAPIFileName= fileListDAPI[i];
		}
		if(fileListFITC.size()>0)
		{	
			CString strTemp = strFITCPath+"\\"+fileListFITC[i];
			//m_srcFITCImg = imread(strTemp.GetBuffer());
			m_srcFITCImg = m_of.ofImageRead(strTemp.GetBuffer());
			if(m_srcFITCImg.cols==0)
				break;
			m_of.m_FITCFileName = fileListFITC[i];
		}

		ProcessDAPI(i);

		CString strMergeImageName;
		strMergeImageName.Format(strDirec+"\\%02d",i+1);

		//if (IsIgnroe(i+1))
		{
			if(fileListDAPI.size()>0)
				m_of.SaveResultImage(strDirec+"\\", fileListDAPI[i],nProcessType);
			else
				m_of.SaveResultImage(strDirec+"\\", fileListFITC[i],nProcessType);
		}


		int DAPImeanAllCellBH = 0, DAPIaverAllCellSize = 0,FITCmeanAllCellBH = 0, FITCaverAllCellSize = 0;

		if(m_of.m_ceList[CTC_BLUE].arrCells.size()>0)
		{
			for(int idx=0;idx<m_of.m_ceList[CTC_BLUE].arrCells.size();idx++)
			{
				DAPIaverAllCellSize += m_of.m_ceList[CTC_BLUE].arrCells[idx].nCellSize;
				DAPImeanAllCellBH += m_of.m_ceList[CTC_BLUE].arrCells[idx].nCellMeanLight;
			}
			DAPIaverAllCellSize /= m_of.m_ceList[CTC_BLUE].arrCells.size();
			DAPImeanAllCellBH /= m_of.m_ceList[CTC_BLUE].arrCells.size();
		}

		m_of.IacSaveOneSightData(strDirec + strFileName +".csv");
		m_of.IacSaveAllCellsData(CTC_BLUE,i,strDirec + strFileName+"_Hoechst.csv");
		m_of.IacSaveAllCellsData(CTC_RED,i,strDirec + strFileName+"_Epcam.csv");
		if(nProcessType==0)
			m_of.IacSaveCTCData(strDirec + strFileName+"_CTC.csv");
	}

	int nMCount = m_of.AnalyzeMergedPictures(strDirec+ strFileName+"_Merge.tif",CTC_RESULT);
	m_of.IacSaveOneSightData(strDirec+ strFileName +".csv",true);
	m_processAll.SetPos(100);

	saveProFile(strDirec + "\\" + "01.cfg");

	CString strMSG;
	strMSG.Format("Hoechst: %d, EpCAM: %d, H&E-sum: %d, Repeat: %d, Debris: %d, CTC: %d, Green: %d, AverTH: %d, %d",
					m_of.m_nAllDAPISum,m_of.m_nAllFITCSum,m_of.m_nCtc_BRSum,
					nMCount,m_of.m_nDebrisSum,(m_of.m_nCtc_BRSum-nMCount-m_of.m_nDebrisSum), m_of.m_nCtc_BRGSum,
					m_of.m_nAutoAverDAPITH/nSize,m_of.m_nAutoAverFITCTH/nSize);
	SendMessage(WM_OUTPUT_MSG,0,(LPARAM)(strMSG.GetBuffer(0)));
	AfxMessageBox("Finished");
}

void CCTCCellDlg::OnBnClickedProcessall()
{
	// TODO: Add your control notification handler code here
	nProcessType = 0;
	ProcessImageAll();
}


void CCTCCellDlg::OnBnClickedBtnPrcDapi()
{
	// TODO: Add your control notification handler code here
	nProcessType = 1;

	ProcessImageHoechstAll();
}


void CCTCCellDlg::OnBnClickedBtnPrcFitc()
{
	// TODO: Add your control notification handler code here
	nProcessType = 2;
	ProcessImageAll();
}


void CCTCCellDlg::OnBnClickedButton3()
{
	// TODO: Add your control notification handler code here
	CDlgMerge m_mdlg;
	m_mdlg.DoModal();
	return;
	double alpha = 0.5; 
	double beta =  2.0;
	Mat addWResult;
	int nMW = m_of.m_nPicWidth/10;
	Mat imageROIleft= m_srcDAPIImg(Rect(m_of.m_nPicWidth-nMW,0,nMW,m_of.m_nPicWidth-15));
	Mat imageROIRight= m_srcFITCImg(Rect(0,15,nMW,m_srcDAPIImg.rows-15));
	addWeighted( imageROIleft, 0.5, imageROIRight, 0.5, 0.0,addWResult);

	return;


}


void CCTCCellDlg::OnStnClickedViewpic()
{
	// TODO: Add your control notification handler code here
	POINT pt,ptimage;
	int rt;
	rt=GetCursorPos(&pt);
	m_staticView.ScreenToClient(&pt);
	Rect rc;
	int size,mean,type,minBN;

	if(pt.x>m_of.m_curViewRect.right || pt.x<m_of.m_curViewRect.left)
		return;

	ptimage.x = pt.x - m_of.m_curViewRect.left;
	ptimage.y = pt.y;

	int nSel = mComboPreview.GetCurSel();
	if(nSel==-1 || nSel==4)
		return;
	if(nSel == 0 || nSel ==2)
		type=0;
	else if(nSel == 1 || nSel ==3)
		type=1;
	else
		type=2;

	int index = m_of.IacGetCellsByPostion(ptimage,mean,size,rc,minBN,type);
	if(index==0)// && type!=2
		return;

	rc.x-=5;
	rc.y-=5;
	rc.width+=10;
	rc.height+=10;
	if (m_of.checkBorder(rc,0))
		return;

	if(PtInRect(&(m_of.m_curViewRect),pt))
	{
		CString  strMSG;
		strMSG.Format("Select idx:%d Cell Data-- Size:%d, Mean:%d, minBN:%d, x:%d-y:%d-width:%d-height:%d",index,size,mean,minBN,rc.x,rc.y,rc.width,rc.height);
		this->SendMessage(WM_OUTPUT_MSG,0,(LPARAM)(strMSG.GetBuffer(0)));

		Mat ROIMatLeft,ROIMatRight,ROIMatdst;
		if(type==0)//DAPI
		{
			ROIMatLeft = m_of.m_curDAPIProcess(rc);
			ROIMatRight = m_srcDAPIImg(rc);
		}
		else if(type==1)//FITC
		{
			ROIMatLeft = m_of.m_curFITCProcess(rc);
			ROIMatRight = m_srcFITCImg(rc);
		}
		else if(type==2)
		{
			ROIMatLeft = m_of.m_curFITCProcess(Rect(ptimage.x-20,ptimage.y-20,40,40));
			ROIMatRight = m_srcFITCImg(Rect(ptimage.x-20,ptimage.y-20,40,40));
		}
		hconcat(ROIMatLeft,ROIMatRight,ROIMatdst);
		namedWindow("SelectedResult", 0);
		imshow("SelectedResult", ROIMatdst);
	}

}


void CCTCCellDlg::OnNMDblclkList3(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMITEMACTIVATE pNMItemActivate = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);

	// TODO: Add your control notification handler code here
	*pResult = 0;
}


void CCTCCellDlg::OnBnClickedBtnlog()
{
	// TODO: Add your control notification handler code here
	//m_logDlg->ShowWindow(SW_SHOW);
	int nNum = m_of.m_ceList[CTC_RESULT].arrCells.size();
	int **nData =new int*[nNum];

	for (int i=0; i<nNum; i++)
		nData[i] = new int[12];
	CString **strConData = NULL;
	//m_of.IacGetCellsData(nData,strConData,nNum,CTC_RESULT);

	return;

}


void CCTCCellDlg::OnBnClickedLoadGreen()
{
	// TODO: 在此加入控制項告知處理常式程式碼
	CFileDialog  fDlg(TRUE,NULL,NULL,OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,"TIF Files(*.tif;*.tiff)|*.tif;*.tiff|JPG Files(*.jpg;*.jpeg)|*.jpg;*.jpeg|BMP Files(*.bmp)|*.bmp|PNG files(*.png)|*.png|All Files(*.*)|*.*||");//TRUE,NULL,NULL,OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,"TXT Files(*.txt)|*.txt|All Files(*.*)|*.*");
	//打开文件
	if(fDlg.DoModal() == IDOK)//是否打开成功
	{
		GreenFilePathName =  fDlg.GetPathName();//取得文件路径及文件名
		OutputString += _T("\r\n");
		OutputString += GreenFilePathName.GetBuffer();
		m_of.m_GreenFileName = fDlg.GetFileName();
		//m_srcFITCImg =  cvLoadImage(FITCFilePathName.GetBuffer(), CV_LOAD_IMAGE_COLOR); 
		m_srcGreenImg = m_of.ofImageRead(GreenFilePathName.GetBuffer());
		//m_of.m_tempsrcGreenImg = m_srcGreenImg.clone();
		if (m_srcGreenImg.cols != 0)
		{
			m_staticView.SetImage(m_srcGreenImg);
			m_staticView.UpdateWindow();
			mComboPreview.SetCurSel(1);
		}
		else
		{

		}		 
	}
}


void CCTCCellDlg::OnBnClickedBtnP3()
{
	// TODO: Add your control notification handler code here
	ProcessCTCwithGreen();
}


void CCTCCellDlg::OnBnClickedClear()
{
	// TODO: Add your control notification handler code here
}

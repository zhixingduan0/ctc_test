#include "stdafx.h"
#include "OpenFunc.h"
#include "CvvImage.h"

int FindBlobsOrientation(IplImage* srcimg);
CCriticalSection g_criSection;
#include <stdio.h>  
#include <stdlib.h>  
#include <iostream>
#include <queue>
#ifdef UseAI
#include <python.h>
#include <numpy/arrayobject.h>
#endif

using namespace std;
struct AI_ROI_IMG
{
	AI_ROI_IMG()
	{
		nPicIdx=-1;
		nCTCIdx=-1;
	}
	int nPicIdx;
	int nCTCIdx;
	Mat nRoiImage;
};
extern void SplitString(const string& s, vector<string>& v, const string& c);
static std::queue<AI_ROI_IMG> g_AIDetectQueue;
CRITICAL_SECTION g_cs;    // mutex
CRITICAL_SECTION g_cg;    // mutex
CRITICAL_SECTION g_clog;    // mutex
void setAIQueData(int nPic,int nCTCIdx,Mat roiImg);
HANDLE  g_hFullBufferSemaphore = NULL;
HANDLE g_hAIFinished = NULL;
static int g_nCurAIFinished = 0;
static int g_nCurAISum = 0;
clock_t startTime;
#ifdef GeneratePDF
#include "pdflib.hpp"
using namespace std;
using namespace pdflib;
#endif
/*
extern Mat testJunheng(Mat img);
extern Mat testLPLS(Mat image);
extern Mat testlog(Mat image);
extern Mat dNoiseTest001(Mat image);
extern Mat testGamma2(Mat image);	
extern Mat PSEnhance(Mat image);
*/
void SaveLogFile(CString strlog )
{
	EnterCriticalSection(&g_clog);
		
	TCHAR direc[MAX_PATH] = {0};
	CString strDirec,FileName;
	GetCurrentDirectory(MAX_PATH,direc);
	strDirec = direc;

	COleDateTime t = COleDateTime::GetCurrentTime();
	FileName.Format("TestLog_%s.txt",t.Format("%Y%m%d"));

	strDirec += "\\Test Logs\\"+FileName;

	CStdioFile file;
	BOOL ret = file.Open("testlog.txt",CFile::modeCreate | CFile::modeNoTruncate | CFile::modeWrite);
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
	CTime time;
	time = CTime::GetCurrentTime();
	CString sTime = time.Format("%H:%M:%S: "); //ex: 9:12:02
	file.WriteString(sTime+strlog+L"\r\n");
	file.Close();
	LeaveCriticalSection(&g_clog);
}


bool SortByLineID( const LINE &v1, const LINE &v2)
{  
	return v1.nBeginID > v2.nBeginID;//升序
}  

bool SortByEndLineID( const LINE &v1, const LINE &v2)
{  
	return v1.nEndID > v2.nEndID;
}  

int g_nCellID = -1;
bool isSamePoint(const LINE &line01)
{
	return (line01.nBeginID==g_nCellID);
}

bool isSameEndPoint(const LINE &line01)
{
	return (line01.nEndID==g_nCellID);
}


COpenFunc::COpenFunc(void)
{
	//InitializeCriticalSection(&g_criSection)
	m_AICallBack = NULL;
	m_nHMoveInterval = 29;
	m_nVMoveInterval = 22;
	m_nCombineThresh = 5;
	m_nOverlapTotal = 0;
	m_fDAPICellConfidence = 0.5;
	m_fFITCCellConfidence = 0.5;
	m_ncurProcess = CTC_BLUE;
	m_ncurMergeSum = 0;

	m_nMaxRows = 3;
	m_nSlotSplitNum = -1;
	m_nMaxCols = 16;
	m_nPicWidth = 1598;
	m_nPicHeight = 1598;
	m_nErrRange = 30;
	m_nDAPIThresholdMax = 150;
	m_nFITCThresholdMax = 80;
	m_nGreenThresholdMax = 100;
	m_bEnableAI = false;
	m_bisAIInited = false;
	SYSTEM_INFO si;
	GetSystemInfo(&si);
	m_nThreadMax = si.dwNumberOfProcessors;
	
	if (m_nThreadMax==8)
	{
		m_nThreadMax = 15;
		//SaveLogFile("Set Thread Max to 16");
	}
	
	if (m_nThreadMax<=0)
		m_nThreadMax = 4;
	for (int i=0;i<20;i++)
		m_cThreads[i] = NULL;
	InitializeCriticalSection(&g_cs);  
	InitializeCriticalSection(&g_cg); 
	InitializeCriticalSection(&g_clog); 
}


COpenFunc::~COpenFunc(void)
{
	ClearCellProfile(CTC_BLUE);
	ClearCellProfile(CTC_RED);
	ClearCellProfile(CTC_GREEN);
	ClearCellProfile(CTC_RESULT);
	Init(1);
	m_bisAIInited = false;

	for (int i = 0; i < m_nThreadMax; i++)
	{
		if (m_cThreads[i]!=NULL)
		{
			TerminateThread(m_cThreads[i],0);
			Sleep(100);
			CloseHandle(m_cThreads[i]);
			m_cThreads[i] = NULL;
		}

	}
	CloseHandle(g_hFullBufferSemaphore);
	CloseHandle(g_hAIFinished);
	DeleteCriticalSection(&g_cs);
	DeleteCriticalSection(&g_cg);
	DeleteCriticalSection(&g_clog);
	m_AICallBack = NULL;
}


void COpenFunc::Test(Mat SrcImg)
{

}

Mat COpenFunc::ofImageRead(CString strPath)
{
	Mat cutRes;
	Mat src_img = imread(strPath.GetBuffer());
	if (src_img.rows<m_nPicHeight ||src_img.cols<m_nPicWidth)
	{
		SaveLogFile("ofImageRead image format error!");
		cutRes = cv::Mat::zeros(m_nPicHeight,m_nPicWidth,CV_8UC3);
		return cutRes;
	}
	cutRes = src_img(Range(1,src_img.rows-1),Range(1,src_img.cols-1));
	m_nPicWidth = src_img.cols-1-1;
	m_nPicHeight = src_img.rows-1-1;
	return cutRes;
	//return src_img;
}

void COpenFunc::SetRawDataSize(int rows,int cols,int ImgWidth, int ImgHeight,int nErrRange,int nSplitNum)
{
	m_nMaxRows = rows;
	m_nSlotSplitNum = nSplitNum;//abs(rows/2-1);
	m_nMaxCols = cols;
	m_nPicWidth = ImgWidth;
	m_nPicHeight = ImgHeight;
	m_nErrRange = nErrRange;
	
	int a =0;
}

IplImage * resize(IplImage *pSrcImage,double fScale )
{
	CvSize czSize;               
    IplImage *pDstImage = NULL;   
      
    czSize.width = pSrcImage->width * fScale;  
    czSize.height = pSrcImage->height * fScale;  
      
    pDstImage = cvCreateImage(czSize, pSrcImage->depth, pSrcImage->nChannels);  
    cvResize(pSrcImage, pDstImage, CV_INTER_AREA);  
	return pDstImage;

}
/**
1, fiLterlist 
2, calllist
**/
void COpenFunc::ShowImage(Mat srcImage,CDC* pDC)
{
	
	return;
	if(pDC==NULL)
		return;
	IplImage *img = cvCloneImage(&IplImage(srcImage));
	HDC hDC=pDC->GetSafeHdc();
	CWnd* wnd = pDC->GetWindow();
	RECT wndrc;
	wnd->GetWindowRect(&wndrc);
	int wndWidth = wndrc.right - wndrc.left;
	int wndheight = wndrc.bottom - wndrc.top;
	CRect rect;
	float fZoomW = (float)wndWidth/img->width;
	float fZoomH = (float)wndheight/img->height;
	float fZoom = 1;
	if (fZoomW < fZoomH)
	{
		fZoom = fZoomW;
	}
	else
	{
		fZoom = fZoomH;
	}
	IplImage *pDstImage = resize(img,fZoom);
	CvPoint pt1,pt2;
	pt1.x = 0;
	pt1.y = pDstImage->height/2;
	pt2.x = pDstImage->width;
	pt2.y = pDstImage->height/2;



	//FindBlobsOrientation(pDstImage);

	SetRect(rect,(wndWidth - pDstImage->width )/2,(wndheight - pDstImage->height)/2,(wndWidth - pDstImage->width )/2+ pDstImage->width,(wndheight - pDstImage->height)/2 + pDstImage->height);
	m_curViewRect = rect;
	m_fZoom = fZoom;
	CvvImage cimg;   
	cimg.CopyOf(pDstImage);
	cimg.DrawToHDC(hDC,&rect);
	cvReleaseImage(&pDstImage);
	cvReleaseImage(&img);
}

int COpenFunc::IAC_GetOptimalThresh( const Mat& _src )
{
    Size size = _src.size();
    int step = (int) _src.step;
    if( _src.isContinuous() )
    {
        size.width *= size.height;
        size.height = 1;
        step = size.width;
    }

#if IPP_VERSION_X100 >= 801 && !defined(HAVE_IPP_ICV_ONLY)
    CV_IPP_CHECK()
    {
        IppiSize srcSize = { size.width, size.height };
        Ipp8u thresh;
        CV_SUPPRESS_DEPRECATED_START
        IppStatus ok = ippiComputeThreshold_Otsu_8u_C1R(_src.ptr(), step, srcSize, &thresh);
        CV_SUPPRESS_DEPRECATED_END
        if (ok >= 0)
        {
            CV_IMPL_ADD(CV_IMPL_IPP);
            return thresh;
        }
        setIppErrorStatus();
    }
#endif

    const int N = 256;
    int i, j, h[N] = {0};
    for( i = 0; i < size.height; i++ )
    {
        const uchar* src = _src.ptr() + step*i;
        j = 0;
        #if CV_ENABLE_UNROLLED
        for( ; j <= size.width - 4; j += 4 )
        {
            int v0 = src[j], v1 = src[j+1];
            h[v0]++; h[v1]++;
            v0 = src[j+2]; v1 = src[j+3];
            h[v0]++; h[v1]++;
        }
        #endif
        for( ; j < size.width; j++ )
            h[src[j]]++;
    }

    double mu = 0, scale = 1./(size.width*size.height);
    for( i = 0; i < N; i++ )
        mu += i*(double)h[i];

    mu *= scale;
    double mu1 = 0, q1 = 0;
    double max_sigma = 0, max_val = 0;

    for( i = 0; i < N; i++ )
    {
        double p_i, q2, mu2, sigma;

        p_i = h[i]*scale;
        mu1 *= q1;
        q1 += p_i;
        q2 = 1. - q1;

        if( std::min(q1,q2) < FLT_EPSILON || std::max(q1,q2) > 1. - FLT_EPSILON )
            continue;

        mu1 = (mu1 + i*p_i)/q1;
        mu2 = (mu - q1*mu1)/q2;
        sigma = q1*q2*(mu1 - mu2)*(mu1 - mu2);
        if( sigma > max_sigma )
        {
            max_sigma = sigma;
            max_val = i;
        }
    }

    return max_val;
}

/*CV_8UC1	CV_8UC2	CV_8UC3	CV_8UC4
CV_8SC1	CV_8SC2	CV_8SC3	CV_8SC4
CV_16UC1	CV_16UC2	CV_16UC3	CV_16UC4
CV_16SC1	CV_16SC2	CV_16SC3	CV_16SC4
CV_32SC1	CV_32SC2	CV_32SC3	CV_32SC4
CV_32FC1	CV_32FC2	CV_32FC3	CV_32FC4
CV_64FC1	CV_64FC2	CV_64FC3	CV_64FC4
*/
//img(i, j)[2] ^= (uchar)(i ^ j);

int COpenFunc::IacFindCells(Mat src, Mat TH,std::vector<std::vector<cv::Point>> &contours, int minPixel, int maxPixel, int nDiameter
						, std::vector<int> &CellsSize,float fBrightness)
{
	//SaveLogFile("IacFindCells in");

	//g_CellsSize.clear();
	//std::vector<int>(g_CellsSize).swap(g_CellsSize);

	std::vector<std::vector<cv::Point>> tempcs;
	cv::Mat srcTemp;
	//srcTemp = src.clone();
	src.convertTo(srcTemp, CV_32F, 1.0/255.0);
	//float nBn = srcTemp.at<float>(513,1325);

	findContours(TH,tempcs,CV_RETR_EXTERNAL,CV_CHAIN_APPROX_NONE);//CV_CHAIN_APPROX_SIMPLE
	CString strLog;
	strLog.Format("IacFindCells %d",tempcs.size());
	//SaveLogFile(strLog);
	if(tempcs.size()>20000)
	{
		OutputText("Over Size (20000)");
		return 0;
	}
	cv::Mat markers = cv::Mat::zeros(src.size(), CV_32SC1);

	for( int i = 0; i < tempcs.size(); i++ ) 
	{
		Rect rc = boundingRect(tempcs[i]);
		if(rc.width>nDiameter || rc.height>nDiameter){
			continue;
		}
		float fwh = (float)abs(rc.width-rc.height)/nDiameter;
		if(fwh>0.5)
			continue;

		if(fBrightness>0.0){
			float fBn = srcTemp.at<float>(rc.y+rc.height/2,rc.x+rc.width/2);
			if(fBn>fBrightness)
				continue;
		}
		cv::drawContours(markers, tempcs, i, cv::Scalar::all(i+1), -1);
		int nCellPtSize = 0;
		BOOL bOverbrightness = false;
		for(int w=0;w<rc.width;w++)
		{
			for(int h=0;h<rc.height;h++)
			{
				int index = markers.at<int>(rc.y+h,rc.x+w);
				if (index == (i+1))
				{
					nCellPtSize++;
				}
			}
		}

		if(nCellPtSize>=minPixel && nCellPtSize<=maxPixel)
		{
			contours.push_back(tempcs[i]);
			CellsSize.push_back(nCellPtSize);
		}
		else
			int a = 0;
	}
	//SaveLogFile("IacFindCells out");
	return contours.size();
	
}

void COpenFunc::ClearCellProfile(int nID)
{
	//for(int j=0;j<3;j++)
	int j=0;
	j = nID;
	if (m_ceList[j].arrCells.size()>0)
	{
		for(int i=0;i<m_ceList[j].arrCells.size();i++)
		{
			m_ceList[j].arrCells[i].arrCellPixels.clear();
			std::vector<cv::Point>(m_ceList[j].arrCells[i].arrCellPixels).swap(m_ceList[j].arrCells[i].arrCellPixels);
		}
		m_ceList[j].arrCells.clear();
		std::vector<CeDetail>(m_ceList[j].arrCells).swap(m_ceList[j].arrCells);
	}
}

float get_distance(Point pt0, Point pt1)    
{    
	float distance;    
	distance = powf((pt0.x - pt1.x),2) + powf((pt0.y - pt1.y),2);    
	distance = sqrtf(distance);    

	return distance;    
}    



int COpenFunc::IacFindCells2(Mat src, Mat TH, int minPixel, int maxPixel)
{
	ClearCellProfile(m_ncurProcess);
	std::vector<std::vector<cv::Point>> tempcs,resultcs;
	cv::Mat srcTemp;
	//srcTemp = src.clone();
	//src.convertTo(srcTemp, CV_32F, 1.0/255.0);
	//float nBn = srcTemp.at<float>(513,1325);

	findContours(TH,tempcs,CV_RETR_EXTERNAL,CV_CHAIN_APPROX_NONE);//CV_CHAIN_APPROX_SIMPLE
	CString strLog;
	strLog.Format("IacFindCells %d",tempcs.size());
	//SaveLogFile(strLog);
	if(tempcs.size()>20000)
	{
		OutputText("Over Size (20000)");
		return 0;
	}
	cv::Mat markers = cv::Mat::zeros(src.size(), CV_32SC1);
	int nMaxCSize = 0, nMinCSize = 200, nMinCBN = 255, nMinPer_CBN = 255, nMaxCBN = 10;
	for( int i = 0; i < tempcs.size(); i++ ) 
	{
		int nCellWhitePoints = 0;
		Rect rc = boundingRect(tempcs[i]);

		cv::drawContours(markers, tempcs, i, cv::Scalar::all(i+1), -1);
		int nCellPtSize = 0;
		int nCellPixelSum = 0;
		BOOL bOverbrightness = false;
		for(int w=0;w<rc.width;w++)
		{
			for(int h=0;h<rc.height;h++)
			{
				int index = markers.at<int>(rc.y+h,rc.x+w);
				if (index == (i+1))
				{
					nCellPtSize++;
					int nValue = src.at<BYTE>(rc.y+h,rc.x+w);
					//int nValue2 = src.at<uchar>(rc.y+h,rc.x+w);
					nCellPixelSum += nValue;
					if(nValue<nMinCBN)
						nMinCBN = nValue;
					if(nValue<nMinPer_CBN)
						nMinPer_CBN = nValue;
					if(nValue>nMaxCBN)
						nMaxCBN = nValue;
					if(nValue==255)
						nCellWhitePoints++;
				}
			}
		}

		if(nCellPtSize>=minPixel && nCellPtSize<=maxPixel)
		{
			//if (nSum<3)
			//	return 0;

			CeDetail tempcd;
			tempcd.fCellContrast = (float)nCellWhitePoints/(float)nCellPtSize;
			tempcd.nCellMeanLight = nCellPixelSum/nCellPtSize;

			/*
			if (m_ncurProcess==CTC_RED)
			{
				Mat roiMat = src(rc);
				int nSum = deepFind(roiMat,35,55,20);
				if (nSum<3)
					continue;
			}
			*/
			//tempcd.fCircularity = centerPoints(tempcs[i]);
			getBlobData(tempcs[i], tempcd.radius, tempcd.fCircularity, tempcd.InertiaRatio, tempcd.centerMUPT);
			//if (m_fDAPICellConfidence>tempcd.fCircularity &&  m_ncurProcess==CTC_BLUE)
			//	continue;
			resultcs.push_back(tempcs[i]);
			tempcd.centerPT.x = rc.x + rc.width/2;
			tempcd.centerPT.y = rc.y + rc.height/2;
			//int nDist = pointPolygonTest(tempcs[i],tempcd.centerPT,1);
			int nMaxDist = 0;
			int nMinDist = 1000;
			for (int csi=0;csi<tempcs[i].size();csi++)
			{
				nMaxDist = MAX(get_distance(tempcd.centerPT,tempcs[i][csi]), nMaxDist);
				nMinDist = MIN(get_distance(tempcd.centerPT,tempcs[i][csi]), nMinDist);
			}

			tempcd.fRadiusRate = (float)nMinDist/(float)nMaxDist;

			tempcd.arrCellPixels.swap(tempcs[i]);
			
			if(nCellPtSize>nMaxCSize)
				nMaxCSize = nCellPtSize;
			if(nCellPtSize<nMinCSize)
				nMinCSize = nCellPtSize;

			tempcd.nCellMinLight = nMinPer_CBN;
			tempcd.nCellMaxLight = nMaxCBN;
			nMinPer_CBN = 255;

			tempcd.nCellSize = nCellPtSize;
			tempcd.nIDLS[CTC_RESULT] = 0;
			tempcd.cellRC = rc;
			m_ceList[m_ncurProcess].arrCells.push_back(tempcd);
		}
		else
			int a = 0;
	}
	m_ceList[m_ncurProcess].m_curMapData = cv::Mat::zeros(src.size(), CV_32SC1);
	if(m_ceList[m_ncurProcess].arrCells.size()>0)
	{
		for(int i=0;i<m_ceList[m_ncurProcess].arrCells.size();i++)
		{
			m_ceList[m_ncurProcess].arrCells[i].nIDLS[m_ncurProcess] = i;
			cv::drawContours(m_ceList[m_ncurProcess].m_curMapData, resultcs, i, cv::Scalar::all(i+1), -1);
		}
	}
	m_ceList[m_ncurProcess].nMaxCellSize = nMaxCSize;
	m_ceList[m_ncurProcess].nMinCellSize = nMinCSize;
	m_ceList[m_ncurProcess].nMinCellBrightness = nMinCBN;

	return m_ceList[m_ncurProcess].arrCells.size();
}

void COpenFunc::IacSaveAllCellsData(int nType,int idx, CString fileName)
{
	int nSize = m_ceList[nType].arrCells.size();

	for (int i=0;i<nSize;i++)
	{
		int nCTCNo = -1;
		if(m_ceList[nType].arrCells[i].nIDLS[CTC_RESULT]>0)
			nCTCNo = m_ceList[nType].arrCells[i].nIDLS[CTC_RESULT];
		else
			continue;
		CString str;
		str.Format("%d,%d,%d,%d\n",idx,nCTCNo,m_ceList[nType].arrCells[i].nCellMeanLight,m_ceList[nType].arrCells[i].nCellSize);
		SaveCSVFile02(fileName,str);
		
	}
}

void COpenFunc::IacSaveCTCData(CString filePath)
{
	int nSize = m_ceList[CTC_RESULT].arrCells.size();

	for (int i=0;i<nSize;i++)
	{
		int nDAPIidx = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_BLUE];
		int nFITCidx = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_RED];
		int nGreenidx = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_GREEN];
		int nGreenSize = 0,nGreenMean = 0;
		if (nGreenidx>=0)
		{
			nGreenSize = m_ceList[CTC_GREEN].arrCells[nGreenidx].nCellSize;
			nGreenMean = m_ceList[CTC_GREEN].arrCells[nGreenidx].nCellMeanLight;
		}

		Rect rc = m_ceList[CTC_BLUE].arrCells[nDAPIidx].cellRC;
		CString strPos;
		strPos.Format("%d-%d-%d-%d",rc.x,rc.y,rc.width,rc.height);
		CString strDAPIForm,strFITCForm;
		strDAPIForm.Format("%.2f-%.2f-%.2f-%d",
			m_ceList[CTC_BLUE].arrCells[nDAPIidx].fCircularity,
			m_ceList[CTC_BLUE].arrCells[nDAPIidx].fRadiusRate,
			m_ceList[CTC_BLUE].arrCells[nDAPIidx].InertiaRatio,
			m_ceList[CTC_BLUE].arrCells[nDAPIidx].radius);
		strFITCForm.Format("%.2f-%.2f-%.2f-%d",
			m_ceList[CTC_RED].arrCells[nFITCidx].fCircularity,
			m_ceList[CTC_RED].arrCells[nFITCidx].fRadiusRate,
			m_ceList[CTC_RED].arrCells[nFITCidx].InertiaRatio,
			m_ceList[CTC_RED].arrCells[nFITCidx].radius);
		CString str;
		str.Format("%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s,%s,%s,%d\n",m_DAPIFileName,
				m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_RESULT],
				m_ceList[CTC_BLUE].arrCells.size(),
				m_ceList[CTC_RED].arrCells.size(),
				m_ceList[CTC_RESULT].arrCells.size(),//CTC-cell size
				m_ceList[CTC_BLUE].arrCells[nDAPIidx].nCellSize,
				m_ceList[CTC_BLUE].arrCells[nDAPIidx].nCellMeanLight,
				m_ceList[CTC_BLUE].nAllCellsMeanLight,
				m_ceList[CTC_RED].arrCells[nFITCidx].nCellSize,
				m_ceList[CTC_RED].arrCells[nFITCidx].nCellMeanLight,
				m_ceList[CTC_RED].nAllCellsMeanLight,
				nGreenSize,
				nGreenMean,
				m_ceList[CTC_RESULT].arrCells[i].nSuspicionType,
				m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_GREEN]+1,
				strDAPIForm,
				strFITCForm,
				strPos,
				m_ceList[CTC_RESULT].arrCells[i].nAI_Check
			);
		SaveCSVFile03(filePath,str);

	}
}

int COpenFunc::IacGetCellsByPostion(POINT pt,int &nMean, int &size, Rect &rc , int &nMinBN, int Type)
{
	if(m_ceList[Type].m_curMapData.cols==0 || m_ceList[Type].arrCells.size()==0)
		return 0;
	pt.x = pt.x/m_fZoom;
	pt.y = pt.y/m_fZoom;
	int index = m_ceList[Type].m_curMapData.at<int>(pt.y,pt.x);

	if(index>0 && index<=m_ceList[Type].arrCells.size())
	{
		size = m_ceList[Type].arrCells[index-1].nCellSize;
		rc = boundingRect(m_ceList[Type].arrCells[index-1].arrCellPixels);
		nMean = m_ceList[Type].arrCells[index-1].nCellMeanLight;

		//std::vector<int>::iterator vminvalue = 
			//std::min_element(std::begin(m_ceList[Type].arrCells[index-1]), std::end(m_ceList[Type].arrCells[index-1]));  
		nMinBN = m_ceList[Type].arrCells[index-1].nCellMinLight;
	}
	
	return index;
}

struct RemoteCeDetail
{
	int nCellSize;
	int nCellMeanLight;
	int nX;
	int nY;
	int nWidth;
	int nHeight;
};

int COpenFunc::IacGetCellsData(int **pData/*(nSize*16)*/, char **pBCotData,char **pRCotData,char **pGCotData,int nSize, int nType)//CTC_BLUE 0 CTC_RED 1 CTC_GREEN 2 CTC_RESULT 3 
{

	if (pBCotData==NULL && pData==NULL)
	{
		return m_ceList[nType].arrCells.size();
	}
	//int ceSize = m_ceList[nType].arrCells.size();

	//strcpy((pBCotData[0]),"vc11111111");
	if(nType==CTC_BLUE || nType==CTC_RED || nType==CTC_GREEN || nType == CTC_RESULT)
	{
		if (nType == CTC_RESULT)
		{
			for(int i = 0; i <nSize; i++)
			{
				pData[i][0] = m_ceList[nType].arrCells[i].nCellSize;	
				pData[i][1] = m_ceList[nType].arrCells[i].nCellMeanLight;
				Rect rc = m_ceList[CTC_RESULT].arrCells[i].cellRC;
				pData[i][2] = rc.x;		 
				pData[i][3] = rc.y;		
				pData[i][4] = rc.width;	
				pData[i][5] = rc.height;

				pData[i][6] = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_BLUE];
				pData[i][7] = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_RED];
				pData[i][8] = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_GREEN];
				pData[i][9] = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_RESULT];

				pData[i][10] = m_ceList[CTC_RESULT].arrCells[i].nSuspicionType;
				pData[i][11] = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_GREEN]+1;
				pData[i][12] = m_ceList[CTC_RESULT].arrCells[i].nAI_Check;

				int nID[3];
				nID[0] = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_BLUE];
				nID[1] = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_RED];
				nID[2] = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_GREEN];

				for (int nType_l=0;nType_l<CTC_RESULT;nType_l++)
				{
					CString strPart="",strLine="";
					int nArrSize = 0;
					if (nID[nType_l]>=0)
						nArrSize = m_ceList[nType_l].arrCells[nID[nType_l]].arrCellPixels.size();
					for (int idx=0;idx<nArrSize;idx++)
					{
						strPart.Format("%d:%d,",
							m_ceList[nType_l].arrCells[nID[nType_l]].arrCellPixels[idx].x,
							m_ceList[nType_l].arrCells[nID[nType_l]].arrCellPixels[idx].y);
						strLine += strPart;
						if (strLine.GetLength()>9900)
						{
							SaveLogFile("warning!! strLine over size");
							break;
						}
					}

					if (nType_l==CTC_BLUE)
						strcpy((pBCotData[i]),strLine);
					else if (nType_l==CTC_RED)
						strcpy((pRCotData[i]),strLine);
					else
						strcpy((pGCotData[i]),strLine);
				}
			}
		}
		if (nType != CTC_RESULT)
		{
			if (nSize!=m_ceList[nType].arrCells.size())
			{
				SaveLogFile("IacGetCellsData out size fail");
				return 0;
			}
			for(int i = 0; i <nSize; i++)
			{
				Rect rc = m_ceList[nType].arrCells[i].cellRC;
				pData[i][2] = rc.x;		 
				pData[i][3] = rc.y;		
				pData[i][4] = rc.width;	
				pData[i][5] = rc.height;
				pData[i][6] = m_ceList[nType].arrCells[i].nIDLS[CTC_BLUE];
				pData[i][7] = m_ceList[nType].arrCells[i].nIDLS[CTC_RED];
				pData[i][8] = m_ceList[nType].arrCells[i].nIDLS[CTC_GREEN];
				pData[i][9] = m_ceList[nType].arrCells[i].nIDLS[CTC_RESULT];
				pData[i][10] = m_ceList[nType].arrCells[i].nSuspicionType;
				pData[i][11] = m_ceList[nType].arrCells[i].nIDLS[CTC_GREEN]+1;
				pData[i][12] = m_ceList[nType].arrCells[i].nAI_Check;
			}
			for (int nType_l = 0;nType_l<CTC_RESULT;nType_l++)
			{
				int nCellCount = m_ceList[nType_l].arrCells.size();
				for (int idx=0;idx<nCellCount;idx++)
				{
					int nArrSize = m_ceList[nType_l].arrCells[idx].arrCellPixels.size();
					CString strPart="",strLine="";
					for (int ci=0;ci<nArrSize;ci++)
					{
						strPart.Format("%d:%d,",
							m_ceList[nType_l].arrCells[idx].arrCellPixels[ci].x,
							m_ceList[nType_l].arrCells[idx].arrCellPixels[ci].y);
						strLine += strPart;
						if (strLine.GetLength()>9000)
						{
							SaveLogFile("warning!! strLine over size");
							break;
						}
					}

					if (nType_l==CTC_BLUE)
						strcpy((pBCotData[idx]),strLine);
					else if (nType_l==CTC_RED)
						strcpy((pRCotData[idx]),strLine);
					else
						strcpy((pGCotData[idx]),strLine);
				}

			}

		}

	}
	else
	{
		SaveLogFile("IacGetCellsData out type fail");
		return 0;
	}
	//SaveLogFile("IacGetCellsData out");
	return 1;
}

int COpenFunc::IacGetCellsData(int **pData/*(nSize*12)*/,int nSize, int nType)//CTC_BLUE 0 CTC_RED 1 CTC_GREEN 2 CTC_RESULT 3 
{
	int ceSize = m_ceList[nType].arrCells.size();

	if(nType==CTC_BLUE || nType==CTC_RED || nType==CTC_GREEN || nType == CTC_RESULT)
	{
		if(nSize!=ceSize)
			return 0;

		for(int i = 0; i <ceSize; i++)
		{
			pData[i][0] = m_ceList[nType].arrCells[i].nCellSize;	
			pData[i][1] = m_ceList[nType].arrCells[i].nCellMeanLight;
			Rect rc = boundingRect(m_ceList[nType].arrCells[i].arrCellPixels);
			pData[i][2] = rc.x;		 
			pData[i][3] = rc.y;		
			pData[i][4] = rc.width;	
			pData[i][5] = rc.height;

			pData[i][6] = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_BLUE];
			pData[i][7] = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_RED];
			pData[i][8] = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_GREEN];
			pData[i][9] = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_RESULT];

			pData[i][10] = m_ceList[CTC_RESULT].arrCells[i].nSuspicionType;
			pData[i][11] = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_GREEN]+1;

		}
	}
	else
	{
		return 0;
	}

	return 1;
}
void ofProcessThresh(int nTH, Mat &srcImg)
{
	cvtColor(srcImg,srcImg,CV_BGR2GRAY);
	threshold(srcImg,srcImg,nTH,255,cv::THRESH_BINARY);
}

byte * matToBytes(Mat image)
{
   int size = image.total() * image.elemSize();
   byte * bytes = new byte[size];  //delete[] later
   std::memcpy(bytes,image.data,size * sizeof(byte));
   return NULL;
}

Mat myMat;
int GetBitmap(unsigned char* s_in) {
	Mat aux;
    aux = Mat(10, 10, CV_8UC3, (void *)s_in, Mat::AUTO_STEP);
    aux.copyTo(myMat);
    aux.release();
	return 0;
}
#define DLL_API _declspec(dllexport)

extern "C"   
{  
DLL_API int opencvtest(unsigned char* src, int w, int h, int channel);  
}  
  
int DLL_API opencvtest(unsigned char* src, int w, int h, int channel)  
{  
    int format;  
    switch (channel)  
    {  
    case 1:  
        format = CV_8UC1;  
        break;  
    case 2:  
        format = CV_8UC2;  
        break;  
    case 3:  
        format = CV_8UC3;  
        break;  
    default:  
        format = CV_8UC4;  
        break;  
    }  
    //int lineByte = (w + 3) / 4 * 4;  
    Mat img(h, w, format, src);  
    int thickness = -1;  
    int lineType = 8;  
  
    //画一个圆  
    circle(img,  
        Point(200,200),  
        w / 16,  
        Scalar(0, 0, 255),  
        thickness,  
        lineType);  
  
    //img.data = src;  

    return 1;  
}  

bool cmpFunction (int i, int value) {
  return (i>value);
}

/*
double angle( Point pt1, Point pt2, Point pt0 ) {// finds a cosine of angle between vectors from pt0->pt1 and from pt0->pt2
    double dx1 = pt1.x - pt0.x;
    double dy1 = pt1.y - pt0.y;
    double dx2 = pt2.x - pt0.x;
    double dy2 = pt2.y - pt0.y;
    double ratio;//边长平方的比
    ratio=(dx1*dx1+dy1*dy1)/(dx2*dx2+dy2*dy2);
    if (ratio<0.8 || 1.2<ratio) {//根据边长平方的比过小或过大提前淘汰这个四边形，如果淘汰过多，调整此比例数字
//      Log("ratio\n");
        return 1.0;//根据边长平方的比过小或过大提前淘汰这个四边形
    }
    return (dx1*dx2 + dy1*dy2)/sqrt((dx1*dx1 + dy1*dy1)*(dx2*dx2 + dy2*dy2) + 1e-10);
}
void findSquares( const Mat& gray0, vector<vector<Point> >& squares ) {// returns sequence of squares detected on the gray0. the sequence is stored in the specified memory storage
    squares.clear();

    Mat pyr,gray1,timg;

    // down-scale and upscale the gray0 to filter out the noise
    pyrDown(gray0, pyr, Size(gray0.cols/2, gray0.rows/2));
    pyrUp(pyr, timg, gray0.size());
    vector<vector<Point> > contours;

    // try several threshold levels
    for (int l = 0; l < N; l++ ) {
        // hack: use Canny instead of zero threshold level.
        // Canny helps to catch squares with gradient shading
//      if (l == 0 ) {//可试试不对l==0做特殊处理是否能在不影响判断正方形的前提下加速判断过程
//          // apply Canny. Take the upper threshold from slider
//          // and set the lower to 0 (which forces edges merging)
//          Canny(timg, gray1, 0, thresh, 5);
//          // dilate canny output to remove potential
//          // holes between edge segments
//          dilate(gray1, gray1, Mat(), Point(-1,-1));
//      } else {
            // apply threshold if l!=0:
            //     tgray(x,y) = gray1(x,y) < (l+1)*255/N ? 255 : 0
            gray1 = timg >= (l+1)*255/N;
//      }

        // find contours and store them all as a list
        findContours(gray1, contours, CV_RETR_LIST, CV_CHAIN_APPROX_SIMPLE);

        vector<Point> approx;

        // test each contour
        for (size_t i = 0; i < contours.size(); i++ ) {
            // approximate contour with accuracy proportional
            // to the contour perimeter
            approxPolyDP(Mat(contours[i]), approx, arcLength(Mat(contours[i]), true)*0.02, true);//0.02为将毛边拉直的系数，如果对毛边正方形漏检，可试试调大

            // square contours should have 4 vertices after approximation
            // relatively large area (to filter out noisy contours)
            // and be convex.
            // Note: absolute value of an area is used because
            // area may be positive or negative - in accordance with the
            // contour orientation
            if (approx.size() == 4 && isContourConvex(Mat(approx))) {
                double area;
                area=fabs(contourArea(Mat(approx)));
                if (4000.0<area && area<30000.0) {//当正方形面积在此范围内……，如果有因面积过大或过小漏检正方形问题，调整此范围。
//                  printf("area=%lg\n",area);
                    double maxCosine = 0.0;

                    for (int j = 2; j < 5; j++ ) {
                        // find the maximum cosine of the angle between joint edges
                        double cosine = fabs(angle(approx[j%4], approx[j-2], approx[j-1]));
                        maxCosine = MAX(maxCosine, cosine);
                        if (maxCosine==1.0) break;// //边长比超过设定范围
                    }

                    // if cosines of all angles are small
                    // (all angles are ~90 degree) then write quandrange
                    // vertices to resultant sequence
                    if (maxCosine < 0.1 ) {//四个角和直角相比的最大误差，可根据实际情况略作调整，越小越严格
                        squares.push_back(approx);
                        return;//检测到一个合格的正方形就返回
//                  } else {
//                      Log("Cosine>=0.1\n");
                    }
                }
            }
        }
    }
}
*/
void doWaterSpread(Mat srcImage, Mat thImage)
{
	Mat distImage;
	Mat distTH;

	/*
	distanceTransform(thImage, distImage, CV_DIST_L2, 3);

    normalize(distImage, distImage, 0, 1., NORM_MINMAX);

    threshold(distImage, distTH,(float)(0.3), 1., CV_THRESH_BINARY);

    // Dilate a bit the dist image
    Mat kernel1 = Mat::ones(1, 1, CV_8UC1);
    dilate(distTH, distTH, kernel1);
		*/
	Mat result1d,grayImage,erosion,dilation,matcanny,matblur;
	cvtColor(srcImage,grayImage,CV_BGR2GRAY);


	GaussianBlur(grayImage,matblur,Size(5,5),2);   //高斯滤波  
	Canny(matblur,matcanny,50,100,3);   
	// Find total markers
	vector<vector<Point> > contours,contours1;
	findContours(matcanny, contours, CV_RETR_EXTERNAL, CV_CHAIN_APPROX_SIMPLE);
	/*
	threshold(grayImage, distTH, 150, 255, CV_THRESH_BINARY);
	cv::erode(distTH,erosion,cv::Mat());//腐蚀
	cv::dilate(erosion,dilation,cv::Mat());//膨胀

	Mat dist_8u;
    dilation.convertTo(dist_8u, CV_8U);

    // Find total markers
    vector<vector<Point> > contours,contours1;
    findContours(dist_8u, contours, CV_RETR_EXTERNAL, CV_CHAIN_APPROX_SIMPLE);
	*/
	Mat Markers = Mat::zeros(srcImage.size(), CV_32SC1);
    // Create the marker image for the watershed algorithm
    Markers = Mat::zeros(srcImage.size(), CV_32SC1);

	for (size_t i = 0; i < contours.size(); i++){
        drawContours(Markers, contours, static_cast<int>(i), Scalar::all(static_cast<int>(i)+1), CV_FILLED);//Scalar::all(static_cast<int>(i)+1),-1
		//circle( markers, mc[i], 1, Scalar::all(static_cast<int>(i)+1), -1, 8, 0 );      
	}
	
	for( int x = 0; x < grayImage.rows; x++ ) {
      for( int y = 0; y < grayImage.cols; y++ ) {
		  int a = grayImage.at<BYTE>(x, y);
          //if ( grayImage.at<BYTE>(x, y) < 40 ){ 
		if ( thImage.at<BYTE>(x, y) == 0 ){
            Markers.at<int>(x, y) = 1000;
          }
        }
    }
	
    watershed(srcImage, Markers);

	vector<vector<Point> > cepoints(contours.size()); 

	for( int x = 0; x < Markers.rows; x++ ) {
	  for( int y = 0; y < Markers.cols; y++ ) {
		  int nidx = Markers.at<int>(x, y);
		  if (nidx>0 && nidx<= contours.size()) {
			Point pt; 
			pt.x = y;
			pt.y = x;
			cepoints[nidx-1].push_back(pt);
		  }
		}
	}
	
	for(int j=0;j<cepoints.size();j++)
	{
		vector<int> hull; 
		convexHull(Mat(cepoints[j]), hull, true);
		int hullcount = (int)hull.size(); 
		Point pt0 = cepoints[j][hull[hullcount-1]]; 
		for(int i = 0; i < hullcount; i++ ) 
		{ 
			Point pt = cepoints[j][hull[i]]; 
			line(srcImage, pt0, pt, Scalar(0, 255, 0), 1, 8); //CV_AA
			pt0 = pt; 
		}
	}


	//findContours(Markers, contours1, CV_RETR_EXTERNAL, CV_CHAIN_APPROX_SIMPLE);
	int a =0;
}

Mat COpenFunc::getHistImg(const MatND& hist)
{
	double maxVal=0;
	double minVal=0;

	//找到直方图中的最大值和最小值
	minMaxLoc(hist,&minVal,&maxVal,0,0);
	int histSize=hist.rows;
	Mat histImg(histSize,histSize,CV_8U,Scalar(255));
	// 设置最大峰值为图像高度的90%
	int hpt=static_cast<int>(0.9*histSize);

	for(int h=0;h<histSize;h++)
	{
		float binVal=hist.at<float>(h);
		int intensity=static_cast<int>(binVal*hpt/maxVal);
		line(histImg,Point(h,histSize),Point(h,histSize-intensity),Scalar::all(0));
	}
	return histImg;
}

bool polynomial_curve_fit(std::vector<cv::Point>& key_point, int n, cv::Mat& A)  
{  
	//Number of key points  
	int N = key_point.size();  

	//构造矩阵X  
	cv::Mat X = cv::Mat::zeros(n + 1, n + 1, CV_64FC1);  
	for (int i = 0; i < n + 1; i++)  
	{  
		for (int j = 0; j < n + 1; j++)  
		{  
			for (int k = 0; k < N; k++)  
			{  
				X.at<double>(i, j) = X.at<double>(i, j) +  
					std::pow(key_point[k].x, i + j);  
			}  
		}  
	}  

	//构造矩阵Y  
	cv::Mat Y = cv::Mat::zeros(n + 1, 1, CV_64FC1);  
	for (int i = 0; i < n + 1; i++)  
	{  
		for (int k = 0; k < N; k++)  
		{  
			Y.at<double>(i, 0) = Y.at<double>(i, 0) +  
				std::pow(key_point[k].x, i) * key_point[k].y;  
		}  
	}  

	A = cv::Mat::zeros(n + 1, 1, CV_64FC1);  
	//求解矩阵A  
	cv::solve(X, Y, A, cv::DECOMP_LU);  
	return true;  
}  


void COpenFunc::processCanny(int lowTH,int hightTH, Mat src, Mat &thMat,Mat &mMask,int minPixel, int maxPixel, bool needblur = false)
{
	Mat srcImage = src.clone();
	Mat imageResult = Mat::zeros(src.size(), CV_8UC3);  
	Mat imageHull = Mat::zeros(src.size(), CV_8UC3);  
	mMask = cv::Mat::zeros(src.size(), CV_32SC1);
	thMat = Mat::zeros(srcImage.size(), CV_8UC1);
	//if (lowTH>120)
	//	lowTH = 120;
	RNG rng(12345);
	//Sobel(srcImage,dst,srcImage.depth(),1,1);
	//Laplacian(srcImage,dst,srcImage.depth());

	Mat result1d,grayImage,erosion,dilation,matcanny,matblur,matcannytemp,result2d,matblur2;
	cvtColor(srcImage,grayImage,CV_BGR2GRAY);
	if (needblur)//
	{
		//Mat srcTemp = PSEnhance(src);
		GaussianBlur(grayImage,matblur,Size(3,3),1); 
		Canny(matblur,matcanny,lowTH,hightTH,3);  
	}
	else
	{

		Canny(grayImage,matcanny,lowTH,hightTH,3);
		//threshold(grayImage,result2d,0,255, THRESH_OTSU);
		//GaussianBlur(result2d,matblur2,Size(3,3),1); 
		//threshold(matblur2,result2d,180,255,cv::THRESH_BINARY); 
	}
	 

	vector<vector<Point> > contours;
	matcannytemp = matcanny.clone();

	findContours(matcannytemp, contours, CV_RETR_EXTERNAL, CV_CHAIN_APPROX_NONE);

	vector<vector<Point>>hull(contours.size());

	Mat Markers = Mat::zeros(srcImage.size(), CV_8UC1);
	int nDict = 3;
	if (minPixel>0)
		nDict = sqrt(minPixel)+1;


	for(size_t i = 0; i < contours.size(); i++)  
	{  
		size_t count = contours[i].size();  
		//if( count < nDict )  
		//	continue;  

		Point2f center;  
		float radius;  
		minEnclosingCircle(contours[i], center, radius);  
		circle(Markers, static_cast<Point>(center), (int)radius , 255, -1); 
		static_cast<Point>(center).x;
		static_cast<Point>(center).y;

		if (m_ncurProcess == CTC_RED)
		{
			findFITCROICell(srcImage,thMat,mMask,Rect(static_cast<Point>(center).x - radius,
				static_cast<Point>(center).y - radius,radius*2,radius*2),lowTH);
		}
		else if (m_ncurProcess==CTC_GREEN)
		{
			findGreenROICell(srcImage,thMat,Rect(static_cast<Point>(center).x - radius,
				static_cast<Point>(center).y - radius,radius*2,radius*2));
		}
		else
		{
			convexHull(Mat(contours[i]), hull[i], false);
			drawContours( thMat, hull, i, 255, -1, 8, vector<Vec4i>(), 0, Point() ); 
			//findDAPIROICell(srcImage,thMat,Rect(static_cast<Point>(center).x - radius,
			//	static_cast<Point>(center).y - radius,radius*2,radius*2));
		}

	}  
		return;
}
/*
void COpenFunc::processCanny(int lowTH,int hightTH, Mat src, Mat &thMat,int minPixel, int maxPixel, bool needblur = false)
{
	Mat srcImage = src.clone();
	Mat drawing = Mat::zeros( src.size(), CV_8UC3 ); 
	Mat image = Mat::zeros(src.size(), CV_8UC3);
	Mat imageDP = Mat::zeros(src.size(), CV_8UC3);  
	Mat imageResult = Mat::zeros(src.size(), CV_8UC3);  
	Mat imageHull = Mat::zeros(src.size(), CV_8UC3);  
	//Mat drawingMark = Mat::zeros(srcImage.size(), CV_32SC1);
	thMat = Mat::zeros(srcImage.size(), CV_8UC1);

	if (lowTH>120)
		lowTH = 120;
	RNG rng(12345);  
	//Sobel(srcImage,dst,srcImage.depth(),1,1);
	//Laplacian(srcImage,dst,srcImage.depth());

	Mat result1d,grayImage,erosion,dilation,matcanny,matblur,matcannytemp,matcannytemp1;
	cvtColor(srcImage,grayImage,CV_BGR2GRAY);

	if (needblur)
		GaussianBlur(grayImage,matblur,Size(3,3),1); 
	//blur( grayImage, matblur, Size(3,3) );
	Canny(grayImage,matcanny,lowTH,lowTH*2,3);   

	vector<vector<Point> > contours,contours1,contours2;
	vector<Vec4i> hierarchy;  
	//findContours( matcanny, contours, hierarchy, CV_RETR_TREE, CV_CHAIN_APPROX_SIMPLE, Point(0, 0) );
	matcannytemp = matcanny.clone();
	matcannytemp1 = matcanny.clone();
	findContours(matcannytemp, contours, CV_RETR_EXTERNAL, CV_CHAIN_APPROX_NONE);
	findContours(matcannytemp1, contours1, hierarchy, CV_RETR_TREE, CV_CHAIN_APPROX_SIMPLE, Point(0, 0));  
	for(size_t i = 0; i < contours.size(); i++)  
	{
		Scalar color = Scalar(rng.uniform(0, 255), rng.uniform(0, 255), rng.uniform(0, 255));
		drawContours( drawing, contours, i, color, -1, 8, vector<Vec4i>(), 0, Point() );  
	}

	vector<vector<Point> >poly(contours1.size());  
	for (int i = 0; i < contours1.size(); i++)  
	{  
		approxPolyDP(Mat(contours1[i]), poly[i], 1,true);  
		Scalar color = Scalar(rng.uniform(0, 255), rng.uniform(0, 255), rng.uniform(0, 255));  
		//drawContours(imageDP, contours1, i, color, 1, 8, vector<Vec4i>(), 0, Point());  
		drawContours(imageDP, poly, i, i+200, -1, 8, vector<Vec4i>(), 0, Point());  
	}  
	cvtColor(imageDP,grayImage,CV_BGR2GRAY);
	findContours(grayImage, contours2, CV_RETR_EXTERNAL, CV_CHAIN_APPROX_NONE);
	for(size_t i = 0; i < contours2.size(); i++)  
		drawContours( imageResult, contours2, i, 255, -1, 8, vector<Vec4i>(), 0, Point() );  

	vector<vector<Point>>hull(contours.size());
	for (int i = 0; i < contours.size(); i++)
	{
		convexHull(Mat(contours[i]), hull[i], false);
		Scalar color = Scalar(rng.uniform(0, 255), rng.uniform(0, 255), rng.uniform(0, 255));
		drawContours( imageHull, hull, i, color, -1, 8, vector<Vec4i>(), 0, Point() ); 
	}


	//Mat Markers = Mat::zeros(srcImage.size(), CV_32SC1);
	Mat Markers = Mat::zeros(srcImage.size(), CV_8UC1);
	int nDict = 3;
	if (minPixel>0)
		nDict = sqrt(minPixel)+1;

	for(size_t i = 0; i < contours.size(); i++)  
	{  
		//cv::drawContours(drawingMark,contours,i,i+1,1);
		size_t count = contours[i].size();  
		if( count < nDict )  
			continue;  

		if (0)
		{
			Mat pointsf;  
			Mat(contours[i]).convertTo(pointsf, CV_32F);  
			RotatedRect box = fitEllipse(pointsf);  
			if( MAX(box.size.width, box.size.height) > MIN(box.size.width, box.size.height)*2 )  
				continue;  
			ellipse(Markers,box, i+1, -1, CV_AA);//CV_FILLED
			//ellipse(drawing, box, Scalar(0,255,230), CV_FILLED, CV_AA);  
			//cv::drawContours(Markers,contours,i,i+1,1);//Scalar(0,255,230)	
		}
		else
		{
			Point2f center;  
			float radius;  
			minEnclosingCircle(contours[i], center, radius);  
			//circle(drawing, static_cast<Point>(center), (int)radius  
			//	, Scalar(rng.uniform(0, 255), rng.uniform(0, 255), rng.uniform(0, 255)), 1);  
			//if(3.14*pow(radius,2)>maxPixel)
			//	continue;
			circle(Markers, static_cast<Point>(center), (int)radius , 255, -1); 
			static_cast<Point>(center).x;
			static_cast<Point>(center).y;
			
			findDAPIROICell(srcImage,thMat,Rect(static_cast<Point>(center).x - radius,
				static_cast<Point>(center).y - radius,radius*2,radius*2));
			cv::polylines(image, contours[i], false, cv::Scalar(0, 255, 255), 1, 8, 0);  
		}


		//Scalar color = Scalar(rng.uniform(0, 255), rng.uniform(0, 255), rng.uniform(0, 255));  
		//drawContours(drawing, contours, i, color, 1, 8, vector<Vec4i>(), 0, Point());  
		//drawContours(drawing, poly, i, color, -1, 8, vector<Vec4i>(), 0, Point());  
	}  

	return;
	Mat Temp;
	Markers.convertTo(Temp, CV_8UC1);

	for (int i = 0; i < Markers.rows; i++)  
	{  
	for (int j = 0; j < Markers.cols; j++)  
	{   
	int index = Markers.at<int>(i, j);   
	if (index <= 0 || index > contours.size())  
	thMat.at<BYTE>(i, j) = 0;  
	else
	thMat.at<BYTE>(i, j) = 255;
	}
	}  

}
*/



void SaveTempCSVFile(CString fileName, CString strLine)
{
	TCHAR direc[MAX_PATH] = {0};
	CString strDirec;
	GetCurrentDirectory(MAX_PATH,direc);
	strDirec = direc;

	strDirec += fileName;

	CStdioFile file;
	BOOL ret = file.Open(strDirec,CFile::modeCreate | CFile::modeNoTruncate | CFile::modeWrite);
	if(ret==0)
		return;

	int nErr = ::GetLastError();
	if(nErr==32)
	{
		AfxMessageBox("ERROR: The result csv file has already been opened!!");
		return;
	}

	if (nErr != 183)
	{
		CString strHEAD = "FileName, EpcamAver, BackGroundAver\n";
		file.WriteString(strHEAD);
	}
	file.SeekToEnd();

	file.WriteString(strLine);
	file.Close();
}

void comp_FB_Light(CString strFileName, Mat srcGray, Mat srcMark)
{
	return;
	float fFrontLight = 0.0;
	float fBackgroundLight = 0.0;
	int nFCount = 0;
	int nBCount = 0;

	Mat Markers = srcMark.clone();

	for (int i = 0; i < Markers.rows; i++)  
	{  
		for (int j = 0; j < Markers.cols; j++)  
		{   
			int index = Markers.at<byte>(i, j);   
			if (index >0)  
			{
				fFrontLight += srcGray.at<byte>(i, j);
				nFCount++;
			}
			else
			{
				fBackgroundLight += srcGray.at<byte>(i, j);
				nBCount++;
			}
		}
	}  
	float fAvgFrontLight = fFrontLight/nFCount;
	float fAvgBackgroundLight = fBackgroundLight/nBCount;
	CString strLine;
	strLine.Format("%s,%0.2f,%0.2f\r",strFileName,fAvgFrontLight,fAvgBackgroundLight);

	CString str;
	SYSTEMTIME st;
	GetLocalTime(&st);
	str.Format("\\%2d-%2d %2d-%2d",st.wMonth,st.wDay,st.wHour,st.wMinute);

	SaveTempCSVFile("averEpcam.csv",strLine);
	return;
}

int COpenFunc::deepFind(Mat src,int nBeginTH,int nEndTH,int nMinSize)
{
	std::vector<Mat> matList;
	Mat temp;

	double v_min, v_max; 
	//int idx_min[2] = {255,255}, idx_max[2] = {255, 255}; 
    //minMaxIdx(src, &v_min, &v_max, idx_min, idx_max); 
	int nEnd = nEndTH;//threshold(src,temp,0,255, THRESH_OTSU)+2;
	int nTH = nBeginTH;
	//cv::Scalar neam=cv::mean(src);
	//float MyMeanValue = neam.val[0];
	//int nCount = 0;

	for (int i=nTH;i<=nEnd;i++)
	{
		Mat matBlur,result1d, resultCS,resultView;
		resultCS  = cv::Mat::zeros(src.rows,src.cols,CV_8U);
		resultView = cv::Mat::zeros(src.rows,src.cols,CV_8U);
		std::vector<std::vector<cv::Point>> tempcs;
		threshold(src,result1d,i,255,cv::THRESH_BINARY); 
		findContours(result1d,tempcs,CV_RETR_EXTERNAL,CV_CHAIN_APPROX_NONE);
		int nCount = 0;
		for (int j=0;j<tempcs.size();j++)
		{
			if (contourArea(tempcs[j])>nMinSize)
			{
				nCount++;
				cv::drawContours(resultCS,tempcs,j,1,-1);
				cv::drawContours(resultView,tempcs,j,255,-1);
			}
		}
		if (nCount==0)
		   break;
		matList.push_back(resultCS);
	}
	Mat allTemp  = cv::Mat(src.rows,src.cols,CV_8U,50);;
	Mat result  = cv::Mat::zeros(src.rows,src.cols,CV_8U);
	for (int i=0;i<matList.size();i++)
		allTemp += matList[i];

	int nMaxValue = 0;
	for( int x = 0; x < allTemp.rows; x++ ) {
		for( int y = 0; y < allTemp.cols; y++ ) {
			int nValue = allTemp.at<BYTE>(x, y);
			if (nValue>nMaxValue)
				nMaxValue = nValue;
		}
	}
	return matList.size();
	/*
	do 
	{
		nTH++;
		Mat matBlur,result1d, resultCS;
		resultCS  = cv::Mat::zeros(src.rows,src.cols,CV_8U);
		std::vector<std::vector<cv::Point>> tempcs;
		//blur(src,matBlur,Size(3,3),Point(-1,-1));
		threshold(src,result1d,nTH,255,cv::THRESH_BINARY); 
		findContours(result1d,tempcs,CV_RETR_EXTERNAL,CV_CHAIN_APPROX_NONE);
		nCount = 0;
		for (int i=0;i<tempcs.size();i++)
		{
			if (contourArea(tempcs[i])>nMinSize)
			{
				nCount++;
				cv::drawContours(resultCS,tempcs,i,255,-1);
			}
		}
		if (nCount>0)
		{
		   matList.push_back(result1d);
		   nMinSize-=nMinSize/5;
		   if(nMinSize<3)
			   nMinSize = 3;
		}
	} while (nCount>0);
	*/
	return matList.size();
}

int COpenFunc::ofProcessDAPI(Mat srcDAPIImg,CString strImagePath,Mat &srcDAPIBlackImg,
		int nDAPIThreshold,int nCellSizeDAPIMin,int nCellSizeDAPIMax,int nIdx)
{
	g_criSection.Lock();
	m_ncurProcess = CTC_BLUE;
	if(srcDAPIImg.cols > 0)
	{
		//SaveLogFile("ofProcessDAPI EnterCriticalSection");
		//EnterCriticalSection(&g_criSection); 

		//SaveLogFile("ofProcessDAPI in");
		
		//if(m_curDAPIProcess != NULL)


		Mat DAPIImage = srcDAPIImg.clone();
	    Mat result1d,grayImage;

	   // to gray
		cvtColor(DAPIImage,grayImage,CV_BGR2GRAY);

		//cvtColor(DAPIImage,DAPIImage,CV_BGR2GRAY);
		/*
		for( int x = 0; x < grayImage.rows; x++ ) {
		  for( int y = 0; y < grayImage.cols; y++ ) {
			  //int a = grayImage.at<BYTE>(x, y);
			  //50 75 100 150 200

			  if ( grayImage.at<BYTE>(x, y) > 200) {
					DAPIImage.at<Vec3b>(x, y)[2] = 255;
					DAPIImage.at<Vec3b>(x, y)[1] = 0;
					DAPIImage.at<Vec3b>(x, y)[0] = 0;
			  }
			  else if( grayImage.at<BYTE>(x, y) > 150)
			  {
					DAPIImage.at<Vec3b>(x, y)[2] = 0;
					DAPIImage.at<Vec3b>(x, y)[1] = 255;
					DAPIImage.at<Vec3b>(x, y)[0] = 0;
			  }
			  else if( grayImage.at<BYTE>(x, y) > 100)
			  {
					DAPIImage.at<Vec3b>(x, y)[2] = 0;
					DAPIImage.at<Vec3b>(x, y)[1] = 0;
					DAPIImage.at<Vec3b>(x, y)[0] = 255;
			  }
			  else if( grayImage.at<BYTE>(x, y) > 75)
			  {
					DAPIImage.at<Vec3b>(x, y)[2] = 0;
					DAPIImage.at<Vec3b>(x, y)[1] = 255;
					DAPIImage.at<Vec3b>(x, y)[0] = 255;
			  }
			  else if( grayImage.at<BYTE>(x, y) > 50)
			  {
					DAPIImage.at<Vec3b>(x, y)[2] = 255;
					DAPIImage.at<Vec3b>(x, y)[1] = 255;
					DAPIImage.at<Vec3b>(x, y)[0] = 0;
			  }
			  else
			  {
				  	DAPIImage.at<Vec3b>(x, y)[2] = 0;
					DAPIImage.at<Vec3b>(x, y)[1] = 0;
					DAPIImage.at<Vec3b>(x, y)[0] = 0;
			  }
			}
		}
		*/
 		if(nDAPIThreshold >= 1 && nDAPIThreshold <= 255)
		{
			// threshold
			 Mat result2d;
			 m_nDAPIThreshold = nDAPIThreshold;
			 m_nCellSizeDAPIMin = nCellSizeDAPIMin;
			 m_nCellSizeDAPIMax = nCellSizeDAPIMax;


		}
		else
		{
			AfxMessageBox(_T("Hoechst Thresh setting is error"), MB_OK);
			return 0;
		}
		if (0)
		{
			Mat matBlur;
			blur(grayImage,matBlur,Size(3,3),Point(-1,-1));
			threshold(matBlur,result1d,nDAPIThreshold,255,cv::THRESH_BINARY); 
		}
		else
			processCanny(nDAPIThreshold,m_nDAPIThresholdMax,DAPIImage,result1d,m_ceList[m_ncurProcess].m_curMask,nCellSizeDAPIMin,nCellSizeDAPIMax);

		int ctsSum = IacFindCells2(grayImage,result1d,nCellSizeDAPIMin,nCellSizeDAPIMax);
		comp_FB_Light(m_DAPIFileName,grayImage,result1d);

		std::vector<std::vector<cv::Point>> tempcs;

		for(int i=0;i<ctsSum;i++)
		{
			tempcs.push_back(m_ceList[m_ncurProcess].arrCells[i].arrCellPixels);
		}

		m_nDAPIAverSize = 0;
		for(int i=0;i<ctsSum;i++){
			cv::drawContours(DAPIImage,tempcs,i,m_sConfig.m_DLineColor,m_sConfig.m_nDLineWidth);//cv::Scalar(0,0,255)Scalar(0,255,230)
		}
		//SaveLogFile("ofProcessDAPI m_curDAPIProcess");
		m_curDAPIProcess = DAPIImage.clone();
		if(ctsSum>0)
			m_nDAPIAverSize = m_nDAPIAverSize/ctsSum;

		srcDAPIBlackImg = cv::Mat::zeros(srcDAPIImg.rows,srcDAPIImg.cols,CV_8U);

		//SaveLogFile("ofProcessDAPI DAPIBlackImage");

		for(int i=0;i<ctsSum;i++){
			cv::drawContours(srcDAPIBlackImg,tempcs,i,cv::Scalar(255,255,255),CV_FILLED);
		}
		CString strMSG;
		float fsize = 0.0;
		float fmean = 0.0;
		for(int i=0;i<m_ceList[m_ncurProcess].arrCells.size();i++)
		{
			fsize += m_ceList[m_ncurProcess].arrCells[i].nCellSize;
			fmean += m_ceList[m_ncurProcess].arrCells[i].nCellMeanLight;
		}
		strMSG.Format("Hoechst count: %d, averSize: %f, MeanLight: %f, minSize: %d, maxSize: %d minBN: %d",
			m_ceList[m_ncurProcess].arrCells.size(),
			fsize/m_ceList[m_ncurProcess].arrCells.size(),fmean/m_ceList[m_ncurProcess].arrCells.size(),
			m_ceList[m_ncurProcess].nMinCellSize,m_ceList[m_ncurProcess].nMaxCellSize, m_ceList[m_ncurProcess].nMinCellBrightness);
		OutputText(strMSG);

		m_ncurDAPISum = m_ceList[m_ncurProcess].arrCells.size();
		m_nAllDAPISum += m_ncurDAPISum;

		//Mat temp_b(DAPIImage.rows,DAPIImage.cols,CV_8UC3,Scalar(255,0,0));
		//cv::bitwise_and(DAPIImage,temp_b,DAPIImage);

		if (strImagePath.GetLength()>0)
			imwrite(strImagePath.GetBuffer(),DAPIImage);

		if (nIdx>=0)
		{
			DrawCompLines(nIdx);
			AddMergerCellData(DAPIImage,nIdx);
		}

		strImagePath.ReleaseBuffer();

		g_criSection.Unlock();
		return 1;
	}
}

/*
int COpenFunc::ofProcessFITC(Mat srcFITCImg,CString strImagePath ,Mat &srcFITCBlackImg,
				   int nFITCThreshold,int nCellSizeFITCMin,int nCellSizeFITCMax)
{

	g_criSection.Lock();
	m_ncurProcess = CTC_RED;
	if(srcFITCImg.cols >0)
	{
		//SaveLogFile("ofProcessFITC in");
		cv::Mat FITCImage = srcFITCImg.clone();
	    cv::Mat result1d,grayimage;
		cv::Mat dilation, erosion,blurdst;
	   // to gray
		cvtColor(FITCImage,grayimage,CV_BGR2GRAY);

 		if(nFITCThreshold >= 1 && nFITCThreshold <= 255)
		{

			m_nFITCThreshold = nFITCThreshold;
			m_nCellSizeFITCMin = nCellSizeFITCMin;
			m_nCellSizeFITCMax = nCellSizeFITCMax;
		}
		else
		{
			AfxMessageBox(_T("FITC Thresh setting is error"), MB_OK);
			return 0;
		}
		Mat imageHull = Mat::zeros(grayimage.size(), CV_8UC3);  
		Mat matcanny,matcannytemp;
		processCanny(nFITCThreshold,m_nFITCThresholdMax,FITCImage,result1d,nCellSizeFITCMin,nCellSizeFITCMax,true);

		Canny(grayimage,matcanny,nFITCThreshold,nFITCThreshold*2,3);  


		vector<vector<Point> > contours;
		matcannytemp = matcanny.clone();

		findContours(matcannytemp, contours, CV_RETR_EXTERNAL, CV_CHAIN_APPROX_NONE);

		vector<vector<Point>>hull(contours.size());

		Mat Markers = Mat::zeros(grayimage.size(), CV_8UC1);

		for(size_t i = 0; i < contours.size(); i++)  
		{  
			size_t count = contours[i].size();  

			Point2f center;  
			float radius;  
			minEnclosingCircle(contours[i], center, radius);  
			//circle(Markers, static_cast<Point>(center), (int)radius , 255, -1); 
			static_cast<Point>(center).x;
			static_cast<Point>(center).y;

			if (m_ncurProcess == CTC_RED)
			{
				findFITCROICell(srcImage,thMat,Rect(static_cast<Point>(center).x - radius,
					static_cast<Point>(center).y - radius,radius*2,radius*2),lowTH);
			}

		}  

		if (strImagePath.GetLength()>0)
			imwrite(strImagePath.GetBuffer(),FITCImage);
		strImagePath.ReleaseBuffer();

		g_criSection.Unlock();
		return 1;
	}

}
*/

int COpenFunc::ofProcessFITC(Mat srcFITCImg,CString strImagePath ,Mat &srcFITCBlackImg,
				   int nFITCThreshold,int nCellSizeFITCMin,int nCellSizeFITCMax)
{
	g_criSection.Lock();
	m_ncurProcess = CTC_RED;
	if(srcFITCImg.cols >0)
	{
		cv::Mat FITCImage = srcFITCImg.clone();
	    cv::Mat result1d,grayimage;
		cv::Mat dilation, erosion,blurdst;
	   // to gray
		cvtColor(FITCImage,grayimage,CV_BGR2GRAY);

		//cvtColor(FITCImage,FITCImage,CV_BGR2GRAY);
		//blur(grayimage,blurdst,Size(3,3),Point(-1,-1));

 		if(nFITCThreshold >= 1 && nFITCThreshold <= 255)
		{

			m_nFITCThreshold = nFITCThreshold;
			m_nCellSizeFITCMin = nCellSizeFITCMin;
			m_nCellSizeFITCMax = nCellSizeFITCMax;
			//threshold(blurdst,result1d,nFITCThreshold,255,cv::THRESH_BINARY); 
		}
		else
		{
			AfxMessageBox(_T("FITC Thresh setting is error"), MB_OK);
			return 0;
		}

		m_thFITCImage = dilation.clone();

		Mat tempUP = FITCImage.clone();
		Mat tempJH,tempLPLS, tempLog,tempGamma;
		Mat resultJH,resultLPLS,resultLog,resultGamme;
		//tempJH = testJunheng(tempUP);

		//tempLPLS = testLPLS(tempUP);
		//tempLog = testlog(tempUP);

		//tempGamma = testGamma2(tempUP);
		//dNoiseTest001(FITCImage);
		processCanny(nFITCThreshold,m_nFITCThresholdMax,FITCImage,result1d,m_ceList[m_ncurProcess].m_curMask,nCellSizeFITCMin,nCellSizeFITCMax,true);
		//cv::erode(result1d,erosion,cv::Mat());//腐蚀
		//cv::dilate(erosion,dilation,cv::Mat());//膨胀
		//int ctsSum = IacFindCells2(grayimage,dilation,nCellSizeFITCMin,nCellSizeFITCMax);

		cv::dilate(result1d,dilation,cv::Mat());//膨胀
		cv::erode(dilation,erosion,cv::Mat());//腐蚀
		int ctsSum = IacFindCells2(grayimage,erosion,nCellSizeFITCMin,nCellSizeFITCMax);

		//comp_FB_Light(m_FITCFileName,grayimage,dilation);
		//SaveLogFile("ofProcessFITC IacFindCells2");

		std::vector<std::vector<cv::Point>> tempcs;
		for(int i=0;i<ctsSum;i++)
		{
			tempcs.push_back(m_ceList[m_ncurProcess].arrCells[i].arrCellPixels);
		}

		for(int i=0;i<ctsSum;i++){
			cv::drawContours(FITCImage,tempcs,i,m_sConfig.m_FLineColor,m_sConfig.m_nFLineWidth);//cv::Scalar(0,255,0)
		}
		m_curFITCProcess = FITCImage.clone();

		srcFITCBlackImg = cv::Mat::zeros(FITCImage.rows,FITCImage.cols,CV_8U);

		for(int i=0;i<ctsSum;i++){
			cv::drawContours(srcFITCBlackImg,tempcs,i,cv::Scalar(255,255,255),CV_FILLED);
		}

		CString strMSG;
		float fsize = 0.0;
		for(int i=0;i<m_ceList[m_ncurProcess].arrCells.size();i++)
		{
			fsize += m_ceList[m_ncurProcess].arrCells[i].nCellSize;
		}
		strMSG.Format("FITC count: %d, averSize: %f, minSize: %d, maxSize: %d minBN: %d",
			m_ceList[m_ncurProcess].arrCells.size(),fsize/m_ceList[m_ncurProcess].arrCells.size(),
			m_ceList[m_ncurProcess].nMinCellSize,m_ceList[m_ncurProcess].nMaxCellSize, m_ceList[m_ncurProcess].nMinCellBrightness);
		m_ncurFITCSum = m_ceList[m_ncurProcess].arrCells.size();
		m_nAllFITCSum += m_ncurFITCSum;

		OutputText(strMSG);

		//Mat temp_b(FITCImage.rows,FITCImage.cols,CV_8UC3,Scalar(0,0,255));
		//cv::bitwise_and(FITCImage,temp_b,FITCImage);

		if (strImagePath.GetLength()>0)
			imwrite(strImagePath.GetBuffer(),FITCImage);
		strImagePath.ReleaseBuffer();

		//SaveLogFile("ofProcessFITC out");
		g_criSection.Unlock();
		return 1;
	}
	else
	{
		SaveLogFile("EpCAM image error!!");
	}

}

int COpenFunc::ofProcessGreen(Mat srcGreenImg,CString strImagePath ,Mat &srcGreenBlackImg,
				   int nGreenThreshold,int nCellSizeMin,int nCellSizeMax)
{
	g_criSection.Lock();
	m_ncurProcess = CTC_GREEN;
	if(srcGreenImg.cols >0)
	{
		//SaveLogFile("ofProcessFITC in");
		cv::Mat greenImage = srcGreenImg.clone();
	    cv::Mat result1d,grayimage;
		cv::Mat dilation, erosion,blurdst;
	   // to gray
		cvtColor(greenImage,grayimage,CV_BGR2GRAY);

 		if(nGreenThreshold >= 1 && nGreenThreshold <= 255)
		{
			m_nGreenThreshold = nGreenThreshold;
			m_nCellSizeGreenMin = nCellSizeMin;
			m_nCellSizeGreenMax = nCellSizeMax;
			//threshold(blurdst,result1d,nFITCThreshold,255,cv::THRESH_BINARY); 
		}
		else
		{
			AfxMessageBox(_T("FITC Thresh setting is error"), MB_OK);
			return 0;
		}

		processCanny(nGreenThreshold,m_nGreenThresholdMax,greenImage,result1d,m_ceList[m_ncurProcess].m_curMask,nCellSizeMin,nCellSizeMax,false);
		//cv::erode(result1d,erosion,cv::Mat());//腐蚀
		//cv::dilate(erosion,dilation,cv::Mat());//膨胀

		int ctsSum = IacFindCells2(grayimage,result1d,nCellSizeMin,nCellSizeMax);

		std::vector<std::vector<cv::Point>> tempcs;
		for(int i=0;i<ctsSum;i++)
		{
			tempcs.push_back(m_ceList[m_ncurProcess].arrCells[i].arrCellPixels);
		}

		for(int i=0;i<ctsSum;i++){
			cv::drawContours(greenImage,tempcs,i,cv::Scalar(0,255,0),m_sConfig.m_nFLineWidth);//
		}
		m_curGreenProcess = greenImage.clone();

		srcGreenBlackImg = cv::Mat::zeros(greenImage.rows,greenImage.cols,CV_8U);

		for(int i=0;i<ctsSum;i++){
			cv::drawContours(srcGreenBlackImg,tempcs,i,cv::Scalar(255,255,255),CV_FILLED);
		}

		CString strMSG;
		float fsize = 0.0;
		for(int i=0;i<m_ceList[m_ncurProcess].arrCells.size();i++)
		{
			fsize += m_ceList[m_ncurProcess].arrCells[i].nCellSize;
		}
		strMSG.Format("CD45 count: %d, averSize: %f, minSize: %d, maxSize: %d minBN: %d",
			m_ceList[m_ncurProcess].arrCells.size(),fsize/m_ceList[m_ncurProcess].arrCells.size(),
			m_ceList[m_ncurProcess].nMinCellSize,m_ceList[m_ncurProcess].nMaxCellSize, m_ceList[m_ncurProcess].nMinCellBrightness);
		m_ncurGreenSum = m_ceList[m_ncurProcess].arrCells.size();
		m_nAllGreenSum += m_ncurGreenSum;

		OutputText(strMSG);
		//Mat temp_b(greenImage.rows,greenImage.cols,CV_8UC3,Scalar(0,255,0));
		//cv::bitwise_and(greenImage,temp_b,greenImage);
		if (strImagePath.GetLength()>0)
			imwrite(strImagePath.GetBuffer(),greenImage);
		strImagePath.ReleaseBuffer();

		g_criSection.Unlock();
		return 1;
	}

}
/*
int COpenFunc::ofProcessGreen(Mat srcGreenImg,CString strImagePath ,Mat &srcGreenBlackImg,
							  int nGreenThreshold,int nCellSizeMin,int nCellSizeMax)
{

	g_criSection.Lock();
	if(srcGreenImg.cols >0)
	{
		//SaveLogFile("ofProcessFITC in");
		cv::Mat greenImage = srcGreenImg.clone();
		cv::Mat result1d,grayimage;
		cv::Mat dilation, erosion,blurdst;
		// to gray
		cvtColor(greenImage,grayimage,CV_BGR2GRAY);


		if(nGreenThreshold >= 1 && nGreenThreshold <= 255)
		{
			m_nGreenThreshold = nGreenThreshold;
			m_nCellSizeGreenMin = nCellSizeMin;
			m_nCellSizeGreenMax = nCellSizeMax;
			threshold(grayimage,result1d,nGreenThreshold,255,cv::THRESH_BINARY); 
		}
		else
		{
			AfxMessageBox(_T("FITC Thresh setting is error"), MB_OK);
			return 0;
		}

		m_ncurProcess = CTC_GREEN;
		int ctsSum = IacFindCells2(grayimage,result1d,nCellSizeMin,nCellSizeMax,nCellSizeMax*0.7);

		std::vector<std::vector<cv::Point>> tempcs;
		for(int i=0;i<ctsSum;i++)
		{
			tempcs.push_back(m_ceList[m_ncurProcess].arrCells[i].arrCellPixels);
		}

		for(int i=0;i<ctsSum;i++){
			cv::drawContours(greenImage,tempcs,i,cv::Scalar(0,255,0),m_sConfig.m_nFLineWidth);//cv::Scalar(0,255,0)
		}
		m_curGreenProcess = greenImage.clone();

		srcGreenBlackImg = cv::Mat::zeros(greenImage.rows,greenImage.cols,CV_8U);

		for(int i=0;i<ctsSum;i++){
			cv::drawContours(srcGreenBlackImg,tempcs,i,cv::Scalar(255,255,255),CV_FILLED);
		}

		CString strMSG;
		float fsize = 0.0;
		for(int i=0;i<m_ceList[m_ncurProcess].arrCells.size();i++)
		{
			fsize += m_ceList[m_ncurProcess].arrCells[i].nCellSize;
		}
		strMSG.Format("CD45 count: %d, averSize: %f, minSize: %d, maxSize: %d minBN: %d",
			m_ceList[m_ncurProcess].arrCells.size(),fsize/m_ceList[m_ncurProcess].arrCells.size(),
			m_ceList[m_ncurProcess].nMinCellSize,m_ceList[m_ncurProcess].nMaxCellSize, m_ceList[m_ncurProcess].nMinCellBrightness);
		m_ncurGreenSum = m_ceList[m_ncurProcess].arrCells.size();
		m_nAllGreenSum += m_ncurGreenSum;

		OutputText(strMSG);
		if (strImagePath.GetLength()>0)
			imwrite(strImagePath.GetBuffer(),greenImage);
		strImagePath.ReleaseBuffer();

		g_criSection.Unlock();
		return 1;
	}

}
*/

bool SortByCSize( const CeDetail &v1, const CeDetail &v2)
{  
    return v1.nCellSize > v2.nCellSize;//升序
}  

float GetRadiusRate(Point cPT, vector<Point> contours)
{
	int nMaxDist = 0;
	int nMinDist = 1000;
	for (int csi=0;csi<contours.size();csi++)
	{
		nMaxDist = MAX(get_distance(cPT,contours[csi]), nMaxDist);
		nMinDist = MIN(get_distance(cPT,contours[csi]), nMinDist);
	}

	return((float)nMinDist/(float)nMaxDist);
}

bool COpenFunc::findROICell(int nIdx,Mat src, int dstMap,Rect rc, vector<vector<Point> >& contours, int nMinSize, int nMaxSize, float fReserve)
{/*
	int nOffset = 5;
	rc.x-=5;
	rc.y-=5;
	rc.width+=5*2;
	rc.height+=5*2;
	if(checkBorder(rc,0))
		return false;
	Mat ROIMat = src(rc);
	Mat ROIMatDst = m_ceList[dstMap].m_curMapData(rc);
	Mat ROIMatDstTemp = ROIMatDst.clone();
	Mat grayImage,result1d,erosion,dilation;
	cvtColor(ROIMat,grayImage,CV_BGR2GRAY);
	int nth = threshold(grayImage,result1d,0,255, THRESH_OTSU);
	cv::erode(result1d,erosion,cv::Mat());//腐蚀
	cv::dilate(erosion,dilation,cv::Mat());//膨胀
	findContours(dilation, contours, CV_RETR_EXTERNAL, CV_CHAIN_APPROX_NONE);

	if (contours.size()==0)
		return false;

	int i = 0;
	int nMaxIdx = 0;
	if (contours.size()>1)
	{
		int nCSSize = 0;
		for (i; i < contours.size(); i++)
		{
			int nTemp = contourArea(contours[i]);
			if (nTemp>nCSSize)
			{
				nCSSize = nTemp;
				nMaxIdx = i;
			}
		}
	}

	int radius;
	float fCircularity,InertiaRatio;
	Point centerMUPT;
	getBlobData(contours[nMaxIdx], radius, fCircularity, InertiaRatio, centerMUPT);
	if (fCircularity < fReserve || InertiaRatio< fReserve)
		return false;

	cv::drawContours(ROIMatDstTemp,contours,nMaxIdx,m_ceList[dstMap].arrCells.size()+1,-1);

	int nCellPtSize = 0;
	int nCellPixelSum = 0;
	for(int w=0;w<rc.width;w++)
	{
		for(int h=0;h<rc.height;h++)
		{
			int index = ROIMatDstTemp.at<int>(h,w);
			if (index == (m_ceList[dstMap].arrCells.size()+1))
			{
				nCellPtSize++;
				//nCellPixelSum += ROIMat.at<uchar>(h,w);
				nCellPixelSum += ROIMat.at<cv::Vec3b>(h,w)[0];
			}
		}
	}

	if (nCellPtSize < nMinSize || nCellPtSize > nMaxSize)
		return false;

	if(dstMap==CTC_BLUE)
	{
		if (nCellPixelSum/nCellPtSize < m_ceList[dstMap].nAllCellsMeanLight * 0.5)
			return false;
	}
	if(dstMap==CTC_RED)
	{
		if(nCellPixelSum/nCellPtSize > m_ceList[dstMap].nAllCellsMeanLight * 2)
			return true;
	}

	cv::drawContours(ROIMatDst,contours,nMaxIdx,m_ceList[dstMap].arrCells.size()+1,-1);

	for (int j=0;j<contours[nMaxIdx].size();j++)
	{
		contours[nMaxIdx][j].x += rc.x;
		contours[nMaxIdx][j].y += rc.y;
	}

	CeDetail tempcd;

	tempcd.nCellMeanLight = nCellPixelSum/nCellPtSize;
	getBlobData(contours[nMaxIdx], tempcd.radius, tempcd.fCircularity, tempcd.InertiaRatio, tempcd.centerMUPT);

	tempcd.centerPT.x = rc.x + rc.width/2;
	tempcd.centerPT.y = rc.y + rc.height/2;
 
	tempcd.fRadiusRate = GetRadiusRate(Point(rc.x+rc.width/2, rc.y+rc.height/2),contours[nMaxIdx]);

	tempcd.arrCellPixels.swap(contours[nMaxIdx]);
	tempcd.nCellSize = nCellPtSize;
	tempcd.nIDLS[CTC_RESULT] = 0;

	m_ceList[dstMap].arrCells.push_back(tempcd);

	int mapDAPIIdx = 0;
	int mapFITCIdx = 0;

	if (dstMap==CTC_BLUE)
	{
		mapDAPIIdx = m_ceList[dstMap].arrCells.size()-1;
		mapFITCIdx = nIdx;
	}
	else
	{
		mapDAPIIdx = nIdx;
		mapFITCIdx = m_ceList[dstMap].arrCells.size()-1;
	}
	
	m_ceList[CTC_RESULT].arrCells.push_back(m_ceList[CTC_BLUE].arrCells[mapDAPIIdx]);
	int nCtcIdx = m_ceList[CTC_RESULT].arrCells.size();
	m_ceList[CTC_BLUE].arrCells[mapDAPIIdx].nIDLS[CTC_RESULT] = nCtcIdx;
	m_ceList[CTC_BLUE].arrCells[mapDAPIIdx].bIsRescue = true;
	m_ceList[CTC_RED].arrCells[mapFITCIdx].nIDLS[CTC_RESULT] = nCtcIdx;
	m_ceList[CTC_RED].arrCells[mapFITCIdx].bIsRescue = true;

	m_ceList[CTC_RESULT].arrCells[nCtcIdx-1].nIDLS[CTC_BLUE] = mapDAPIIdx;
	m_ceList[CTC_RESULT].arrCells[nCtcIdx-1].nIDLS[CTC_RED] = mapFITCIdx;
	m_ceList[CTC_RESULT].arrCells[nCtcIdx-1].nIDLS[CTC_RESULT] = nCtcIdx;
	m_ceList[CTC_RESULT].arrCells[nCtcIdx-1].bIsRescue = true;
	*/
	return true;
}

int GetMatMinValue(Mat src, Mat Mask)
{
	if (src.empty())
		return 0;
	int nMinValue = src.at<BYTE>(0, 0);
	int nLimit = 40+40/4;
	for( int x = 0; x < src.rows; x++ ) {
		for( int y = 0; y < src.cols; y++ ) {
			int rValue = Mask.at<BYTE>(x, y);
			if (rValue==255)
			{
				int gValue = src.at<BYTE>(x, y);
				if (gValue<nMinValue)
					nMinValue = gValue;
			}

		}
	}
	return nMinValue;
}

int COpenFunc::findFITCROICell(Mat src, Mat &dst,Mat &mMask,Rect rc,int nTH)
{
	if(checkBorder(rc,2))
		return 0;
	Mat ROIMat = src(rc);
	Mat ROIMask = cv::Mat::zeros(src.rows,src.cols,CV_8U);//mMask(rc);
	Mat ROIMatDst = dst(rc);
	Mat grayImage,result1d,blur,erosion,dilation;
	cvtColor(ROIMat,grayImage,CV_BGR2GRAY);
	GaussianBlur(grayImage,blur,Size(3,3),1); 
	int nth1 = threshold(blur,result1d,0,255, THRESH_OTSU);
	

	cv::dilate(result1d,dilation,cv::Mat());//膨胀
	cv::erode(dilation,erosion,cv::Mat());
		/*
	float nCount=0;
	float nAll = 0;
	int nMinValue = 0;
	int nLimit = nth1+nth1/10;
	for( int x = 0; x < grayImage.rows; x++ ) {
		for( int y = 0; y < grayImage.cols; y++ ) {
			int rValue = result1d.at<BYTE>(x, y);
			if (rValue==255)
			{
				nAll++;
				int gValue = grayImage.at<BYTE>(x, y);
				if (gValue>nLimit)
				{
					nCount++;
					ROIMat.at<Vec3b>(x, y)[2] = 255;
					ROIMat.at<Vec3b>(x, y)[1] = 0;
					ROIMask.at<BYTE>(x, y)= 255;
				}
			}
		}
	}

	vector<vector<Point> > contours;
	findContours(ROIMask, contours, CV_RETR_EXTERNAL, CV_CHAIN_APPROX_NONE);
	int i=0;
	for (i;i<contours.size();i++)
	{
		if (contourArea(contours[i])>3)
			break;
	}

	
	float fRet = nCount/nAll;
	if (fRet<0.3 )//|| i==contours.size()
		return 0;
		*/
	ROIMatDst += erosion;

	return 0;
}


int COpenFunc::findGreenROICell(Mat src, Mat &dst,Rect rc)
{
	if(checkBorder(rc,2))
		return 0;
	Mat ROIMat = src(rc);
	Mat ROIMatDst = dst(rc);
	Mat grayImage,result1d,erosion,dilation;
	cvtColor(ROIMat,grayImage,CV_BGR2GRAY);
	GaussianBlur(grayImage,grayImage,Size(3,3),1); 
	int nth = threshold(grayImage,result1d,0,255, THRESH_OTSU);

	//cv::erode(result1d,erosion,cv::Mat());//腐蚀
	cv::dilate(result1d,dilation,cv::Mat());//膨胀
	cv::erode(dilation,erosion,cv::Mat());
	//Mat edDst = dilation - erosion;

	ROIMatDst += erosion;

	return 0;
}


int COpenFunc::findDAPIROICell(Mat src, Mat &dst,Rect rc)
{
	if(checkBorder(rc,2))
		return 0;
	Mat ROIMat = src(rc);
	Mat ROIMatDst = dst(rc);
	Mat grayImage,result1d,erosion,dilation;
	cvtColor(ROIMat,grayImage,CV_BGR2GRAY);
	GaussianBlur(grayImage,grayImage,Size(3,3),1); 
	int nth = threshold(grayImage,result1d,0,255, THRESH_OTSU);

	//cv::erode(result1d,erosion,cv::Mat());//腐蚀
	cv::dilate(result1d,dilation,cv::Mat());//膨胀
	cv::erode(dilation,erosion,cv::Mat());

	ROIMatDst += erosion;

	return 0;
}

bool COpenFunc::checkBorder(Rect &rc,int offset)
{
	//if (rc.x==0 || rc.y==0 || (rc.x+rc.width==m_nMaxCols) || (rc.y+rc.height==m_nMaxRows))
	//	return;
	rc.x-=offset;
	rc.y-=offset;
	rc.width+=offset*2;
	rc.height+=offset*2;

	if (rc.x<0)
		rc.x = 0;
	if (rc.y<0)
		rc.y = 0;
	if ((rc.x+rc.width)>m_nPicWidth)
		rc.width = m_nPicWidth - rc.x;
	if ((rc.y+rc.height)>m_nPicHeight)
		rc.height = m_nPicHeight - rc.y;
	return false;
}

Rect COpenFunc::ChangeSquare(Rect rc,int nIncrease)
{
	long NdR = rc.height > rc.width ? rc.height:rc.width;
	NdR += nIncrease;
	Rect resRC;

	return Rect(0,0,0,0);
}

/*
img=cv2.imread(openname) 
hsv=cv2.cvtColor(img,cv2.COLOR_BGR2HSV) 
lower_yellow=np.array([low,50,50]) 
upper_yellow=np.array([high,255,255]) 
mask=cv2.inRange(hsv,lower_yellow,upper_yellow)
*/

float COpenFunc::getBlobData(vector<Point>contour, int &radius, float &factor, float &ratio, Point &centerPT)
{
	Moments moms = moments(Mat(contour));
	double area = moms.m00;
	int nSize = contourArea(contour);
	factor = (contourArea(contour) * 4 * CV_PI) /
		(pow(arcLength(Mat(contour), true), 2));

	double denominator = sqrt(pow(2 * moms.mu11, 2) + pow(moms.mu20 - moms.mu02, 2));
	const double eps = 1e-2;
	//float ratio;
	if (denominator > eps)
	{
		double cosmin = (moms.mu20 - moms.mu02) / denominator;
		double sinmin = 2 * moms.mu11 / denominator;
		double cosmax = -cosmin;
		double sinmax = -sinmin;

		double imin = 0.5 * (moms.mu20 + moms.mu02) - 0.5 * (moms.mu20 - moms.mu02) * cosmin - moms.mu11 * sinmin;
		double imax = 0.5 * (moms.mu20 + moms.mu02) - 0.5 * (moms.mu20 - moms.mu02) * cosmax - moms.mu11 * sinmax;
		ratio = imin / imax;
	}
	else
	{
		ratio = 1;
	}

	centerPT = Point(moms.m10 / moms.m00, moms.m01 / moms.m00);

	//compute blob radius
	vector<double> dists;
	for (size_t pointIdx = 0; pointIdx < contour.size(); pointIdx++)
	{
		Point pt = contour[pointIdx];
		dists.push_back(norm(centerPT - pt));
	}
	std::sort(dists.begin(), dists.end());
	radius = (dists[(dists.size() - 1) / 2] + dists[dists.size() / 2]) / 2.;

	return 0;
}

float COpenFunc::centerPoints(vector<Point>contour)
{
	Moments moms = moments(Mat(contour));
	double area = moms.m00;
	int nSize = contourArea(contour);
	float factor = (contourArea(contour) * 4 * CV_PI) /
		(pow(arcLength(Mat(contour), true), 2));

	return factor;
}

int COpenFunc::getInsideNum(std::vector<cv::Point> tempcs,cv::Mat markerDAPI,cv::Mat markerFITC)
{
	Rect rc = boundingRect(tempcs);
	std::vector<int> csNum;

	for(int w=0;w<rc.width;w++)
	{
		for(int h=0;h<rc.height;h++)
		{
			int indexF = markerFITC.at<int>(rc.y+h,rc.x+w);
			int indexD = markerDAPI.at<int>(rc.y+h,rc.x+w);
			if (indexD != 0 && indexF != 0)
			{
				if (csNum.size()==0)
					csNum.push_back(indexD);
				else
				{
					int nRet = std::count(csNum.begin(), csNum.end(), indexD);
					if (nRet==0)
						csNum.push_back(indexD);
				}
			}
		}
	}
	return csNum.size();
	
}

int COpenFunc::CheckIfDebris(int DIdx, int FIdx, int nDstMap, bool bCheckLight)
{
	int nDMeanLight=0,nFMeanLight=0;
	int nDSize=0, nFSize=0;

	if (DIdx>=0)
	{
		nDMeanLight = m_ceList[CTC_BLUE].arrCells[DIdx].nCellMeanLight;
		nDSize = m_ceList[CTC_BLUE].arrCells[DIdx].nCellSize;
	}

	if (FIdx>=0)
	{
		nFMeanLight = m_ceList[CTC_RED].arrCells[FIdx].nCellMeanLight;
		nFSize = m_ceList[CTC_RED].arrCells[FIdx].nCellSize;
	}

	if (nDSize>0 && nFSize>0)
	{
		int nRate = MAX(nDSize,nFSize)/MIN(nDSize,nFSize);
		if (nRate>6)
		{
			int nCount = getInsideNum(m_ceList[CTC_RED].arrCells[FIdx].arrCellPixels,
				m_ceList[CTC_BLUE].m_curMapData,m_ceList[CTC_RED].m_curMapData);
			if (nCount==1)
				return 1;
		}
	}

	if (bCheckLight)
	{
		float fCellContrast = m_ceList[CTC_RED].arrCells[FIdx].fCellContrast;
		if(nDMeanLight < m_ceList[CTC_BLUE].nAllCellsMeanLight * 0.4)
			return 2;
		//if ((nFMeanLight>nDMeanLight*1.5) && (nDMeanLight*1.5 < m_ceList[CTC_BLUE].nAllCellsMeanLight))
		//if (nFMeanLight>nDMeanLight*1.5)
		//	return 3;
		if ((fCellContrast>0.85) && (nDMeanLight<nFMeanLight))
			return 4;
	}

	//return false;
	int nConfidence = 0;
	if (nDstMap == CTC_BLUE)
	{
		/*
		if ((m_ceList[CTC_BLUE].arrCells[DIdx].fCircularity< 0.21 ) ||
		    (m_ceList[CTC_BLUE].arrCells[DIdx].fRadiusRate< 0.21 ) ||
		    (m_ceList[CTC_BLUE].arrCells[DIdx].InertiaRatio< 0.21) )
			return 5;
			*/
		if (m_ceList[CTC_BLUE].arrCells[DIdx].InertiaRatio< m_fDAPICellConfidence)
		{
			//if (m_ceList[CTC_RED].arrCells[FIdx].InertiaRatio< 0.7)
				return 5;
		}
		if (m_ceList[CTC_RED].arrCells[FIdx].InertiaRatio< m_fFITCCellConfidence)
			return 7;
		//if (nConfidence>=2)
		//	return true;
	}
	else
	{
		//if (m_ceList[CTC_RED].arrCells[FIdx].fCircularity< m_fFITCCellConfidence ) nConfidence++;
		//if (m_ceList[CTC_RED].arrCells[FIdx].fRadiusRate< m_fFITCCellConfidence ) nConfidence++;
		//if (m_ceList[CTC_RED].arrCells[FIdx].InertiaRatio< m_fFITCCellConfidence) nConfidence++;

		if (m_ceList[CTC_RED].arrCells[FIdx].InertiaRatio< m_fFITCCellConfidence)
			return 7;
		if(nFMeanLight > m_ceList[CTC_RED].nAllCellsMeanLight * 2)
			return 8;
		//if (nConfidence>=2)
		//	return true;
	}

	return false;
}

BOOL CALLBACK EnumWindowsProcD(
	HWND hwnd, 
	LPARAM lParam)
{

	TCHAR caption[MAX_PATH];
	memset(caption, 0, sizeof(caption));
	::GetWindowText(hwnd, caption, MAX_PATH);

	CString strCap = caption;
	BOOL* p = (BOOL*)lParam;
	if(strCap.Find("AI_Check\\smtaoi_server.exe") != -1)
		*p = TRUE;

	return TRUE;
}


void COpenFunc::Init(int nFilter)
{
	ULONGLONG size;
	CFileStatus fileStatus;
	CString FileName;
	if (CFile::GetStatus("testlog.txt", fileStatus)){
		size = fileStatus.m_size;  
		if (size>10000000)//10mb
		{
			COleDateTime t = COleDateTime::GetCurrentTime();
			FileName.Format("TestLog_%s.txt",t.Format("%Y%m%d"));
			CFile::Rename("testlog.txt",FileName);
		}
	} 
	m_ncurDAPISum = 0;
	m_nAllDAPISum = 0;
	m_ncurFITCSum = 0;
	m_nAllFITCSum = 0;
	m_nAllGreenSum = 0;
	m_nAutoAverDAPITH = 0;
	m_nAutoAverFITCTH = 0;
	m_nDebrisSum = 0;//new
	m_ncurDebris = 0;//new
	m_nRepeatCount = 0;
	m_nCurCtcBRGSum = 0;
	m_nCurBRSum = 0;
	m_nCtc_BRGSum = 0;//EpCAM+cd45+
	m_nCtc_BGSum = 0;//EpCAM-cd45+
	m_nCtc_BRSum = 0;//EpCAM+cd45-
	m_nCtc_BOnlySum = 0;//EpCAM-cd45-
	m_ncurMergeSum = 0;
	m_nRepeatDebrisCount = 0;
	m_nRepeatCtcBRGCount = 0;
	m_nRepeatCtcBRCount = 0;
	m_nRepeatCtcBOnlyCount = 0;
	m_nRepeatCtcBGCount =0;
	g_nCurAIFinished = 0;
	g_nCurAISum = 0;
	if (m_Matrix.size()>0)
	{
		int nM = m_Matrix[0].size();
		for (int nR =0;nR<m_Matrix.size();nR++)
		{
			for (int nC=0;nC<nM;nC++)
			{
				m_Matrix[nR][nC].mImage.release();
				for (int i=0;i<4;i++)
				{
					for (int j=0;j<m_Matrix[nR][nC].arrCells[i].size();j++)
					{
						m_Matrix[nR][nC].arrCells[i][j].arrCellPixels.clear();
					}
					m_Matrix[nR][nC].arrCells[i].clear();
				}
			}
			m_Matrix[nR].clear();
		}
		m_Matrix.clear();
	}
	m_Matrix = vector<vector<MergeCells> >(m_nMaxRows, vector<MergeCells>(m_nMaxCols));

}

int COpenFunc::ofProcessLINK(Mat srcDAPIImg, Mat srcFITCImg,  Mat srcDAPIBlackImg, Mat srcFITCBlackImg,
							 CString strImagePath, int minPixel,int idx=-1)
{
	g_criSection.Lock();
	if (srcDAPIImg.cols == 0 ||srcFITCImg.cols == 0 ||srcDAPIBlackImg.rows == 0 ||srcFITCBlackImg.rows == 0)
	{
		MessageBox(NULL,"parameter error!","",MB_OK);
		return 0;
	}
	m_ncurProcess = CTC_RESULT;
	ClearCellProfile(CTC_RESULT);
	//SaveLogFile("ofProcessLINK in");

	Mat ROIMatDAPI,ROIMatFITC,ROIMatLink,ROIMatLinkOri,ROIMatDst,ROIMatGreen;

	cv::Mat resultDAPI = srcDAPIBlackImg;
	cv::Mat resultFITC = srcFITCBlackImg;

	cv::Mat resultand,resultand_8u;
	cv::bitwise_and(resultDAPI,resultFITC,resultand);


	resultand.convertTo(resultand_8u, CV_8U);
    vector<vector<Point> > contours;
    findContours(resultand_8u, contours, CV_RETR_EXTERNAL, CV_CHAIN_APPROX_NONE);

	Mat addWResult = m_curDAPIProcess + m_curFITCProcess;
	//Mat addWResult1 = m_curFITCProcess.clone();
	//Mat addWResult2 = m_curDAPIProcess.clone();
	addWeighted( m_curDAPIProcess, 0.5, m_curFITCProcess, 0.5, 0.0,addWResult);
	m_finalResD = srcDAPIImg.clone();
	m_finalResF = srcFITCImg.clone();
	m_finalSrcNumD = srcDAPIImg.clone();
	m_finalSrcNumF = srcFITCImg.clone();
	std::vector<std::vector<cv::Point>> tempDAPIcs,tempFITCcs;
#ifdef GeneratePDF
	std::vector<CeDetail> linkedDetail[2],restDetail[2];
#endif

	for(int i=0;i<m_ceList[CTC_BLUE].arrCells.size();i++)
		tempDAPIcs.push_back(m_ceList[CTC_BLUE].arrCells[i].arrCellPixels);

	for(int i=0;i<m_ceList[CTC_RED].arrCells.size();i++)
		tempFITCcs.push_back(m_ceList[CTC_RED].arrCells[i].arrCellPixels);

	for (size_t i = 0; i < tempDAPIcs.size(); i++)
	{
		cv::drawContours(m_finalResD,tempDAPIcs,i,m_sConfig.m_DLineColor,m_sConfig.m_nDLineWidth);//cv::Scalar(255,0,0)
		cv::drawContours(m_finalResF,tempDAPIcs,i,m_sConfig.m_DLineColor,m_sConfig.m_nDLineWidth);//cv::Scalar(255,0,0)
	}

	for (size_t i = 0; i < tempFITCcs.size(); i++)
	{
		cv::drawContours(m_finalResD,tempFITCcs,i,m_sConfig.m_FLineColor,m_sConfig.m_nFLineWidth);//cv::Scalar(0,0,255)
		cv::drawContours(m_finalResF,tempFITCcs,i,m_sConfig.m_FLineColor,m_sConfig.m_nFLineWidth);//cv::Scalar(0,0,255)
	}
	//All Cells MeanLight===========================================================================================
	int nDapiAllCellsMeanLight = 0;
	int nFitcAllCellsMeanLight = 0;
	int nNum = 0;
	for (size_t i = 0; i < contours.size(); i++)
	{
		if (contours[i].size()<10)
			continue;
		Point pt = contours[i][0];
		int mapDAPIIdx = m_ceList[CTC_BLUE].m_curMapData.at<int>(pt.y,pt.x);
		int mapFITCIdx = m_ceList[CTC_RED].m_curMapData.at<int>(pt.y,pt.x);

		nDapiAllCellsMeanLight += m_ceList[CTC_BLUE].arrCells[mapDAPIIdx-1].nCellMeanLight;
		nFitcAllCellsMeanLight += m_ceList[CTC_RED].arrCells[mapFITCIdx-1].nCellMeanLight;
		nNum++;
	}
	if(nNum>0)
	{
		m_ceList[CTC_BLUE].nAllCellsMeanLight = nDapiAllCellsMeanLight/nNum;
		m_ceList[CTC_RED].nAllCellsMeanLight = nFitcAllCellsMeanLight/nNum;
	}
	//end ========================================================================================================
	int nDict = 3;
	if (minPixel>0)
		nDict = sqrt(minPixel)+1;
	Rect rc;
	for (size_t i = 0; i < contours.size(); i++)
	{
		if (contours[i].size()<nDict)
			continue;
		Point pt = contours[i][0];
		int mapDAPIIdx = m_ceList[CTC_BLUE].m_curMapData.at<int>(pt.y,pt.x);
		int mapFITCIdx = m_ceList[CTC_RED].m_curMapData.at<int>(pt.y,pt.x);

		m_ceList[CTC_RESULT].arrCells.push_back(m_ceList[CTC_BLUE].arrCells[mapDAPIIdx-1]);//thor 815 1630
		int nCtcIdx = m_ceList[CTC_RESULT].arrCells.size()-1;
		m_ceList[CTC_BLUE].arrCells[mapDAPIIdx-1].nIDLS[CTC_RESULT] = nCtcIdx+1;
		m_ceList[CTC_RED].arrCells[mapFITCIdx-1].nIDLS[CTC_RESULT] = nCtcIdx+1;

		m_ceList[CTC_RESULT].arrCells[nCtcIdx].nIDLS[CTC_BLUE] = mapDAPIIdx-1;
		m_ceList[CTC_RESULT].arrCells[nCtcIdx].nIDLS[CTC_RED] = mapFITCIdx-1;
		m_ceList[CTC_RESULT].arrCells[nCtcIdx].nIDLS[CTC_RESULT] = nCtcIdx+1;

		
		int nRet = CheckIfDebris(mapDAPIIdx-1,mapFITCIdx-1);
		if(nRet>0)
		{
			m_ceList[CTC_RESULT].arrCells[nCtcIdx].nSuspicionType = nRet;//CTC_SUSPICION_Debris;
			m_ceList[CTC_BLUE].arrCells[mapDAPIIdx-1].nSuspicionType = nRet;
		}
			
#ifdef GeneratePDF

		linkedDetail[CTC_BLUE].push_back(m_ceList[CTC_BLUE].arrCells[mapDAPIIdx-1]);
		linkedDetail[CTC_RED].push_back(m_ceList[CTC_RED].arrCells[mapFITCIdx-1]);

		rc = boundingRect(m_ceList[CTC_BLUE].arrCells[mapDAPIIdx-1].arrCellPixels);
		int nTop, nLeft, nRight, nBottom;
		if(rc.x-5<0) nLeft = 0; else nLeft = rc.x-5;
		if((rc.x+rc.width+10)>srcDAPIImg.cols) nRight = srcDAPIImg.cols-rc.x; else nRight = rc.width+10;
		if(rc.y-5<0) nTop = rc.y; else nTop = rc.y-5;
		if((rc.y+ rc.height+10)>srcDAPIImg.rows) nBottom = srcDAPIImg.rows-rc.y; else nBottom = rc.height+10;

		ROIMatLinkOri = m_finalResD(Rect(nLeft,nTop,nRight,nBottom)).clone();
		ROIMatDAPI = srcDAPIImg(Rect(nLeft,nTop,nRight,nBottom));
		ROIMatFITC = srcFITCImg(Rect(nLeft,nTop,nRight,nBottom));
		ROIMatLink = m_finalResD(Rect(nLeft,nTop,nRight,nBottom));
		ROIMatGreen = m_finalResG(Rect(nLeft,nTop,nRight,nBottom));

		Mat mergerDst(ROIMatDAPI.rows+10,ROIMatDAPI.cols*4+5*5,CV_8UC3,Scalar(255,255,255));
		Mat imageROI1,imageROI2,imageROI3,imageROIGreen;
		int nMargin = 5;
		imageROI1= mergerDst(Rect(nMargin,nMargin,ROIMatDAPI.cols,ROIMatDAPI.rows));
		imageROI2= mergerDst(Rect(nMargin*2 + ROIMatDAPI.cols,nMargin,ROIMatFITC.cols,ROIMatFITC.rows));
		imageROIGreen= mergerDst(Rect(nMargin*3 + ROIMatDAPI.cols+ ROIMatFITC.cols,nMargin,ROIMatGreen.cols,ROIMatGreen.rows));
		imageROI3= mergerDst(Rect(nMargin*4 + ROIMatDAPI.cols+ ROIMatFITC.cols+ROIMatGreen.cols,nMargin,ROIMatLink.cols,ROIMatLink.rows));
		ROIMatDAPI.copyTo(imageROI1);
		ROIMatFITC.copyTo(imageROI2);
		ROIMatGreen.copyTo(imageROIGreen);
		ROIMatLinkOri.copyTo(imageROI3);
		cv::rectangle(mergerDst, Rect(nMargin,nMargin,ROIMatDAPI.cols,ROIMatDAPI.rows), Scalar(0), 1, 8, 0);    
		cv::rectangle(mergerDst, Rect(nMargin*2 + ROIMatDAPI.cols,nMargin,ROIMatFITC.cols,ROIMatFITC.rows), Scalar(0), 1, 8, 0);    
		cv::rectangle(mergerDst, Rect(nMargin*3 + ROIMatDAPI.cols+ ROIMatFITC.cols,nMargin,ROIMatLink.cols,ROIMatLink.rows), Scalar(0), 1, 8, 0);    


		//hconcat(ROIMatDAPI,ROIMatFITC,ROIMatFITC);
		//hconcat(ROIMatFITC,ROIMatLinkOri,ROIMatDst);
		//hconcat(ROIMatDst,ROIMatLink,ROIMatDst);
		//hconcat(ROIMatFITC,ROIMatLinkOri,ROIMatDst);
		//Mat resizeDst;
		//resize(ROIMatDst,resizeDst,Size(ROIMatDst.cols*10,ROIMatDst.rows*10),0,0,CV_INTER_LINEAR);

		CString strImagePath;
		strImagePath.Format("Data\\Y_%d.tiff",i+1);
		//imwrite(strImagePath.GetBuffer(),ROIMatDst);
		imwrite(strImagePath.GetBuffer(),mergerDst);
#endif
	}

	m_ncurDebris = 0;
	for (int i=0;i<m_ceList[CTC_RESULT].arrCells.size();i++)
	{
		CString strDAPIlog,strFITClog;
		int didx = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_BLUE];
		int fidx = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_RED];
		//strDAPIlog.Format("%d:%.2f:%.2f",i+1,m_ceList[CTC_BLUE].arrCells[didx].fCircularity,m_ceList[CTC_BLUE].arrCells[didx].fRadiusRate);
		//strFITClog.Format("%d:%.2f:%.2f",i+1,m_ceList[CTC_RED].arrCells[fidx].fCircularity,m_ceList[CTC_RED].arrCells[fidx].fRadiusRate);
		strDAPIlog.Format("%d",i+1);
		strFITClog.Format("%d",i+1);

		Point cPt = m_ceList[CTC_RESULT].arrCells[i].arrCellPixels[0];
		cPt.x += 5;
		cPt.y -= 5;
		Scalar fontcolor = cvScalar(50, 50, 255);

		char strTemp[5] = {0};
		_itoa(i+1,strTemp,10);

		if (m_ceList[CTC_RESULT].arrCells[i].nSuspicionType>0)
		{
			fontcolor = cvScalar(0, 255, 255);
			m_ncurDebris++;
		}

		putText(m_finalResD, strDAPIlog.GetBuffer() , cPt, CV_FONT_HERSHEY_COMPLEX ,1, fontcolor,2);  
		putText(m_finalResF, strFITClog.GetBuffer() , cPt, CV_FONT_HERSHEY_COMPLEX ,1, fontcolor,2);  
		putText(m_finalSrcNumD, strTemp , cPt, CV_FONT_HERSHEY_COMPLEX ,1, fontcolor,2);  
		putText(m_finalSrcNumF, strTemp , cPt, CV_FONT_HERSHEY_COMPLEX ,1, fontcolor,2);  
 
		//putText(m_finalSrcNumG, strTemp , cPt, CV_FONT_HERSHEY_COMPLEX ,1, fontcolor,2); 
		strDAPIlog.ReleaseBuffer();
		strFITClog.ReleaseBuffer();
	}
	m_nDebrisSum += m_ncurDebris;
	hconcat(m_finalSrcNumD,m_finalResD,m_finalSrcNumD);
	hconcat(m_finalSrcNumF,m_finalResF,m_finalSrcNumF);

#ifdef GeneratePDF

	int nSize = m_ceList[CTC_RESULT].arrCells.size();
	int nRestCount = 0;
	sort(linkedDetail[CTC_BLUE].begin(),linkedDetail[CTC_BLUE].end(),SortByCSize);
	if (nSize>100)
		nSize = 100;
	CreatePDF("LINK",nSize,linkedDetail,nRestCount);
#endif

	CString strOutPut;
	strOutPut.Format("CTC Cell Count: ( %d )",m_ceList[CTC_RESULT].arrCells.size());
	OutputText(strOutPut);
	if (strImagePath.GetLength()>0)
		imwrite(strImagePath.GetBuffer(),addWResult);
	strImagePath.ReleaseBuffer();
	if (idx>=0)
	{
		DrawCompLines(idx);
		AddMergerCellData(m_finalResD,idx);
	}
	else
	{
		IacSaveAllCellsData(CTC_BLUE,0,m_DAPIFileName+".csv");
		IacSaveAllCellsData(CTC_RED,0,m_FITCFileName+".csv");
	}
	
	//SaveLogFile("ofProcessLINK out");
	g_criSection.Unlock();
	return 1;

}

int COpenFunc::CheckinGreenRect(std::vector<cv::Point> arrPixels,int nCTCID)
{

	Rect rc = boundingRect(arrPixels);

	for(int w=0;w<rc.width;w++)
	{
		for(int h=0;h<rc.height;h++)
		{
			int mapIdx = m_ceList[CTC_GREEN].m_curMapData.at<int>(rc.y+h,rc.x+w);
			if (mapIdx >0 && m_ceList[CTC_GREEN].arrCells.size()>=mapIdx)
			{
				m_ceList[CTC_GREEN].arrCells[mapIdx-1].nIDLS[CTC_RESULT] = nCTCID;
				return mapIdx;
			}
		}
	}
	return 0;
}

int COpenFunc::CheckIfInRect(Rect rc, int nID, int nCompType)
{
	for(int w=0;w<rc.width;w++)
	{
		for(int h=0;h<rc.height;h++)
		{
			int mapBlueIdx = m_ceList[CTC_BLUE].m_curMapData.at<int>(rc.y+h,rc.x+w);
			int mapCompIdx = m_ceList[nCompType].m_curMapData.at<int>(rc.y+h,rc.x+w);
			if (mapBlueIdx ==(nID+1) && mapCompIdx>0)
			{
				m_ceList[CTC_BLUE].arrCells[mapBlueIdx-1].nIDLS[nCompType] = mapCompIdx-1;
				m_ceList[nCompType].arrCells[mapCompIdx-1].nIDLS[CTC_BLUE] = mapBlueIdx-1;
				return (mapCompIdx);
			}
		}
	}
	return 0;
}

Mat convertTo3Channels( Mat &ImgR, Mat &ImgG, Mat &ImgB)
{
	/*
	Mat R_b(ImgB.rows,ImgB.cols,CV_8UC3,Scalar(0,0,255));
	Mat G_b(ImgB.rows,ImgB.cols,CV_8UC3,Scalar(0,255,0));
	Mat B_b(ImgB.rows,ImgB.cols,CV_8UC3,Scalar(255,0,0));

	return Mat();
	*/
	Mat three_channel = Mat::zeros(ImgB.rows,ImgB.cols,CV_8UC3);
	Mat rb_channel = Mat::zeros(ImgB.rows,ImgB.cols,CV_8UC3);
	Mat bg_channel = Mat::zeros(ImgB.rows,ImgB.cols,CV_8UC3);
    Mat zero_channel = Mat::zeros(ImgB.rows,ImgB.cols,CV_8UC1);

	vector<Mat> bgR,bgG,bgB;
	split(ImgR,bgR);  
	split(ImgG,bgG);  
	split(ImgB,bgB);  

	vector<Mat> channels,RBchannels,BGchannels;

	channels.push_back(bgB[0]);
	channels.push_back(bgG[0]);
	channels.push_back(bgR[0]);
	
	merge(channels,three_channel);
	/*
	RBchannels.push_back(bgB[0]);
	RBchannels.push_back(zero_channel);
	RBchannels.push_back(bgR[0]);

	merge(RBchannels,rb_channel);

	BGchannels.push_back(bgB[0]);
	BGchannels.push_back(bgG[0]);
	BGchannels.push_back(zero_channel);

	merge(BGchannels,bg_channel);
	*/
	/*
	Mat blueDAPI,redFITC,greenCD45,addWResult;
	Mat blue(ImgR.rows,ImgR.cols,CV_8UC3,Scalar(255,0,0));
	Mat red(ImgR.rows,ImgR.cols,CV_8UC3,Scalar(0,0,255));
	Mat green(ImgR.rows,ImgR.cols,CV_8UC3,Scalar(0,255,0));

	cv::bitwise_and(blue,ImgB,blueDAPI);
	cv::bitwise_and(red,ImgR,redFITC);
	double alpha = 0.5; 
	double beta =  2.0;
	addWeighted( blueDAPI, alpha, redFITC, beta, 0.0,addWResult);
	*/
	return three_channel;
}
/*
int COpenFunc::CompareMapImage(int nType01, int nType)
{

	Rect rc = boundingRect(arrPixels);

	for(int w=0;w<rc.width;w++)
	{
		for(int h=0;h<rc.height;h++)
		{
			int mapIdx = m_ceList[nType].m_curMapData.at<int>(rc.y+h,rc.x+w);
			if (mapIdx >0 && m_ceList[nType].arrCells.size()>=mapIdx)
			{
				return mapIdx;
			}
		}
	}
	return 0;
}
*/
int COpenFunc::CompareMapImage(int nType01, Mat result01, int nType02, Mat result02)
{
	if (nType01<CTC_BLUE || nType01>=CTC_RESULT)
		return 0;
	if (nType02<CTC_BLUE || nType02>=CTC_RESULT)
		return 0;

	cv::Mat resultand,resultand_8u;
	cv::bitwise_and(nType01,nType02,resultand);
	resultand.convertTo(resultand_8u, CV_8U);
	vector<vector<Point> > contours;
	findContours(resultand_8u, contours, CV_RETR_EXTERNAL, CV_CHAIN_APPROX_NONE);

	int nDict = 3;
	Rect rc;

	for (size_t i = 0; i < contours.size(); i++)
	{
		if (contours[i].size()<nDict)
			continue;

		Point pt = contours[i][0];
		int map01Idx = m_ceList[nType01].m_curMapData.at<int>(pt.y,pt.x);
		int map02Idx = m_ceList[nType02].m_curMapData.at<int>(pt.y,pt.x);

		m_ceList[nType01].arrCells[map01Idx-1].nIDLS[nType02] = map02Idx-1;
		m_ceList[nType02].arrCells[map02Idx-1].nIDLS[nType01] = map01Idx-1;


	}

	return 0;
}


int COpenFunc::ofProcessLINK(Mat srcDAPIImg, Mat srcFITCImg, Mat srcGreenImg, 
							 Mat srcDAPIBlackImg, Mat srcFITCBlackImg,Mat srcGreenBlackImg, 
							 CString strImagePath, int minPixel,int idx=-1)
{
	g_criSection.Lock();
	if (srcDAPIImg.cols == 0 ||srcFITCImg.cols == 0 ||srcDAPIBlackImg.rows == 0 ||srcFITCBlackImg.rows == 0)
	{
		MessageBox(NULL,"parameter error!","",MB_OK);
		return 0;
	}
	g_nCurAIFinished = 0;
	g_nCurAISum = 0;
	m_ncurProcess = CTC_RESULT;
	ClearCellProfile(CTC_RESULT);
	if (m_bEnableAI==true)
		ResetEvent(g_hAIFinished);

	Mat ROIMatDAPI,ROIMatFITC,ROIMatLink,ROIMatLinkOri,ROIMatDst,ROIMatGreen;

	cv::Mat resultDAPI = srcDAPIBlackImg;
	cv::Mat resultFITC = srcFITCBlackImg;
	cv::Mat resultGreen = srcGreenBlackImg;

	int nCTCSize = 0,nCTCAIChecked = 0, nSumBG = 0, nSumBR = 0, nSumBGR = 0;
	//CompareMapImage(CTC_BLUE,resultDAPI,CTC_RED,resultFITC);
	//CompareMapImage(CTC_BLUE,resultDAPI,CTC_GREEN,resultGreen);
	/*
	for (int Bidx = 0;Bidx<m_ceList[CTC_BLUE].arrCells.size();Bidx++)
	{
		int nRetCompR = CheckIfInRect(m_ceList[CTC_BLUE].arrCells[Bidx].cellRC,CTC_RED);
		int nRetCompG = CheckIfInRect(m_ceList[CTC_BLUE].arrCells[Bidx].cellRC,CTC_GREEN);
		if (nRetCompR>0 && nRetCompG>0)
			nSumBGR++;
		else
		{
			if (nRetCompR>0)
				nSumBR++;
			if (nRetCompG>0)
				nSumBG++;
		}
	}
	*/
	Mat addWResult = convertTo3Channels(srcFITCImg,srcGreenImg,srcDAPIImg);

#ifdef GeneratePDF
	std::vector<CeDetail> linkedDetail[2],restDetail[2];
#endif
	m_finalResD = srcDAPIImg.clone();
	m_finalResF = srcFITCImg.clone();
	m_finalResG = srcGreenImg.clone();
	m_nCurCtcBRGSum = 0;
	m_nCurBRSum = 0;
	m_ncurDebris = 0;

	for (int Bidx = 0; Bidx < m_ceList[CTC_BLUE].arrCells.size(); Bidx++)
	{
		int nRedIdx = CheckIfInRect(m_ceList[CTC_BLUE].arrCells[Bidx].cellRC,m_ceList[CTC_BLUE].arrCells[Bidx].nIDLS[CTC_BLUE],CTC_RED)-1;
		int nGreenIdx = CheckIfInRect(m_ceList[CTC_BLUE].arrCells[Bidx].cellRC,m_ceList[CTC_BLUE].arrCells[Bidx].nIDLS[CTC_BLUE],CTC_GREEN)-1;
		if (nRedIdx>=0 )//&& nGreenIdx<0
		{
			m_ceList[CTC_RESULT].arrCells.push_back(m_ceList[CTC_BLUE].arrCells[Bidx]);
			cv::Rect rcCTC;
			rcCTC = m_ceList[CTC_BLUE].arrCells[Bidx].cellRC | m_ceList[CTC_RED].arrCells[nRedIdx].cellRC;
			if (nGreenIdx>=0)
				rcCTC |= m_ceList[CTC_GREEN].arrCells[nGreenIdx].cellRC;

			int nCtcIdx = m_ceList[CTC_RESULT].arrCells.size()-1;
			m_ceList[CTC_RESULT].arrCells[nCtcIdx].cellRC = rcCTC;
			m_ceList[CTC_BLUE].arrCells[Bidx].nIDLS[CTC_RESULT] = nCtcIdx+1;
			m_ceList[CTC_RED].arrCells[nRedIdx].nIDLS[CTC_RESULT] = nCtcIdx+1;
			m_ceList[CTC_RESULT].arrCells[nCtcIdx].nIDLS[CTC_BLUE] = Bidx;
			m_ceList[CTC_RESULT].arrCells[nCtcIdx].nIDLS[CTC_RED] = nRedIdx;
			m_ceList[CTC_RESULT].arrCells[nCtcIdx].nIDLS[CTC_RESULT] = nCtcIdx+1;
			m_ceList[CTC_RESULT].arrCells[nCtcIdx].nIDLS[CTC_GREEN] = nGreenIdx;

			int ndeRet = CheckIfDebris(Bidx,nRedIdx,0,false);
			if(ndeRet>0)
			{
				m_ceList[CTC_RESULT].arrCells[nCtcIdx].nSuspicionType = ndeRet;//CTC_SUSPICION_Debris;
				m_ceList[CTC_BLUE].arrCells[Bidx].nSuspicionType = ndeRet;
				m_ncurDebris++;
			}

#ifdef UseAI
			if (m_bEnableAI==true && ndeRet==0 && nGreenIdx<0)
			{
					/*
				Rect rcAI = rcCTC;
				int NdR = rcAI.height > rcAI.width ? rcAI.height : rcAI.width;
				rcAI.height = rcAI.width = NdR;

				rcAI += Point(-2, -2); 
				rcAI += Size(4, 4); 
				if (rcAI.x<0) rcAI.x = 0;
				if (rcAI.y<0) rcAI.y = 0;

				int nXoffset = 0,nYoffset = 0;
				nXoffset = (rcAI.width+rcAI.x)-m_nPicWidth;
				nYoffset = (rcAI.height+rcAI.y)-m_nPicHeight;
				if (nXoffset>0)
					rcAI.x -= nXoffset;
				if (nYoffset>0)
					rcAI.y -= nYoffset;

				Mat AI_ROI = addWResult(rcAI);//
				setAIQueData(idx,nCtcIdx,AI_ROI);
	
				int nAIRet = CTC_AIDetect(AI_ROI);
				m_ceList[CTC_RESULT].arrCells[nCtcIdx].nAI_Check = nAIRet;
				CString strAIROIpath;
				
				if (nAIRet==1)
				{
					strAIROIpath.Format("imagedata\\%s\\%d-%d.png","pass",idx,nCtcIdx+1);
				}
				else
				{
					strAIROIpath.Format("imagedata\\%s\\%d-%d.png","fail",idx,nCtcIdx+1);
				}
				imwrite(strAIROIpath.GetBuffer(0),AI_ROI);
				*/
			}
#endif
			if (m_ceList[CTC_RESULT].arrCells[nCtcIdx].nAI_Check>0)
				cv::rectangle(m_finalResD, rcCTC, cv::Scalar(0,255,0), 2, 8, 0);
			else
				cv::rectangle(m_finalResD, rcCTC, cv::Scalar(0,200,200), 1, 8, 0);
		}
		if (m_ceList[CTC_BLUE].arrCells[Bidx].nSuspicionType <=0)
		{
			if (nRedIdx>=0 && nGreenIdx>=0)
				m_nCurCtcBRGSum++;
			else
			{
				if (nRedIdx>=0)
					m_nCurBRSum++;
				else if (nGreenIdx>=0)
					m_nCtc_BGSum++;
				else
					m_nCtc_BOnlySum++;
			}
		}
	}
	CTC_AI_ReleaseSemaphore();

	m_nDebrisSum += m_ncurDebris;
	m_nCtc_BRGSum += m_nCurCtcBRGSum;
	m_nCtc_BRSum += m_nCurBRSum;
	m_ncurMergeSum = m_ceList[CTC_RESULT].arrCells.size();
	//All Cells MeanLight===========================================================================================
	int nDapiAllCellsMeanLight = 0;
	int nFitcAllCellsMeanLight = 0;
	int nGreenAllCellsMeanLight = 0;
	int nNum = 0;
	for (size_t i = 0; i < m_ceList[CTC_RESULT].arrCells.size(); i++)
	{
		int nBlueIdx = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_BLUE];
		int nRedIdx = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_RED];

		nDapiAllCellsMeanLight += m_ceList[CTC_BLUE].arrCells[nBlueIdx].nCellMeanLight;
		nFitcAllCellsMeanLight += m_ceList[CTC_RED].arrCells[nRedIdx].nCellMeanLight;
		nNum++;
	}
	if(nNum>0)
	{
		m_ceList[CTC_BLUE].nAllCellsMeanLight = nDapiAllCellsMeanLight/nNum;
		m_ceList[CTC_RED].nAllCellsMeanLight = nFitcAllCellsMeanLight/nNum;
	}
	//end ========================================================================================================


	for (int i=0;i<m_ceList[CTC_RESULT].arrCells.size();i++)
	{
		CString strDAPIlog,strFITClog,strGreenlog;
		int didx = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_BLUE];
		int fidx = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_RED];
		//strDAPIlog.Format("%d:%.2f:%.2f",i+1,m_ceList[CTC_BLUE].arrCells[didx].fCircularity,m_ceList[CTC_BLUE].arrCells[didx].fRadiusRate);
		//strFITClog.Format("%d:%.2f:%.2f",i+1,m_ceList[CTC_RED].arrCells[fidx].fCircularity,m_ceList[CTC_RED].arrCells[fidx].fRadiusRate);
		strDAPIlog.Format("%d",i+1);
		strFITClog.Format("%d",i+1);
		if (m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_GREEN]>=0)
			strGreenlog.Format("%d",i+1);
		else
		{
			strDAPIlog.Format("%d-",i+1);
			strGreenlog = "-";
		}

		Point cPt = m_ceList[CTC_RESULT].arrCells[i].arrCellPixels[0];
		cPt.x += 5;
		cPt.y -= 5;
		Scalar fontcolor = cvScalar(50, 50, 255);

		char strTemp[5] = {0};
		_itoa(i+1,strTemp,10);

		if (m_ceList[CTC_RESULT].arrCells[i].nSuspicionType>0)
		{
			fontcolor = cvScalar(0, 255, 255);
		}

		putText(m_finalResD, strDAPIlog.GetBuffer() , cPt, CV_FONT_HERSHEY_COMPLEX ,1, fontcolor,2);  
		putText(m_finalResF, strFITClog.GetBuffer() , cPt, CV_FONT_HERSHEY_COMPLEX ,1, fontcolor,2); 
		putText(m_finalResG, strGreenlog.GetBuffer() , cPt, CV_FONT_HERSHEY_COMPLEX ,1, fontcolor,2); 

		strDAPIlog.ReleaseBuffer();
		strFITClog.ReleaseBuffer();
		strGreenlog.ReleaseBuffer();
	}

	CString strOutPut;
	strOutPut.Format("CTC Cell Count: ( %d )",m_nCurBRSum);
	OutputText(strOutPut);
	if (strImagePath.GetLength()>0)
		cv::imwrite(strImagePath.GetBuffer(),addWResult);
	strImagePath.ReleaseBuffer();
	if (idx>=0)
	{
		DrawCompLines(idx);
		AddMergerCellData(m_finalResD,idx);
	}

	g_criSection.Unlock();
	return 1;

}


/*
int COpenFunc::ofProcessLINK(Mat srcDAPIImg, Mat srcFITCImg, Mat srcGreenImg, 
							 Mat srcDAPIBlackImg, Mat srcFITCBlackImg,Mat srcGreenBlackImg, 
							 CString strImagePath, int minPixel,int idx=-1)
{
	g_criSection.Lock();
	if (srcDAPIImg.cols == 0 ||srcFITCImg.cols == 0 ||srcDAPIBlackImg.rows == 0 ||srcFITCBlackImg.rows == 0)
	{
		MessageBox(NULL,"参数错误","",MB_OK);
		return 0;
	}
	m_ncurProcess = CTC_RESULT;
	ClearCellProfile(CTC_RESULT);


	Mat ROIMatDAPI,ROIMatFITC,ROIMatLink,ROIMatLinkOri,ROIMatDst,ROIMatGreen;

	cv::Mat resultDAPI = srcDAPIBlackImg;
	cv::Mat resultFITC = srcFITCBlackImg;
	cv::Mat resultGreen = srcGreenBlackImg;


	//convertTo3Channels(srcFITCImg,srcGreenImg,srcDAPIImg);

	cv::Mat resultand,resultand_8u,resultandGreen;
	cv::bitwise_and(resultDAPI,resultFITC,resultand);
	//cv::bitwise_and(resultand,resultGreen,resultandGreen);

	resultand.convertTo(resultand_8u, CV_8U);
	vector<vector<Point> > contours;
	findContours(resultand_8u, contours, CV_RETR_EXTERNAL, CV_CHAIN_APPROX_NONE);

	//Mat addWResult = m_curDAPIProcess + m_curFITCProcess;
	//addWeighted( m_curDAPIProcess, 0.5, m_curFITCProcess, 0.5, 0.0,addWResult);
	Mat addWResult = convertTo3Channels(srcFITCImg,srcGreenImg,srcDAPIImg);

#ifdef GeneratePDF
	std::vector<CeDetail> linkedDetail[2],restDetail[2];
#endif
	m_finalResD = srcDAPIImg.clone();
	m_finalResF = srcFITCImg.clone();
	m_finalResG = srcGreenImg.clone();
	m_finalSrcNumD = srcDAPIImg.clone();
	m_finalSrcNumF = srcFITCImg.clone();
	m_finalSrcNumG = srcGreenImg.clone();

	std::vector<std::vector<cv::Point>> tempDAPIcs,tempFITCcs,tempGreencs;

	for(int i=0;i<m_ceList[CTC_BLUE].arrCells.size();i++)
		tempDAPIcs.push_back(m_ceList[CTC_BLUE].arrCells[i].arrCellPixels);

	for(int i=0;i<m_ceList[CTC_RED].arrCells.size();i++)
		tempFITCcs.push_back(m_ceList[CTC_RED].arrCells[i].arrCellPixels);

	for(int i=0;i<m_ceList[CTC_GREEN].arrCells.size();i++)
		tempGreencs.push_back(m_ceList[CTC_GREEN].arrCells[i].arrCellPixels);

	for (size_t i = 0; i < tempDAPIcs.size(); i++)
	{
		cv::drawContours(m_finalResD,tempDAPIcs,i,m_sConfig.m_DLineColor,m_sConfig.m_nDLineWidth);//cv::Scalar(255,0,0)
		cv::drawContours(m_finalResF,tempDAPIcs,i,m_sConfig.m_DLineColor,m_sConfig.m_nDLineWidth);//cv::Scalar(255,0,0)
		cv::drawContours(m_finalResG,tempDAPIcs,i,m_sConfig.m_DLineColor,m_sConfig.m_nDLineWidth);
	}

	for (size_t i = 0; i < tempFITCcs.size(); i++)
	{
		cv::drawContours(m_finalResD,tempFITCcs,i,m_sConfig.m_FLineColor,m_sConfig.m_nFLineWidth);//cv::Scalar(0,0,255)
		cv::drawContours(m_finalResF,tempFITCcs,i,m_sConfig.m_FLineColor,m_sConfig.m_nFLineWidth);//cv::Scalar(0,0,255)
	}

	for (size_t i = 0; i < tempGreencs.size(); i++)
	{
		cv::drawContours(m_finalResG,tempGreencs,i,cv::Scalar(0,255,0),1);//
	}

	//All Cells MeanLight===========================================================================================
	int nDapiAllCellsMeanLight = 0;
	int nFitcAllCellsMeanLight = 0;
	int nGreenAllCellsMeanLight = 0;
	int nNum = 0;
	for (size_t i = 0; i < contours.size(); i++)
	{
		if (contours[i].size()<10)
			continue;
		cv::Point pt = contours[i][0];
		int mapDAPIIdx = m_ceList[CTC_BLUE].m_curMapData.at<int>(pt.y,pt.x);
		int mapFITCIdx = m_ceList[CTC_RED].m_curMapData.at<int>(pt.y,pt.x);

		nDapiAllCellsMeanLight += m_ceList[CTC_BLUE].arrCells[mapDAPIIdx-1].nCellMeanLight;
		nFitcAllCellsMeanLight += m_ceList[CTC_RED].arrCells[mapFITCIdx-1].nCellMeanLight;
		nNum++;
	}
	if(nNum>0)
	{
		m_ceList[CTC_BLUE].nAllCellsMeanLight = nDapiAllCellsMeanLight/nNum;
		m_ceList[CTC_RED].nAllCellsMeanLight = nFitcAllCellsMeanLight/nNum;
	}
	//end ========================================================================================================
	int nDict = 3;
	if (minPixel>0)
		nDict = sqrt(minPixel)+1;
	Rect rc;

	for (size_t i = 0; i < contours.size(); i++)
	{
		//if (contours[i].size()<nDict)
		//	continue;

		Mat gtemp = m_ceList[CTC_GREEN].m_curMapData.clone();
		Point pt = contours[i][0];
		int mapDAPIIdx = m_ceList[CTC_BLUE].m_curMapData.at<int>(pt.y,pt.x);
		int mapFITCIdx = m_ceList[CTC_RED].m_curMapData.at<int>(pt.y,pt.x);

		m_ceList[CTC_RESULT].arrCells.push_back(m_ceList[CTC_BLUE].arrCells[mapDAPIIdx-1]);//thor 815 1630
		int nCtcIdx = m_ceList[CTC_RESULT].arrCells.size()-1;
		m_ceList[CTC_BLUE].arrCells[mapDAPIIdx-1].nIDLS[CTC_RESULT] = nCtcIdx+1;
		m_ceList[CTC_RED].arrCells[mapFITCIdx-1].nIDLS[CTC_RESULT] = nCtcIdx+1;

		m_ceList[CTC_RESULT].arrCells[nCtcIdx].nIDLS[CTC_BLUE] = mapDAPIIdx-1;
		m_ceList[CTC_RESULT].arrCells[nCtcIdx].nIDLS[CTC_RED] = mapFITCIdx-1;
		int nGreenItem = CheckinGreenRect(contours[i],nCtcIdx+1);
		m_ceList[CTC_RESULT].arrCells[nCtcIdx].nIDLS[CTC_GREEN] = nGreenItem-1;
		m_ceList[CTC_RESULT].arrCells[nCtcIdx].nIDLS[CTC_RESULT] = nCtcIdx+1;
		//************************************************************************************************
		m_ceList[CTC_BLUE].arrCells[mapDAPIIdx-1].nIDLS[CTC_BLUE] = mapDAPIIdx-1;
		m_ceList[CTC_BLUE].arrCells[mapDAPIIdx-1].nIDLS[CTC_RED] = mapFITCIdx-1;
		m_ceList[CTC_BLUE].arrCells[mapDAPIIdx-1].nIDLS[CTC_GREEN] = nGreenItem-1;
		//*************************************************************************************************
		cv::Rect rcCTC;
		cv::Rect rcBlue = boundingRect(m_ceList[CTC_BLUE].arrCells[mapDAPIIdx-1].arrCellPixels);
		cv::Rect rcRed = boundingRect(m_ceList[CTC_RED].arrCells[mapFITCIdx-1].arrCellPixels);
		rcCTC = m_ceList[CTC_BLUE].arrCells[mapDAPIIdx-1].cellRC | m_ceList[CTC_RED].arrCells[mapFITCIdx-1].cellRC;
		cv::Rect rcGreen(0,0,0,0);
		if (nGreenItem>0)
		    rcGreen = boundingRect(m_ceList[CTC_GREEN].arrCells[nGreenItem-1].arrCellPixels);
		if (rcGreen.width>0 && rcGreen.height>0)
			rcCTC |= rcGreen;

		m_ceList[CTC_RESULT].arrCells[nCtcIdx].cellRC = rcCTC;

		int nRet = CheckIfDebris(mapDAPIIdx-1,mapFITCIdx-1,0,false);
		if(nRet>0)
		{
			m_ceList[CTC_RESULT].arrCells[nCtcIdx].nSuspicionType = nRet;//CTC_SUSPICION_Debris;
			m_ceList[CTC_BLUE].arrCells[mapDAPIIdx-1].nSuspicionType = nRet;
		}

#ifdef UseAI

		Mat AI_ROI = addWResult(rcCTC);
		int nAIRet = CTC_AIDetect(AI_ROI);
		m_ceList[CTC_RESULT].arrCells[nCtcIdx].nAI_Check = nAIRet;
#endif
		if (m_ceList[CTC_RESULT].arrCells[nCtcIdx].nAI_Check>0)
			cv::rectangle(m_finalResD, rcCTC, cv::Scalar(0,255,0), 2, 8, 0);
		else
			cv::rectangle(m_finalResD, rcCTC, cv::Scalar(0,200,200), 1, 8, 0);

#ifdef GeneratePDF

		linkedDetail[CTC_BLUE].push_back(m_ceList[CTC_BLUE].arrCells[mapDAPIIdx-1]);
		linkedDetail[CTC_RED].push_back(m_ceList[CTC_RED].arrCells[mapFITCIdx-1]);

		rc = boundingRect(m_ceList[CTC_BLUE].arrCells[mapDAPIIdx-1].arrCellPixels);
		int nTop, nLeft, nRight, nBottom;
		if(rc.x-5<0) nLeft = 0; else nLeft = rc.x-5;
		if((rc.x+rc.width+10)>srcDAPIImg.cols) nRight = srcDAPIImg.cols-rc.x; else nRight = rc.width+10;
		if(rc.y-5<0) nTop = rc.y; else nTop = rc.y-5;
		if((rc.y+ rc.height+10)>srcDAPIImg.rows) nBottom = srcDAPIImg.rows-rc.y; else nBottom = rc.height+10;

		ROIMatLinkOri = m_finalResD(Rect(nLeft,nTop,nRight,nBottom)).clone();
		ROIMatDAPI = srcDAPIImg(Rect(nLeft,nTop,nRight,nBottom));
		ROIMatFITC = srcFITCImg(Rect(nLeft,nTop,nRight,nBottom));
		ROIMatLink = m_finalResD(Rect(nLeft,nTop,nRight,nBottom));
		ROIMatGreen = m_finalResG(Rect(nLeft,nTop,nRight,nBottom));

		Mat mergerDst(ROIMatDAPI.rows+10,ROIMatDAPI.cols*4+5*5,CV_8UC3,Scalar(255,255,255));
		Mat imageROI1,imageROI2,imageROI3,imageROIGreen;
		int nMargin = 5;
		imageROI1= mergerDst(Rect(nMargin,nMargin,ROIMatDAPI.cols,ROIMatDAPI.rows));
		imageROI2= mergerDst(Rect(nMargin*2 + ROIMatDAPI.cols,nMargin,ROIMatFITC.cols,ROIMatFITC.rows));
		imageROIGreen= mergerDst(Rect(nMargin*3 + ROIMatDAPI.cols+ ROIMatFITC.cols,nMargin,ROIMatGreen.cols,ROIMatGreen.rows));
		imageROI3= mergerDst(Rect(nMargin*4 + ROIMatDAPI.cols+ ROIMatFITC.cols+ROIMatGreen.cols,nMargin,ROIMatLink.cols,ROIMatLink.rows));
		ROIMatDAPI.copyTo(imageROI1);
		ROIMatFITC.copyTo(imageROI2);
		ROIMatGreen.copyTo(imageROIGreen);
		ROIMatLinkOri.copyTo(imageROI3);
		cv::rectangle(mergerDst, Rect(nMargin,nMargin,ROIMatDAPI.cols,ROIMatDAPI.rows), Scalar(0), 1, 8, 0);    
		cv::rectangle(mergerDst, Rect(nMargin*2 + ROIMatDAPI.cols,nMargin,ROIMatFITC.cols,ROIMatFITC.rows), Scalar(0), 1, 8, 0);    
		cv::rectangle(mergerDst, Rect(nMargin*3 + ROIMatDAPI.cols+ ROIMatFITC.cols,nMargin,ROIMatLink.cols,ROIMatLink.rows), Scalar(0), 1, 8, 0);    


		//hconcat(ROIMatDAPI,ROIMatFITC,ROIMatFITC);
		//hconcat(ROIMatFITC,ROIMatLinkOri,ROIMatDst);
		//hconcat(ROIMatDst,ROIMatLink,ROIMatDst);
		//hconcat(ROIMatFITC,ROIMatLinkOri,ROIMatDst);
		//Mat resizeDst;
		//resize(ROIMatDst,resizeDst,Size(ROIMatDst.cols*10,ROIMatDst.rows*10),0,0,CV_INTER_LINEAR);

		CString strImagePath;
		strImagePath.Format("Data\\Y_%d.tiff",i+1);
		//imwrite(strImagePath.GetBuffer(),ROIMatDst);
		imwrite(strImagePath.GetBuffer(),mergerDst);
#endif
	}

	m_nCurrentCtcBRGSum = 0;
	m_ncurDebris = 0;
	for (int i=0;i<m_ceList[CTC_RESULT].arrCells.size();i++)
	{
		CString strDAPIlog,strFITClog,strGreenlog;
		int didx = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_BLUE];
		int fidx = m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_RED];
		//strDAPIlog.Format("%d:%.2f:%.2f",i+1,m_ceList[CTC_BLUE].arrCells[didx].fCircularity,m_ceList[CTC_BLUE].arrCells[didx].fRadiusRate);
		//strFITClog.Format("%d:%.2f:%.2f",i+1,m_ceList[CTC_RED].arrCells[fidx].fCircularity,m_ceList[CTC_RED].arrCells[fidx].fRadiusRate);
		strDAPIlog.Format("%d",i+1);
		strFITClog.Format("%d",i+1);
		if (m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_GREEN]>=0)
			strGreenlog.Format("%d",i+1);
		else
		{
			strDAPIlog.Format("%d-",i+1);
			strGreenlog = "-";
		}
		
		Point cPt = m_ceList[CTC_RESULT].arrCells[i].arrCellPixels[0];
		cPt.x += 5;
		cPt.y -= 5;
		Scalar fontcolor = cvScalar(50, 50, 255);

		char strTemp[5] = {0};
		_itoa(i+1,strTemp,10);

		if (m_ceList[CTC_RESULT].arrCells[i].nSuspicionType>0)
		{
			fontcolor = cvScalar(0, 255, 255);
			m_ncurDebris++;
		}
		else
		{
			if (m_ceList[CTC_RESULT].arrCells[i].nIDLS[CTC_GREEN] >=0)
			{
				m_nCurrentCtcBRGSum++;
			}
		}



		putText(m_finalResD, strDAPIlog.GetBuffer() , cPt, CV_FONT_HERSHEY_COMPLEX ,1, fontcolor,2);  
		putText(m_finalResF, strFITClog.GetBuffer() , cPt, CV_FONT_HERSHEY_COMPLEX ,1, fontcolor,2); 
		putText(m_finalResG, strGreenlog.GetBuffer() , cPt, CV_FONT_HERSHEY_COMPLEX ,1, fontcolor,2); 

		putText(m_finalSrcNumD, strTemp , cPt, CV_FONT_HERSHEY_COMPLEX ,1, fontcolor,2);  
		putText(m_finalSrcNumF, strTemp , cPt, CV_FONT_HERSHEY_COMPLEX ,1, fontcolor,2); 
		putText(m_finalSrcNumG, strTemp , cPt, CV_FONT_HERSHEY_COMPLEX ,1, fontcolor,2); 
		strDAPIlog.ReleaseBuffer();
		strFITClog.ReleaseBuffer();
		strGreenlog.ReleaseBuffer();
	}
	m_nDebrisSum += m_ncurDebris;
	m_nCtc_BRGSum += m_nCurrentCtcBRGSum;
	//Temp**********************************************************
	for (int i=0;i<m_ceList[CTC_BLUE].arrCells.size();i++)
	{
		if (m_ceList[CTC_BLUE].arrCells[i].nIDLS[CTC_GREEN] >=0)
			m_nCtc_BGSum++;
		else
			if (m_ceList[CTC_BLUE].arrCells[i].nIDLS[CTC_RED] ==0)
				m_nCtc_BOnlySum++;
	}
	//**********************************************************
	hconcat(m_finalSrcNumD,m_finalResD,m_finalSrcNumD);
	hconcat(m_finalSrcNumF,m_finalResF,m_finalSrcNumF);
	hconcat(m_finalSrcNumG,m_finalResG,m_finalSrcNumG);

#ifdef GeneratePDF

	int nSize = m_ceList[CTC_RESULT].arrCells.size();
	int nRestCount = 0;
	sort(linkedDetail[CTC_BLUE].begin(),linkedDetail[CTC_BLUE].end(),SortByCSize);
	if (nSize>100)
		nSize = 100;
	CreatePDF("LINK",nSize,linkedDetail,nRestCount);
#endif

	m_ncurMergeSum = m_ceList[CTC_RESULT].arrCells.size();
	m_nAllMergeSum += m_ncurMergeSum;
	CString strOutPut;
	strOutPut.Format("CTC Cell Count: ( %d )",m_ncurMergeSum);
	OutputText(strOutPut);
	if (strImagePath.GetLength()>0)
		cv::imwrite(strImagePath.GetBuffer(),addWResult);
	strImagePath.ReleaseBuffer();
	if (idx>=0)
	{
		DrawCompLines(idx);
		AddMergerCellData(m_finalResD,idx);
	}
	else
	{
		//IacSaveAllCellsData(CTC_BLUE,0,m_DAPIFileName+".csv");
		//IacSaveAllCellsData(CTC_RED,0,m_FITCFileName+".csv");
	}

	g_criSection.Unlock();
	return 1;

}
*/
void COpenFunc::IacSaveOneSightData(CString fileName, bool bEnd)
{
	CStdioFile file;
	BOOL ret = file.Open(fileName,CFile::modeCreate | CFile::modeNoTruncate | CFile::modeWrite);
	if(ret==0)
		return;

	int nErr = ::GetLastError();
	if(nErr==32)
	{
		AfxMessageBox("ERROR: The result csv file has already been opened!!");
		return;
	}

	if (nErr != 183)
	{
		CString strHEAD = "FileName,Hoechst-sum,EpCAM-sum,Green-Sum,EpCAM+cd45-(Debris-), EpCAM+cd45+(Debris-), Debris,CTC\n";
		file.WriteString(strHEAD);
	}
	file.SeekToEnd();
	CString strLine;
	CString strFileName;


	if (bEnd)
	{
		strLine.Format(_T("%s")_T(",%d")_T(",%d")_T(",%d")_T(",%d")_T(",%d")_T(",Debris:%d")_T(",CTC(repeat-):%d")_T(",epcam-cd45-(Debris-):%d")_T(",epcam-cd45+(Debris-):%d")_T("\n")
 			,"Total Count",m_nAllDAPISum,m_nAllFITCSum,m_nAllGreenSum,m_nCtc_BRSum,m_nCtc_BRGSum,m_nDebrisSum,(m_nCtc_BRSum-m_nRepeatCtcBRCount)
			,m_nCtc_BOnlySum,m_nCtc_BGSum);
		file.WriteString(strLine);
		strLine.Format(_T("RepeatAll:%d")_T(",epcam+cd45+:%d")_T(",Debris:%d")_T(",EpCAM+cd45-:%d")_T(",epcam-cd45-:%d")_T(",epcam-cd45+:%d")_T("\n")
			,m_nRepeatCount,m_nRepeatCtcBRGCount,m_nRepeatDebrisCount,m_nRepeatCtcBRCount
			,m_nRepeatCtcBOnlyCount,m_nRepeatCtcBGCount);

	}
	else
	{
		strLine.Format(_T("%s")_T(",%d")_T(",%d")_T(",%d")_T(",%d")_T(",%d")_T(",%d")_T(",%d")_T("\n")
		,m_DAPIFileName,m_ncurDAPISum,m_ncurFITCSum,m_ncurGreenSum,m_nCurBRSum,m_nCurCtcBRGSum,m_ncurDebris,
		m_nCurBRSum);
	}

	file.WriteString(strLine);
	file.Close();
}

void COpenFunc::SaveCSVFile02(CString fileName, CString strLine)
{

	CStdioFile file;
	BOOL ret = file.Open(fileName,CFile::modeCreate | CFile::modeNoTruncate | CFile::modeWrite);
	if(ret==0)
		return;

	int nErr = ::GetLastError();
	if(nErr==32)
	{
		AfxMessageBox("ERROR: The result csv file has already been opened!!");
		return;
	}

	if (nErr != 183)
	{
		CString strHEAD = "FileIndex,CTC NO., Cell-MeanLight,Cell-Size\n";
		file.WriteString(strHEAD);
	}
	file.SeekToEnd();

	file.WriteString(strLine);
	file.Close();
}

void COpenFunc::SaveCSVFile03(CString fileName, CString strLine)
{

	CStdioFile file;
	BOOL ret = file.Open(fileName,CFile::modeCreate | CFile::modeNoTruncate | CFile::modeWrite);
	if(ret==0)
		return;

	int nErr = ::GetLastError();
	if(nErr==32)
	{
		AfxMessageBox("ERROR: The result csv file has already been opened!!");
		return;
	}

	if (nErr != 183)
	{
		CString strHEAD = "File Name,Target No., Hoechst-cell,EpCAM-AF594-cell,CTC-cell,Hoechst size,Hoechst mean,All-HM,EpCAM-AF594 size,EpCAM-AF594 mean,ALL-EM,CD45 size,CD45 mean,Debris,hasGreen,Hoechst-Form,EpCAM-Form,Cell-Postion,AI_Check\n";
		file.WriteString(strHEAD);
	}
	file.SeekToEnd();

	file.WriteString(strLine);
	file.Close();
}

void COpenFunc::SaveResultImage(CString filePath, CString fileName,int nIndex)
{
	int nPos = m_DAPIFileName.ReverseFind('.');
	int rightLen = m_DAPIFileName.GetLength()-nPos;
	CString strDAPIFileName = m_DAPIFileName.Left(m_DAPIFileName.GetLength()-rightLen);
	CString strFITCFileName;
	if (m_FITCFileName.GetLength()>0)
		strFITCFileName = m_FITCFileName.Left(m_FITCFileName.GetLength()-rightLen);

	CString strPath = filePath + fileName;
	if(m_finalResD.cols>1 && nIndex ==0)
	{
		CString strTemp;
		cv::imwrite(CString(strPath+"-B.tif").GetBuffer(),m_curDAPIProcess); 
		cv::imwrite(CString(strPath+"-R.tif").GetBuffer(),m_curFITCProcess);  
		cv::imwrite(CString(strPath+"-G.tif").GetBuffer(),m_curGreenProcess);  
		//cv::imwrite(CString(filePath + "Hoechst\\" + fileName +"_D.tif").GetBuffer(),m_finalSrcNumD);  
		//cv::imwrite(CString(filePath + "EpCAM\\" + fileName +"_F.tif").GetBuffer(),m_finalSrcNumF);
		if (m_finalSrcNumG.cols>1)
			cv::imwrite(CString(filePath + "CD45\\" + fileName +"_G.tif").GetBuffer(),m_finalSrcNumG);
		
	}

	if(m_curDAPIProcess.cols>1 && nIndex==1)
	{
		cv::imwrite(CString(strPath+"-1.tif").GetBuffer(),m_curDAPIProcess); 
	} 
	if(m_curFITCProcess.cols>1 && nIndex==2)
	{
		cv::imwrite(CString(strPath+"-2.tif").GetBuffer(),m_curFITCProcess);  
	}

}

void COpenFunc::SetParentHWD(HWND hwnd)
{
	m_hParent = hwnd;
}

void COpenFunc::OutputText(CString strText)
{
	return;
	if(IsWindow(m_hParent))
		PostMessage(m_hParent,WM_OUTPUT_MSG,0,(LPARAM)(strText.GetBuffer(0)));
}

bool SortbyNumASC(const CString& x, const CString& y)  
{  
    int nLeft, nRight;  
    nLeft = atoi(x.Left(2));  
    nRight = atoi(y.Left(2));  
    return nLeft<nRight;  
}  

void COpenFunc::SetCombileThresh(int nThresh)
{
	m_nCombineThresh = nThresh;
}


void COpenFunc::AddMergerCellData(Mat img,int index)
{
	int nRow = index/m_nMaxCols;
	int nCol = index%m_nMaxCols;

	int nWidth = m_nPicWidth/10 + m_nErrRange;
	int nHeight = m_nPicHeight/10 + m_nErrRange;

	MergeCells &csALL  = m_Matrix[nRow][ nCol];

	csALL.mImage = img.clone();
	csALL.strFileName = m_DAPIFileName;

	int nType = CTC_BLUE;
	for( int i = 0; i < m_ceList[nType].arrCells.size(); i++ ) 
	{
		Rect rc = boundingRect(m_ceList[nType].arrCells[i].arrCellPixels);
		
		if(rc.x<nWidth)
		{
			csALL.arrCells[csLeft].push_back(m_ceList[nType].arrCells[i]);
		}
		else if(rc.x>(m_nPicWidth-nWidth))
		{
			if (nRow>0 && rc.y<nHeight)
				continue;
			csALL.arrCells[csRight].push_back(m_ceList[nType].arrCells[i]);
		}
		else if(rc.y>(m_nPicHeight-nHeight))
		{
			csALL.arrCells[csBottom].push_back(m_ceList[nType].arrCells[i]);
		}
		else if (rc.y<nHeight)
		{
			if (nRow>0 && rc.x > (m_nPicWidth-nWidth))
				continue;
			csALL.arrCells[csTop].push_back(m_ceList[nType].arrCells[i]);
		}
		//m_ceList[nType].arrCells[i].bTempRepeatUsed = true;
	}

}

// 得到直线的tan斜率  
double GetTanOfLine( LINE line ,bool bHorizontal)  
{  
	if (bHorizontal)
	{
		double x_dis = line.pt0.x - line.pt1.x;  
		if ( x_dis == 0.0 ) return 10e9;  
		return (line.pt0.y - line.pt1.y) / x_dis;  
	}
	else
	{
		double x_dis = line.pt0.y - line.pt1.y;  
		if ( x_dis == 0.0 ) return 10e9;  
		return (line.pt0.x - line.pt1.x) / x_dis;  
	}
	return 0.0;
}  

bool SortbyLineSlope(const LINE& x, const LINE& y)  
{  
	return x.fSlope< y.fSlope;  
}  

bool IsParallelLines(const LINE& x, const LINE& y)  
{  
	#define LIMIT (1.1547 / 3)

	if ((int)x.fDist==165)
	{
		int a = 0;
	}
	if ( fabs(x.fSlope - y.fSlope) < (double)LIMIT )  
	{  
		return true;  
	}  
	return false;  
}

void COpenFunc::CompareLines(vector<LINE> &srcLines,vector<LINE> &scResultLines,bool bHorizontal)
{
	sort(srcLines.begin(),srcLines.end(),SortbyLineSlope); 

	vector<vector<LINE> > SplitResults(srcLines.size(),vector<LINE>(0,LINE()));  

	int nIdx = 0;
	SplitResults[0].push_back(srcLines[0]);
	int nMaxSize = 1;
	int nMaxSizeID = 0;
	for (int i=1;i<srcLines.size();i++)
	{
		float fDistTemp = (float)abs(SplitResults[nIdx][0].fDist -srcLines[i].fDist);
		if((float)abs(SplitResults[nIdx][0].fSlope -srcLines[i].fSlope)<0.02 && fDistTemp<20)
		{
			SplitResults[nIdx].push_back(srcLines[i]);
			if (SplitResults[nIdx].size()>nMaxSize)
			{
				nMaxSize = SplitResults[nIdx].size();
				nMaxSizeID = nIdx;
			}
		}
		else
		{
			nIdx++;
			SplitResults[nIdx].push_back(srcLines[i]);
		}

	}

	if (srcLines.size()==(nIdx+1))
	{
		for (int i=0;i<srcLines.size();i++)
		{
			scResultLines.push_back(srcLines[i]);
		}
		return;
	}

	for (int i=0;i<SplitResults[nMaxSizeID].size();i++)
	{
		scResultLines.push_back(SplitResults[nMaxSizeID][i]);
	}
}

bool SortbyNLogical(const CString& x, const CString& y)  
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

void SaveCSVFile02(CString fileName, CString strLine)
{
	TCHAR direc[MAX_PATH] = {0};
	CString strDirec;
	GetCurrentDirectory(MAX_PATH,direc);
	strDirec = direc;

	strDirec += "\\"+fileName;

	CStdioFile file;
	BOOL ret = file.Open(strDirec,CFile::modeCreate | CFile::modeNoTruncate | CFile::modeWrite);
	if(ret==0)
		return;

	int nErr = ::GetLastError();
	if(nErr==32)
	{
		AfxMessageBox("ERROR: The result csv file has already been opened!!");
		return;
	}

	file.SeekToEnd();

	file.WriteString(strLine);
	file.Close();
}


float COpenFunc::CompareCells(CeDetail cell01, CeDetail cell02)
{
	float fMeanLightRate = abs((float)cell01.nCellMeanLight / (float)cell02.nCellMeanLight - 1);
	float fSizeRate = abs((float)cell01.nCellSize / (float)cell02.nCellSize - 1);
	float fFormRate = abs(cell01.fCircularity - cell02.fCircularity)
				+abs(cell01.fRadiusRate - cell02.fRadiusRate)
				+abs(cell01.InertiaRatio - cell02.InertiaRatio);

	return fMeanLightRate + fSizeRate + fFormRate;
}



bool COpenFunc::GetLinkPoint(MergeCells &arr01, MergeCells &arr02,bool bHorizontal,vector<LINE> &scResultLines,int nType = CTC_RESULT)
{

	int nDirect01 = csRight,nDirect02 = csLeft;

	if (!bHorizontal)
	{
		nDirect01 = csBottom;
		nDirect02 = csTop;
	}
	int nLNum = arr01.arrCells[nDirect01].size();
	int nRNum = arr02.arrCells[nDirect02].size();
	
	vector<LINE> scLines;
	
	for (int idxL=0;idxL<nLNum;idxL++)
	{
		for (int idxR=0;idxR<nRNum;idxR++)
		{
			cv::Point leftTemp = arr01.arrCells[nDirect01][idxL].centerMUPT;
			cv::Point rightTemp = arr02.arrCells[nDirect02][idxR].centerMUPT;

			if (bHorizontal)
			{
				if(abs(leftTemp.y -rightTemp.y)>35)
					continue;
				if(abs(leftTemp.x - (rightTemp.x+m_nPicWidth))>(m_nPicWidth/10+m_nErrRange))
					continue;
			}
			else
			{
				if(abs(leftTemp.x -rightTemp.x)>55)
					continue;
				if(abs(leftTemp.y - (rightTemp.y + m_nPicWidth))>(m_nPicWidth/10+m_nErrRange))
					continue;
			}

			float nk=0;
			if (leftTemp.x != rightTemp.x) 
				nk=(float)(rightTemp.y-leftTemp.y)/(float)(rightTemp.x-leftTemp.x);
			LINE tempLine = LINE(leftTemp,rightTemp);
			tempLine.fSlope = GetTanOfLine(tempLine,bHorizontal);

			if (bHorizontal)
			{
				tempLine.fDist = get_distance(leftTemp,Point(rightTemp.x+m_nPicWidth,rightTemp.y));
			}
			else
			{
				tempLine.fDist = get_distance(leftTemp,Point(rightTemp.x,rightTemp.y+m_nPicWidth));
			}

			tempLine.nBeginID = idxL;
			tempLine.nEndID = idxR;
			//tempLine.nEndCTCID = arr02.arrCells[nDirect02][idxR].nIDLS[CTC_RESULT];
			tempLine.fSimilarity = CompareCells(arr01.arrCells[nDirect01][idxL],
				arr02.arrCells[nDirect02][idxR]);
			scLines.push_back(tempLine);
		}
	}

	if (scLines.size()==0)
		return false;

	vector<LINE> scRawData,scFilterLinesLeft,scFilterLinesRight;
	CompareLines(scLines, scRawData, bHorizontal);

	if (scRawData.size()>1)
	{
		FilterSameLines(scRawData,scFilterLinesLeft,true);
		FilterSameLines(scFilterLinesLeft,scFilterLinesRight,false);
		for (int i=0;i<scFilterLinesRight.size();i++)
		{
			scResultLines.push_back(scFilterLinesRight[i]);
		}
	}
	else
	{
		for (int i=0;i<scRawData.size();i++)
		{
			scResultLines.push_back(scRawData[i]);
		}
	}


	return true;
}

int COpenFunc::FilterSameLines(vector<LINE> scResultLines, vector<LINE> &scFilterLines, bool isBegin)
{
	if (isBegin)
		sort(scResultLines.begin(),scResultLines.end(),SortByLineID);
	else
		sort(scResultLines.begin(),scResultLines.end(),SortByEndLineID);
	
	std::vector<LINE>::iterator iter = scResultLines.begin();
	LINE tempLine;
	for (iter; iter != scResultLines.end(); iter++)
	{	
		int nNum = 0;
		if (isBegin)
		{
			g_nCellID = iter->nBeginID;
			nNum = count_if(iter,scResultLines.end(),isSamePoint);
		}
		else
		{
			g_nCellID = iter->nEndID;
			nNum = count_if(iter,scResultLines.end(),isSameEndPoint);
			
		}

		tempLine = *iter;
		for (int i=0;i<nNum-1;i++)
		{
			if (tempLine.fSimilarity>(iter+1)->fSimilarity)
			{
				tempLine = *(iter+1);
			}
			iter++;
		}
		scFilterLines.push_back(tempLine);
	}

	return 1;
}


Mat COpenFunc::BuildCanvas()
{
	int nMaxRows = m_nMaxRows;
	int nMaxCols = m_nMaxCols;
	int nMargin = 0;
	int nImgWidth = m_nPicWidth;
	int nImgHeight = m_nPicHeight;
	Mat dstMergeMat(nMaxRows*nImgHeight+nMargin*2,nMaxCols*nImgWidth+nMargin*2,CV_8UC3,Scalar(255,255,255));

	for (int i=0;i<nMaxRows;i++)
	{
		for (int nCol=0;nCol<nMaxCols;nCol++)
		{
			Mat MatNew = m_Matrix[i][nCol].mImage;
			putText(MatNew, m_Matrix[i][nCol].strFileName.GetBuffer() , Point(300,300), CV_FONT_HERSHEY_SIMPLEX ,3, cvScalar(0, 255, 255),2);
			m_Matrix[i][nCol].strFileName.ReleaseBuffer();
			Mat ROIMat;
			int nX = nCol*nImgWidth+nMargin;
			int nY = (i)*nImgHeight+nMargin;
			if (1)
			{
				ROIMat = dstMergeMat(Rect(nX,nY,nImgWidth,nImgHeight));
				MatNew.copyTo(ROIMat);
			}
		}
	}
	return dstMergeMat;
}

void COpenFunc::GenerateCellDetatilForPDF(CString strPath)
{
	int nWidth = 580;
	int nHeight = 650;
	
	Mat scaleimage = Mat(Size(500,200),CV_32S);
	resize(m_dstMergeMat, scaleimage, Size(500,200));

}

bool COpenFunc::CheckIfRepeat(int nPos/*0...*/,int nCtcIdx)
{
	int nMaxRows = m_nMaxRows, nMaxCols = m_nMaxCols;
	if (m_Matrix.size()==0)
		return false;

	int nRow = nPos/m_nMaxCols;
	int nCol = nPos%m_nMaxCols;

	MergeCells csALL  = m_Matrix[nRow][nCol];
	for (int i=0;i<4;i++)
	{
		for (int cidx = 0; cidx<csALL.arrCells[i].size();cidx++)
		{
			if (csALL.arrCells[i][cidx].nIDLS[CTC_RESULT]==nCtcIdx)
			{
				if (csALL.arrCells[i][cidx].nRepeatStatus == CELL_REPEATED)
					return true;
				else
					return false;
			}
		}
	}
	return false;
}

int COpenFunc::CeCountRepeat(CeDetail cdtemp)
{
	if(cdtemp.nSuspicionType>0)
		m_nRepeatDebrisCount++;
	else
	{
		if(cdtemp.nIDLS[CTC_GREEN]>=0)
		{
			if(cdtemp.nIDLS[CTC_RED]>=0)
				m_nRepeatCtcBRGCount++;
			else
				m_nRepeatCtcBGCount++;
		}
		else
		{
			if(cdtemp.nIDLS[CTC_RED]>=0)
				m_nRepeatCtcBRCount++;
			else
				m_nRepeatCtcBOnlyCount++;
		}
	}
	return 0;
}

int COpenFunc::AnalyzeMergedPictures(CString strPath="",int nType=CTC_RESULT)
{
	int nMaxRows = m_nMaxRows, nMaxCols = m_nMaxCols;
	int nMargin = 0;
	if (m_Matrix.size()==0)
		return false;
	m_dstMergeMat = (BuildCanvas()).clone();

	m_nRepeatCount = 0;
	m_nRepeatDebrisCount =  0;
	m_nRepeatCtcBRGCount =  0;
	m_nRepeatCtcBRCount =  0;
	m_nRepeatCtcBGCount = 0;
	m_nRepeatCtcBOnlyCount = 0;

	for (int nRows=0;nRows<nMaxRows;nRows++)
	{
		for (int nCos=0;nCos<nMaxCols;nCos++)
		{
			vector<LINE> scResultLinesH,scResultLinesV;
			if (nCos<nMaxCols-1)
				GetLinkPoint(m_Matrix[nRows][nCos],m_Matrix[nRows][nCos+1],true,scResultLinesH);
			if (nRows<nMaxRows-1)
				GetLinkPoint(m_Matrix[nRows][nCos],m_Matrix[nRows+1][nCos],false,scResultLinesV);
			
			for(int i=0;i<scResultLinesH.size();i++)
			{
				Point pt0 = scResultLinesH[i].pt0;
				Point pt1 = scResultLinesH[i].pt1;
				pt0.x += nCos*m_nPicWidth;
				pt1.x += (nCos*m_nPicWidth+m_nPicWidth);
				pt0.y += nRows*m_nPicHeight;
				pt1.y += nRows*m_nPicHeight;
				pt0.x += nMargin; pt0.y += nMargin;
				pt1.x += nMargin; pt1.y += nMargin;
				
				CString strData;
				//strData.Format("%.02f, %d",scResultLinesH[i].fSlope,(int)scResultLinesH[i].fDist);
				int nCTCBeginID = m_Matrix[nRows][nCos].arrCells[csRight][scResultLinesH[i].nBeginID].nIDLS[CTC_RESULT];
				int nCTCEndID = m_Matrix[nRows][nCos+1].arrCells[csLeft][scResultLinesH[i].nEndID].nIDLS[CTC_RESULT];
				/*
				if (m_Matrix[nRows][nCos+1].arrCells[csLeft][scResultLinesH[i].nEndID].nRepeatStatus > 0
					||m_Matrix[nRows][nCos].arrCells[csRight][scResultLinesH[i].nBeginID].nRepeatStatus >0)
				{
					line( m_dstMergeMat, pt0, pt1,CV_RGB(100,100,0),1,4); 
					continue;
				}*/
				line( m_dstMergeMat, pt0, pt1,CV_RGB(0,255,0),1,4); 
				m_Matrix[nRows][nCos+1].arrCells[csLeft][scResultLinesH[i].nEndID].nRepeatStatus = CELL_REPEATED;
				m_Matrix[nRows][nCos].arrCells[csRight][scResultLinesH[i].nBeginID].nRepeatStatus = CELL_REPEAT_BEGIN;

				strData.Format("%d, %d",nCTCBeginID,nCTCEndID);
				putText(m_dstMergeMat, strData.GetBuffer() , Point(pt0.x,pt0.y-20), CV_FONT_HERSHEY_PLAIN ,1, cvScalar(50, 50, 255, 0),1);  
				strData.ReleaseBuffer();

				CString strLog;
				strLog.Format("[AnalyzeMergedPictures H[ %s, %d, %s, %d",
					m_Matrix[nRows][nCos].strFileName,nCTCBeginID, m_Matrix[nRows][nCos+1].strFileName,nCTCEndID);
				SaveLogFile(strLog);

				CeCountRepeat(m_Matrix[nRows][nCos+1].arrCells[csLeft][scResultLinesH[i].nEndID]);
					
			}

			for(int i=0;i<scResultLinesV.size();i++)
			{
				if (nRows==m_nSlotSplitNum)
					break;
				Point pt0 = scResultLinesV[i].pt0;
				Point pt1 = scResultLinesV[i].pt1;
				pt0.x += nCos*m_nPicWidth;
				pt1.x += nCos*m_nPicWidth;
				pt0.y += nRows*m_nPicHeight;
				pt1.y += nRows*m_nPicHeight+m_nPicHeight;
				pt0.x += nMargin; pt0.y += nMargin;
				pt1.x += nMargin; pt1.y += nMargin;
				CString strData;
				//strData.Format("%.02f, %d",scResultLinesV[i].fSlope,(int)scResultLinesV[i].fDist);	
				int nCTCBeginID = m_Matrix[nRows][nCos].arrCells[csBottom][scResultLinesV[i].nBeginID].nIDLS[CTC_RESULT];
				int nCTCEndID = m_Matrix[nRows+1][nCos].arrCells[csTop][scResultLinesV[i].nEndID].nIDLS[CTC_RESULT];
				/*
				if (m_Matrix[nRows][nCos].arrCells[csBottom][scResultLinesV[i].nBeginID].nRepeatStatus > 0
					||m_Matrix[nRows+1][nCos].arrCells[csTop][scResultLinesV[i].nEndID].nRepeatStatus >0)
				{
					line( m_dstMergeMat, pt0, pt1,CV_RGB(100,100,0),1,4); 
					continue;
				}
				*/
				line( m_dstMergeMat, pt0, pt1,CV_RGB(0,255,0),1,4); 
				m_Matrix[nRows][nCos].arrCells[csBottom][scResultLinesV[i].nBeginID].nRepeatStatus = CELL_REPEAT_BEGIN;
				m_Matrix[nRows+1][nCos].arrCells[csTop][scResultLinesV[i].nEndID].nRepeatStatus = CELL_REPEATED;
				strData.Format("%d, %d",nCTCBeginID,nCTCEndID);
				putText(m_dstMergeMat, strData.GetBuffer() , Point(pt0.x+10,pt0.y-20), CV_FONT_HERSHEY_PLAIN ,1, cvScalar(50, 50, 255, 0),1);  
				strData.ReleaseBuffer();

				CString strLog;
				strLog.Format("[AnalyzeMergedPictures V[ %s, %d, %s, %d",
					m_Matrix[nRows][nCos].strFileName,nCTCBeginID, m_Matrix[nRows+1][nCos].strFileName,nCTCEndID);
				SaveLogFile(strLog);

				CeCountRepeat(m_Matrix[nRows+1][nCos].arrCells[csTop][scResultLinesV[i].nEndID]);
			}
			
			m_nRepeatCount += scResultLinesV.size();
			m_nRepeatCount += scResultLinesH.size();
			scResultLinesV.clear();
			scResultLinesH.clear();
		}
	}
	if (strPath.GetLength()>0)
	{
		CString strTemp = strPath;//+ "\\result.tiff";
		imwrite(strTemp.GetBuffer(),m_dstMergeMat);
		strTemp.ReleaseBuffer();
		m_dstMergeMat.release();
	}


	return m_nRepeatCtcBRCount;//m_nRepeatCount;

}

int COpenFunc::GetRepeatTypeCount(int &nRepeatDebris,int &nRepeatCtcBRG,int &nRepeatCtc,int &nRepeatCtcBG,int nRepeatCtcBOnly)
{
	nRepeatDebris = m_nRepeatDebrisCount;
	nRepeatCtcBRG = m_nRepeatCtcBRGCount;
	nRepeatCtc = m_nRepeatCtcBRCount;
	nRepeatCtcBG = m_nRepeatCtcBGCount;
	nRepeatCtcBOnly = m_nRepeatCtcBOnlyCount;
	return m_nRepeatCount;
}

int COpenFunc::DrawCompLines(int index)
{
	int nMaxRows = m_nMaxRows;
	int nMaxCols = m_nMaxCols;
	int nMW = m_nPicWidth/10;
	int nMH = m_nPicHeight/10;

	int nD[4] = {1,1,1,1};

	//cvtColor(m_finalResD,m_finalResD,CV_BGR2GRAY);
	
	if (index<nMaxCols) //row 1
	{
		//Rect rect;
		//floodFill(m_finalResD, Point(20,20), Scalar(255, 0, 0), &rect, Scalar(5, 5, 5), Scalar(50, 50, 50),4 | CV_FLOODFILL_FIXED_RANGE);
		//threshold(m_finalResD,m_finalResD,0,255, THRESH_OTSU);  
		nD[1] = 0;
	}
	if (index%(nMaxCols)==0) //col 1
	{
		//Rect rect;
		//floodFill(m_finalResD, Point(20,20), Scalar(255, 0, 0), &rect, Scalar(5, 5, 5), Scalar(50, 50, 50),4 | CV_FLOODFILL_FIXED_RANGE);
		//threshold(m_finalResD,m_finalResD,0,255, THRESH_OTSU);  
		nD[0] = 0;
	}
	if ((index+1)%nMaxCols==0 && index!=0) //right 1
	{
		//Rect rect;
		//floodFill(m_finalResD, Point(1580,20), Scalar(255, 0, 0), &rect, Scalar(5, 5, 5), Scalar(50, 50, 50),4 | CV_FLOODFILL_FIXED_RANGE);
		//threshold(m_finalResD,m_finalResD,0,255, THRESH_OTSU);  
		nD[2] = 0;
	}
	if (index>nMaxCols*3-1) //bottom 1
	{
		//Rect rect;
		//floodFill(m_finalResD, Point(20,1580), Scalar(255, 0, 0), &rect, Scalar(5, 5, 5), Scalar(50, 50, 50),4 | CV_FLOODFILL_FIXED_RANGE);
		//threshold(m_finalResD,m_finalResD,0,255, THRESH_OTSU);  
		nD[3] = 0;
	}
	//cvtColor(m_finalResD,m_finalResD,CV_GRAY2RGB);
	if (nD[0]==1)//left
	{
		line( m_finalResD, Point (nMW,0), Point (nMW,m_nPicHeight),CV_RGB(100,255,0),1); 
		line( m_finalResF, Point (nMW,0), Point (nMW,m_nPicHeight),CV_RGB(100,255,0),1); 
		line( m_finalResD, Point (0,0), Point (0,m_nPicHeight),CV_RGB(255,255,255),1); 
		line( m_finalResF, Point (0,0), Point (0,m_nPicHeight),CV_RGB(255,255,255),1); 
	}

	if (nD[1]==1)//top
	{
		//GaussianBlur(floodresult,floodresult,Size(3,3),1);

		line( m_finalResD, Point (0,nMH), Point (m_nPicWidth,nMH),CV_RGB(100,255,0),1); 
		line( m_finalResF, Point (0,nMH), Point (m_nPicWidth,nMH),CV_RGB(100,255,0),1); 
		line( m_finalResD, Point (0,0), Point (m_nPicWidth,0),CV_RGB(255,255,255),1); 
		line( m_finalResF, Point (0,0), Point (m_nPicWidth,0),CV_RGB(255,255,255),1); 
	}

	if (nD[2]==1)//right
	{
		line( m_finalResD, Point (m_nPicWidth-nMW,0), Point (m_nPicWidth-nMW,m_nPicHeight),CV_RGB(100,255,0),1); 
		line( m_finalResF, Point (m_nPicWidth-nMW,0), Point (m_nPicWidth-nMW,m_nPicHeight),CV_RGB(100,255,0),1); 
		line( m_finalResD, Point (m_nPicWidth,0), Point (m_nPicWidth,m_nPicHeight),CV_RGB(255,255,255),1); 
		line( m_finalResF, Point (m_nPicWidth,0), Point (m_nPicWidth,m_nPicHeight),CV_RGB(255,255,255),1); 
	}

	if (nD[3]==1)//bottom
	{
		line( m_finalResD, Point (0,m_nPicHeight-nMH), Point (m_nPicWidth,m_nPicHeight-nMH),CV_RGB(100,255,0),1); 
		line( m_finalResF, Point (0,m_nPicHeight-nMH), Point (m_nPicWidth,m_nPicHeight-nMH),CV_RGB(100,255,0),1); 
		line( m_finalResD, Point (0,m_nPicWidth), Point (m_nPicWidth,m_nPicHeight),CV_RGB(255,255,255),1); 
		line( m_finalResF, Point (0,m_nPicWidth), Point (m_nPicWidth,m_nPicHeight),CV_RGB(255,255,255),1); 
	}
	
	
	return 0;
}

#ifdef UseAI
AI_ROI_IMG getAIQueData()
{
	EnterCriticalSection(&g_cg);
	if (g_AIDetectQueue.empty())
	{
		LeaveCriticalSection(&g_cg);
		return AI_ROI_IMG();
	}
	AI_ROI_IMG buffer = g_AIDetectQueue.front();
	g_AIDetectQueue.pop();
	if (g_AIDetectQueue.empty())
	{
		//CString strLog;
		//strLog.Format("CTC_AIDetect Time used: %f",( double )( clock() - startTime ) / CLOCKS_PER_SEC);
		//SaveLogFile(strLog);
	}

	LeaveCriticalSection(&g_cg);
	return buffer;
}

void setAIQueData(int nPic,int nCTCIdx,Mat roiImg)
{
	EnterCriticalSection(&g_cg);

	AI_ROI_IMG csTemp;
	csTemp.nPicIdx = nPic;
	csTemp.nCTCIdx = nCTCIdx;
	csTemp.nRoiImage = roiImg.clone();
	g_AIDetectQueue.push(csTemp);
	LeaveCriticalSection(&g_cg);
}

void setAISubThreadResult(int nPic,int nCTCIdx,int nAIResult,LPVOID param)
{
	EnterCriticalSection(&g_cs);
	COpenFunc *pOF = (COpenFunc*) param;
	g_nCurAIFinished++;
	if (pOF->m_AICallBack!=NULL)
	{
		pOF->m_AICallBack(nPic,nCTCIdx,nAIResult);
	}
	else
	{
		pOF->m_ceList[CTC_RESULT].arrCells[nCTCIdx].nAI_Check = nAIResult;
		int nBlueIdx = pOF->m_ceList[CTC_RESULT].arrCells[nCTCIdx].nIDLS[CTC_BLUE];
		pOF->m_ceList[CTC_BLUE].arrCells[nBlueIdx].nAI_Check = nAIResult;
	}

	
	g_nCurAISum--;
	if (g_nCurAISum==0)
	{
		SaveLogFile("setCurAIFinished handle");
		SetEvent(g_hAIFinished);
	}
	LeaveCriticalSection(&g_cs);
}

DWORD WINAPI AIFunc(LPVOID param)
{
	//int *nret = (int *)param;
	COpenFunc *pOF = (COpenFunc*) param;
	AI_ROI_IMG scData;
	while (true)
	{
		WaitForSingleObject( g_hFullBufferSemaphore, INFINITE);
		if(!g_AIDetectQueue.empty())
		{
			scData = getAIQueData();

			int nRet = pOF->CTC_AIDetect(scData.nRoiImage,scData.nPicIdx,scData.nCTCIdx);
			//Sleep(500);
			//CString strtemp;
			//strtemp.Format("%d\r",g_AIDetectQueue.size());
			//pOF->OutputText(strtemp);
			//EnterCriticalSection(&g_cs);
			setAISubThreadResult(scData.nPicIdx,scData.nCTCIdx,nRet,param);
			
			//LeaveCriticalSection(&g_cs);
			ReleaseSemaphore(g_hFullBufferSemaphore, 1, NULL);
		}
		else
		{
			
			continue;
		}

	}

	return 0;
}
#endif

int COpenFunc::CTC_AI_Init()
{
#ifdef UseAI
	if (!g_AIDetectQueue.empty())
	{
		for (int i=0;i<g_AIDetectQueue.size();i++)
			g_AIDetectQueue.pop();
	}

	if (m_bisAIInited)
		return 1;

	m_AICallBack = NULL;
	m_bEnableAI = false;
	CString strEnableAI,strConfigPath,strServerPath;
	char tempdll[MAX_PATH] = {0}; 
	TCHAR direc[MAX_PATH] = {0};
	GetModuleFileName(GetModuleHandle("CTC_Cell.dll"),tempdll,MAX_PATH);
	CString dllfullPath = tempdll;
	if (dllfullPath.Right(3).CompareNoCase("dll")==0)
	{
		int n=dllfullPath.ReverseFind('\\');
		strServerPath = dllfullPath.Left(n);
		n=strServerPath.ReverseFind('\\');
		strConfigPath = strServerPath.Left(n);
	}
	else
	{
		GetCurrentDirectory(MAX_PATH,direc);
		strConfigPath = direc;
		strServerPath = direc;
		strServerPath.Append("\\AI_Check");
	}
	SaveLogFile(strConfigPath);
	SaveLogFile(strServerPath);
	strConfigPath.Append("\\CTC_config.cfg");
	GetPrivateProfileString("AI_Settings","EnableAI","false",strEnableAI.GetBufferSetLength(15),15,strConfigPath);
	if (strEnableAI.CompareNoCase("true")==0)
		m_bEnableAI = true;
	strEnableAI.ReleaseBuffer();

	BOOL bIsFind = FALSE;

	if (m_bEnableAI==true)
	{
		EnumWindows(EnumWindowsProcD, (LPARAM)&bIsFind);
		if (!bIsFind) 
		{
			//TCHAR direc[MAX_PATH] = {0};
			//GetCurrentDirectory(MAX_PATH,direc);
			CString strAIDirec = "\"" ;
			strAIDirec.Append(strServerPath);
			//strAIDirec.Append("\\AI_Check\\smtaoi_server.exe\"");
			strAIDirec.Append("\\smtaoi_server.exe\"");
			CString strcmd = "cmd /k ";
			strcmd.Append(strAIDirec);
			WinExec(strcmd,SW_MINIMIZE); 
			Sleep(8000);
		}

		SaveLogFile("CTC_AI_Init");

		Py_Initialize();
		if ( !Py_IsInitialized() )
		{
			return -1;
		}
		PyEval_InitThreads() ;
		PyEval_ReleaseThread(PyThreadState_Get());

		if (g_hFullBufferSemaphore!=NULL)
		{
			CloseHandle(g_hFullBufferSemaphore);
			g_hFullBufferSemaphore = NULL;
		}
		//m_nThreadMax = 16;
		g_hFullBufferSemaphore = CreateSemaphore( NULL, 0, m_nThreadMax, NULL);
		g_hAIFinished = CreateEvent(NULL, TRUE, TRUE, NULL);
		for (int i = 0; i < m_nThreadMax; i++)
			m_cThreads[i] = CreateThread( NULL, 0, AIFunc, (LPVOID)this, NULL, NULL);
		//Mat AI_ROI = imread("test201905281713_39_37_272_757_13_13_0_0_0.png");
		//int nAIRet = CTC_AIDetect(AI_ROI);
		m_bisAIInited = true;
	}
	else
	{
		return 0;
	}

#endif
	return 1;
}

int COpenFunc::CTC_AI_Release()
{
#ifdef UseAI
	if (m_bEnableAI==false)
		return 0;

	if (m_bisAIInited==false)
		return 0;
	SaveLogFile("CTC_AI_Release");
	PyGILState_Ensure();
	CloseHandle(g_hFullBufferSemaphore);
	g_hFullBufferSemaphore = NULL;
	CloseHandle(g_hAIFinished);
	g_hAIFinished = NULL;
	m_bisAIInited = false;
	Py_Finalize();

#endif
	return 1;
}

int COpenFunc::CTC_AIDetect(Mat roiSrc,int nPic,int nCellID)
{
#ifdef UseAI
	if (m_bEnableAI==false)
		return 0;
	//SaveLogFile("CTC_AIDetect");
	//clock_t startTime = clock() ;
	PyGILState_STATE state;
	state = PyGILState_Ensure();
	
	import_array();
	PyRun_SimpleString("import sys");
	PyRun_SimpleString("sys.path.append('./')");
	PyRun_SimpleString("sys.path.append('./AI_Check')");

	PyObject *pName,*pModule,*pDict,*pFunc,*pArgs;
	pModule = nullptr;
	pFunc = nullptr;
	pArgs = nullptr;
	//SaveLogFile("PyImport_ImportModule");
	pModule =PyImport_ImportModule("smtaoi_client");

	//cv::Mat img =cv::imread(".\\AI_Check\\pic\\f.png", CV_LOAD_IMAGE_COLOR);
	cv::Mat img = roiSrc;
	int m, n;
	n = img.cols *3;
	m = img.rows;
	unsigned char *data = (unsigned char*)malloc(sizeof(unsigned char) * m * n);
	int p = 0;
	for (int i = 0; i < m;i++){
		for (int j = 0; j < n; j++){
			data[p]= img.at<unsigned char>(i, j);
			p++;
		}
	}
	npy_intp Dims[2]= { m, n }; //给定维度信息
	//const char *r = "0_0";
	CString strTemp;
	strTemp.Format("%d_%d",nPic,nCellID);

	PyObject *PyArray = PyArray_SimpleNewFromData(2, Dims, NPY_UBYTE, data);
	//PyObject *PynArray = PyArray_SimpleNewFromData(1,&m,npy_intp,(void *)nArray);
	PyObject *ArgArray = PyTuple_New(2);
	PyTuple_SetItem(ArgArray,0, PyArray);
	PyTuple_SetItem(ArgArray, 1, Py_BuildValue("s", strTemp.GetBuffer(0)));
	pDict = nullptr;
	//SaveLogFile("PyModule_GetDict");
	pDict = PyModule_GetDict(pModule);
	PyObject *pFuncRun = PyDict_GetItemString(pDict, "run");

	PyObject *pReturn = PyObject_CallObject(pFuncRun, ArgArray);
	//SaveLogFile("PyObject_CallObject end");
	int result = 0;
	PyArg_Parse(pReturn,"i", &result);

	PyGILState_Release(state);
	strTemp.ReleaseBuffer();
	//char strLog[MAX_PATH] = {0};
	//sprintf(strLog,"CTC_AIDetect Time used: %f",( double )( clock() - startTime ) / CLOCKS_PER_SEC);
	//SaveLogFile(strLog);

	return result;
#endif
	return 0;
}

void COpenFunc::CTC_AI_ReleaseSemaphore()
{
	if (m_bEnableAI==true && g_AIDetectQueue.size()>0)
	{
		SaveLogFile("ReleaseSemaphore");
		int nRls = m_nThreadMax > g_AIDetectQueue.size() ? g_AIDetectQueue.size() : m_nThreadMax;
		g_nCurAISum = g_AIDetectQueue.size();
		ReleaseSemaphore(g_hFullBufferSemaphore, nRls, NULL);
		DWORD dwRet = WaitForSingleObject(g_hAIFinished,INFINITE);
		if (dwRet == WAIT_OBJECT_0)
		{
			SaveLogFile("AI thread Finished");
		}
		if (dwRet == WAIT_TIMEOUT)
		{
			SaveLogFile("AI thread timeout");
		}
		if (dwRet == WAIT_ABANDONED)
		{
			SaveLogFile("AI thread Abandoned");
		}
	}
}

int COpenFunc::CreatePDF(CString fileName, int Num, std::vector<CeDetail> cdetail[],int nRestCount)
{
	#ifdef GeneratePDF
    try {
	if(cdetail[0].size()==0) 
		return 2;
	if(cdetail[0].size()!=cdetail[1].size())
		return 2;
	/* This is where the data files are. Adjust as necessary. */
	const wstring searchpath = L"Data";
	//const wstring imagefile = L"1.jpg";

	int font, image, tf=-1, tbl=-1;
	int rowmax=Num+nRestCount+2+1, colmax=2;
	PDFlib p;
	double llx= 20, lly=20, urx=550, ury=800;
	std::wstringstream stemp;
	stemp<<m_DAPIFileName.GetBuffer();
	std::wstring headertext = stemp.str();

	wstring result;
	wostringstream optlist;

	/* Dummy text for filling a cell with multi-line Textflow */


	//  This means we must check return values of load_font() etc.
	p.set_parameter(L"errorpolicy", L"return");
	p.set_parameter(L"SearchPath", searchpath);
	p.set_parameter(L"escapesequence", L"true");

	stemp.str(L"");
	stemp<<L"ProcessImage/cellreport-"<<m_DAPIFileName.GetBuffer()<<".pdf";
	std::wstring pdffile = stemp.str();

	if (p.begin_document(pdffile, L"") == -1) {
	    wcerr << L"Error: " << p.get_errmsg() << endl;
            return 2;
	}
	p.set_info(L"Creator", L"Duan.Zhi-Xing");
	p.set_info(L"Title", L"Cell Report");

	/* -------------------- Add table cells -------------------- */

	/* ---------- Row 1: table header (spans all columns) */
	font = p.load_font(L"Times-Bold", L"winansi", L"");
	if (font == -1) {
	    wcerr << L"Error: " << p.get_errmsg() << endl;
            return(2);
	}

    optlist.str(L"");
    optlist << L"fittextline={position=center font=" << font
                << L" fontsize=14} colspan= " << colmax;

	int row = 1;
	int col = 1;
	tbl = p.add_table_cell(tbl, col, row, headertext, optlist.str());

	
	/* ---------- Row 2: various kinds of content */
	for(row=2;row<2+Num;row++)
	{
		col=1;
		//for(int col=1;col<3;col++)
		{
			std::wstringstream sstf;
			sstf<<"CellID: "<<cdetail[CTC_BLUE][row-2].nIDLS[CTC_RESULT]
				<<"\r\nDAPI Size: "<<cdetail[CTC_BLUE][row-2].nCellSize
				<<"\r\nDAPI MeanLight: "<<cdetail[CTC_BLUE][row-2].nCellMeanLight
				<<"\r\nFITC Size: "<<cdetail[CTC_RED][cdetail[CTC_BLUE][row-2].nIDLS[CTC_RESULT]-1].nCellSize
				<<"\r\nFITC MeanLight: "<<cdetail[CTC_RED][cdetail[CTC_BLUE][row-2].nIDLS[CTC_RESULT]-1].nCellMeanLight;
			wstring tf_text = sstf.str();

			tf = p.add_textflow(tf, tf_text,
						L"charref fontname=Times-Roman encoding=winansi fontsize=10");
			if (tf == -1) {
				wcerr << L"Error: " << p.get_errmsg() << endl; return(2);
			}
			
			optlist.str(L"");
			if (cdetail[CTC_BLUE][row-2].nSuspicionType>0)
			{
				optlist << L"marginleft=2 marginright=2 margintop=2 marginbottom=2  colwidth=100 matchbox={fillcolor={rgb 0.9 0.9 0}} "
					L"textflow=" << tf;
			}
			else
			{
				optlist << L"marginleft=2 marginright=2 margintop=2 marginbottom=2  colwidth=100 matchbox={fillcolor={rgb 0.9 0.8 0.9}} "
					L"textflow=" << tf;
			}


			tbl = p.add_table_cell(tbl, col, row, L"", optlist.str());
			if (tbl == -1) {
				wcerr << L"Error: " << p.get_errmsg() << endl;
					return 2;
			}
			tf = -1;
			
			/* -----  image */
			col++;
			std::wstringstream ss;
			ss<<"Y_"<<cdetail[CTC_BLUE][row-2].nIDLS[CTC_RESULT]<<L".tiff";
			std::wstring imagefile = ss.str();

			image = p.load_image(L"auto", imagefile, L"");
			if (image == -1) {
				wcerr << L"Couldn't load image: " << p.get_errmsg() << endl;
					return 2;
			}

			optlist.str(L"");
			optlist << L"image=" << image << L" rowheight=90 colwidth=390 rowspan=1 margin=4 ";//fitimage={scale=0.5}orientate=west


			tbl = p.add_table_cell(tbl, col, row, L"", optlist.str());
			if (tbl == -1) {
				wcerr << L"Error: " << p.get_errmsg() << endl;
					return 2;
			}
			
		}
	}

	/* ---------- Place the table on one or more pages ---------- */

	/*
	 * Loop until all of the table is placed; create new pages
	 * as long as more table instances need to be placed.
	 */
	do {
	    p.begin_page_ext(0, 0, L"width=a4.width height=a4.height");

	    /* Shade every other row; draw lines for all table cells.
	     * Add "showcells showborder" to visualize cell borders 
	     */

	    /* Place the table instance */
	    result = p.fit_table(tbl, llx, lly, urx, ury, 
                        L"fill={{area=rowodd fillcolor={gray 0.9}}} "// header=1
                        L"stroke={{line=other}}");
	    if (result == L"_error") {
		wcerr << L"Couldn't place table: " << p.get_errmsg() << endl;
                return 2;
	    }

	    p.end_page_ext(L"");

	} while (result == L"_boxfull");

	/* Check the result; "_stop" means all is ok. */
	if (result != L"_stop") {
	    if (result == L"_error") {
		wcerr << L"Error when placing table: " << p.get_errmsg()
                        << endl;
                return 2;
	    }
            else {
		/* Any other return value is a user exit caused by
		 * the "return" option; this requires dedicated code to
		 * deal with.
		 */
		wcerr << L"User return found in Textflow" << endl;
                return 2;
	    }
	}
	/* This will also delete Textflow handles used in the table */
	p.delete_table(tbl, L"");

	p.end_document(L"");
    }
    catch (PDFlib::Exception &ex) {
	wcerr << L"PDFlib exception occurred:" << endl
              << L"[" << ex.get_errnum() << L"] " << ex.get_apiname()
	      << L": " << ex.get_errmsg() << endl;
	return 2;
    }
#endif
    return 0;
}


void string_replace( std::string &strBig, const std::string &strsrc, const std::string &strdst)
{
    std::string::size_type pos = 0;
    std::string::size_type srclen = strsrc.size();
    std::string::size_type dstlen = strdst.size();

    while( (pos=strBig.find(strsrc, pos)) != std::string::npos )
    {
        strBig.replace( pos, srclen, strdst );
        pos += dstlen;
    }
}

std::string GetPathOrURLShortName(std::string strFullName)
{
    if (strFullName.empty())
    {
        return "";
    }

    string_replace(strFullName, "/", "\\");

    std::string::size_type iPos = strFullName.find_last_of('\\') + 1;

    return strFullName.substr(iPos, strFullName.length() - iPos);
}

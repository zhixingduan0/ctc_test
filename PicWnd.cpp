#include "stdafx.h"
#include "PicWnd.h"
#include "CvvImage.h"

CRect g_xyrc(5,5,100,30);
CPicWnd::CPicWnd(void)
{
	m_PicMoveFlag = FALSE;
	m_ROIX = 0;
	m_ROIY = 0;
	m_Scale = 1;
	m_bMouseTrack = true;
}


CPicWnd::~CPicWnd(void)
{
}
BEGIN_MESSAGE_MAP(CPicWnd, CWnd)
	ON_WM_MOUSEMOVE()
	ON_WM_MOUSEWHEEL()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_PAINT()
	ON_WM_SIZE()
	ON_WM_MOUSELEAVE()
END_MESSAGE_MAP()

CPoint CPicWnd::getxy(CPoint mousePT)
{
	CRect rect = m_PicRect;
	CPoint tempPT;
	//
	if (mousePT.x <= 0) {
		tempPT.x = 0;
	}
	if (mousePT.y <= 0) {
		tempPT.y = 0;
	}
	
	if (rect.Width()/ m_Scale > m_CurImg.cols) {
		//如果图片比控件小
		tempPT.x = 0;
		for (int i = 0; i <= 100; i++) {
			m_Scale += i * 0.02;
			if (rect.Width()/ m_Scale <= m_CurImg.cols) {
				break;
			}
		}
	} 

	tempPT.x = mousePT.x/m_Scale + m_ROIX;
	tempPT.y = mousePT.y/m_Scale + m_ROIY;

	return tempPT;
}

void CPicWnd::OnMouseMove(UINT nFlags, CPoint point)
{
	// TODO: Add your message handler code here and/or call default
	if (m_bMouseTrack)
	{
		TRACE("OnMouseMove\n");
		m_bMouseTrack = false;
		TRACKMOUSEEVENT tme;
		tme.cbSize = sizeof(TRACKMOUSEEVENT);
		tme.dwFlags = TME_HOVER | TME_LEAVE;
		//tme.dwHoverTime = HOVER_DEFAULT;
		tme.dwHoverTime = 1;
		tme.hwndTrack = m_hWnd;
		_TrackMouseEvent(&tme);
	}

	if (m_PicMoveFlag) {
		m_LButtonDownPoint = m_LButtonUpPoint;
		//tmp = m_LButtonUpPoint;
		m_LButtonUpPoint = point;
		int cx, cy;

		cx = m_LButtonDownPoint.x - m_LButtonUpPoint.x;
		cy = m_LButtonDownPoint.y - m_LButtonUpPoint.y;

		if (m_ROIX + cx > m_CurImg.cols) {
			m_ROIX = m_CurImg.cols - cx;
		}
		else if (m_ROIX + cx < 0) {
			m_ROIX = 0;
		}
		else {
			m_ROIX += cx;

		}

		if (m_ROIY + cy > m_CurImg.rows) {
			m_ROIY = m_CurImg.rows - cy;
		}
		else if (m_ROIY + cy < 0) {
			m_ROIY = 0;
		}
		else {
			m_ROIY += cy;
		}

		Invalidate(false);
	}
	else
	{
		m_movePoint = point;
		InvalidateRect(g_xyrc,TRUE);
	}

	CWnd::OnMouseMove(nFlags, point);
}


BOOL CPicWnd::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
	// TODO: Add your message handler code here and/or call default
	/*
	m_Scale = m_Scale + 0.03*zDelta / 120;
	//放大倍数是0.02-2
	if (m_Scale <= 1 / 50)
		m_Scale = 0.02;
	if (m_Scale >= 150 / 50)
		m_Scale = 3;

	Invalidate(false);
	UpdateData(false);
	*/
	return CWnd::OnMouseWheel(nFlags, zDelta, pt);
}

void CPicWnd::OnLButtonDown(UINT nFlags, CPoint point)
{
	// TODO: Add your message handler code here and/or call default
	this->SetFocus();
	m_PicMoveFlag = TRUE;
	m_LButtonDownPoint = point;
	m_LButtonUpPoint = point;

	CWnd::OnLButtonDown(nFlags, point);
}

void CPicWnd::OnLButtonUp(UINT nFlags, CPoint point)
{
	// TODO: Add your message handler code here and/or call default
	if (!m_PicMoveFlag) {
		CWnd::OnLButtonUp(nFlags, point);
		return;
	}
	m_PicMoveFlag = FALSE;
	m_LButtonUpPoint = point;
	int cx, cy;

	cx =  m_LButtonDownPoint.x - m_LButtonUpPoint.x;
	cy =  m_LButtonDownPoint.y - m_LButtonUpPoint.y;

	if (m_ROIX + cx > m_CurImg.cols) {
		m_ROIX = m_CurImg.cols - cx;
	}
	else if (m_ROIX + cx < 0) {
		m_ROIX = 0;
	}
	else {
		m_ROIX += cx;
	}

	if (m_ROIY + cy > m_CurImg.rows) {
		m_ROIY = m_CurImg.rows - cy;
	}
	else if (m_ROIY + cy < 0) {
		m_ROIY = 0;
	}
	else {
		m_ROIY += cy;
	}

	Invalidate(false);

	CWnd::OnLButtonUp(nFlags, point);
}

void CPicWnd::SetImage(Mat image,BOOL bReset)
{
	if (!image.data) {
		return;
	}
	if ((m_CurImg.cols == image.cols) && (m_CurImg.rows == image.rows) && bReset==FALSE)
	{
		m_CurImg = image.clone();
		Invalidate();
		return;
	}
	m_CurImg = image.clone();

    this->GetClientRect(&m_PicRect);

	int wndWidth = m_PicRect.right - m_PicRect.left;
	int wndheight = m_PicRect.bottom - m_PicRect.top;
	CRect rect;
	float fZoomW = (float)wndWidth/image.cols;
	float fZoomH = (float)wndheight/image.rows;


	m_Scale = fZoomW;
	if (m_Scale < fZoomH)
	{
		m_Scale = fZoomH;
	}
	if (m_Scale>3)
	  m_Scale = 3;
	this->Invalidate();
}

void CPicWnd::OnPaint()
{
	CPaintDC dc(this);

	if (m_CurImg.data>0)
	{
		Mat imageROI;

		CDC *pDC = this->GetDC();
		HDC hDC = pDC->GetSafeHdc();

		CRect rcView;
		ROIAdjust(rcView);

		//imageROI = m_CurImg(Rect(m_ROIX, m_ROIY, m_PicRect.Width()/m_Scale, m_PicRect.Height()/m_Scale));

		if (m_CurImg.rows<m_PicRect.Height() && m_CurImg.cols<m_PicRect.Width())
			imageROI = m_CurImg;
		else
			imageROI = m_CurImg(Rect(m_ROIX, m_ROIY, rcView.right, rcView.bottom));
		IplImage *pImg = &IplImage(imageROI);

		CvvImage cimg;
		cimg.CopyOf(pImg);
		cimg.DrawToHDC(hDC, &m_PicRect);

		pDC->SetBkMode(TRANSPARENT);
		pDC->SetTextColor(RGB(0,0,255));
		CString strTemp;
		CPoint tpt = getxy(m_movePoint);
		strTemp.Format("x:%d,y:%d",tpt.x,tpt.y);
		pDC->DrawText(strTemp,&g_xyrc,0);
		ReleaseDC(pDC);
	}

}
/*
void CPicWnd::ROIAdjust(CRect rect)
{
	//
	if (m_ROIX < 0) {
		m_ROIX = 0;
	}
	if (m_ROIY < 0) {
		m_ROIY = 0;
	}

	if (rect.Width()/ m_Scale > m_CurImg.cols) {
		//如果图片比控件小
		m_ROIX = 0;
		for (int i = 0; i <= 100; i++) {
			m_Scale += i * 0.02;
			if (rect.Width()/ m_Scale <= m_CurImg.cols) {
				break;
			}
		}
		UpdateData(false);
	} 

	if (rect.Height()/ m_Scale > m_CurImg.rows) {
		m_ROIY = 0;
		for (int i = 0; i <= 100; i++) {
			m_Scale += i * 0.02;
			if (rect.Height()/ m_Scale <= m_CurImg.rows) {
				break;
			}
		}
		UpdateData(false);
	}

	if (m_ROIX + rect.Width()/m_Scale > m_CurImg.cols) {
		m_ROIX = m_CurImg.cols - rect.Width()/m_Scale;
	}
	else {

	}

	if (m_ROIY + rect.Height()/m_Scale > m_CurImg.rows) {
		m_ROIY = m_CurImg.rows - rect.Height()/m_Scale;
	}
}
*/

void CPicWnd::ROIAdjust(CRect &rect)
{
	rect = m_PicRect;

	if (m_PicRect.Width()>m_CurImg.cols)
		rect.right = m_CurImg.cols;
	if (m_PicRect.Height()>m_CurImg.rows)
		rect.bottom = m_CurImg.rows;

	rect.right = rect.right/m_Scale;
	rect.bottom = rect.bottom/m_Scale;

	TRACE("[ROIAdjust] m_Scale = %0.2f, %d-%d-%d-%d \n",m_Scale,m_ROIX,m_ROIY,rect.right,rect.bottom);


	if (m_ROIX + m_PicRect.right/m_Scale > m_CurImg.cols) {
		m_ROIX = m_CurImg.cols - m_PicRect.right/m_Scale;
	}
	if (m_ROIY + m_PicRect.bottom/m_Scale > m_CurImg.rows) {
		m_ROIY = m_CurImg.rows - m_PicRect.bottom/m_Scale;
	}
	if (m_ROIX<0)
		m_ROIX=0;
	if (m_ROIY<0)
		m_ROIY=0;
}

void CPicWnd::OnSize(UINT nType, int cx, int cy)
{
	CWnd::OnSize(nType, cx, cy);

	// TODO: Add your message handler code here
	if (nType == SIZE_MINIMIZED) {
		return;
	}
	/*
	CRect rect;

	this->GetWindowRect(&rect); //获取控件变化前的大小
	ScreenToClient(&rect);//将控件大小转换为在对话框中的区域坐标
	//pWnd->GetClientRect(&rect);

	rect.left = rect.left;//调整控件大小 ，cx/m_rect.Width()为对话框在横向的变化比例
	rect.right = cx; //cx存储的是变化后的宽度，cy存储的是变化后的高度
	rect.top = rect.top; //m_rect.height()表示的是变化前主窗体的高度
	rect.bottom = cy;

	this->MoveWindow(rect);//设置控件大小

	CDC *pDC = this->GetDC();//IDC_STATIC_PIC为图片控件的ID  
	HDC hDC = pDC->GetSafeHdc();
	*/
	SetImage(m_CurImg,TRUE);
	Invalidate();
}


void CPicWnd::OnMouseLeave()
{
	// TODO: Add your message handler code here and/or call default
	m_PicMoveFlag = FALSE;
	m_bMouseTrack = true;
	CWnd::OnMouseLeave();
}

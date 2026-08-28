#include "stdafx.h"
#include "WaterSpread.h"


CWaterSpread::CWaterSpread(void)
{
	//m_fDistTH = 0.35;
	//m_nsrcTH = 40;
}


CWaterSpread::~CWaterSpread(void)
{
	m_srcBackUp.release();
	m_Markers.release();
	m_srcImage.release();
	m_bwImage.release();
	m_DistImage.release();
}

int CWaterSpread::LoadImages(Mat &image)
{
	//markerImage.convertTo(m_Markers, CV_32S);
	m_srcImage = image;
	m_srcBackUp = image.clone(); 

	/*
	for( int x = 0; x < srcComp.rows; x++ ) {
      for( int y = 0; y < srcComp.cols; y++ ) {
		  int a = srcComp.at<Vec3b>(x, y)[1];
          if ( srcComp.at<Vec3b>(x, y)[1] > 50 ) {
            srcComp.at<Vec3b>(x, y)[0] = 255;
            srcComp.at<Vec3b>(x, y)[1] = 255;
            srcComp.at<Vec3b>(x, y)[2] = 255;
          }
        }
    }*/
    if (!m_srcImage.data)
        return -1;
	
	dilate(m_srcImage,m_srcImage,Mat(3,3,CV_8U),Point(-1,-1),2);

    Mat kernel = (Mat_<float>(3,3) <<
            1,  1, 1,
            1, -8, 1,
            1,  1, 1); // an approximation of second derivative, a quite strong kernel

    Mat imgLaplacian;
    Mat sharp = m_srcImage; // copy source image to another temporary one
    filter2D(sharp, imgLaplacian, CV_32F, kernel);
    m_srcImage.convertTo(sharp, CV_32F);
    Mat imgResult = sharp - imgLaplacian;


    imgResult.convertTo(imgResult, CV_8UC3);
    imgLaplacian.convertTo(imgLaplacian, CV_8UC3);


    m_srcImage = imgResult; // copy back
	return 0;
}
/*
void CWaterSpread::setDistThresh(int nDistTH)
{
	m_fDistTH = (float)nDistTH/100;
}
*/
void CWaterSpread::doSrcThresh(int nSrcTH)
{
	// Create binary image from source image

    cvtColor(m_srcImage, m_bwImage, CV_BGR2GRAY);
	//m_SrcImage.convertTo(bw,CV_8U);
    threshold(m_bwImage, m_bwImage, nSrcTH, 255, CV_THRESH_BINARY);
	return;
}

int CWaterSpread::doDistance(int nDistTH)
{

    distanceTransform(m_bwImage, m_DistImage, CV_DIST_L2, 3);

    normalize(m_DistImage, m_DistImage, 0, 1., NORM_MINMAX);


    threshold(m_DistImage, m_DistImage,(float)((float)nDistTH/100), 1., CV_THRESH_BINARY);

    // Dilate a bit the dist image
    Mat kernel1 = Mat::ones(1, 1, CV_8UC1);
    dilate(m_DistImage, m_DistImage, kernel1);
	Mat temp = m_DistImage;
    //imshow("Peaks", dist);
	return 0;
}

int CWaterSpread::Run(Mat &image,std::vector<ImageSpreadBlobs> &ptArraylist)
{
    // Load the image
	//Mat srcBackup = m_SrcImage.clone;

    Mat dist_8u;
    m_DistImage.convertTo(dist_8u, CV_8U);

    // Find total markers
    vector<vector<Point> > contours;
    findContours(dist_8u, contours, CV_RETR_EXTERNAL, CV_CHAIN_APPROX_SIMPLE);

    // Create the marker image for the watershed algorithm
    m_Markers = Mat::zeros(m_DistImage.size(), CV_32SC1);
	//markers = dist + bw;
	//imshow("Markers", markers);
	
    // Draw the foreground markers
    //计算轮廓矩     
	/*
    vector<Moments> mu(contours.size() );       
    for( int i = 0; i < contours.size(); i++ )     
    {   
        mu[i] = moments( contours[i], false );   
    }     
    //计算轮廓的质心     
    vector<Point2f> mc( contours.size() );      
    for( int i = 0; i < contours.size(); i++ )     
    {   
        mc[i] = Point2d( mu[i].m10/mu[i].m00 , mu[i].m01/mu[i].m00 );   
    }
	*/
    for (size_t i = 0; i < contours.size(); i++){
        drawContours(m_Markers, contours, static_cast<int>(i), Scalar::all(static_cast<int>(i)+1), CV_FILLED);//Scalar::all(static_cast<int>(i)+1),-1
		//circle( markers, mc[i], 1, Scalar::all(static_cast<int>(i)+1), -1, 8, 0 );      
	}
    // Draw the background marker

	//line(markers, Point(30,1), Point(31,1), CV_RGB(255,255,255));
    //imshow("Markers", markers*10000);
    // Perform the watershed algorithm

	for( int x = 0; x < m_srcImage.rows; x++ ) {
      for( int y = 0; y < m_srcImage.cols; y++ ) {
          if ( m_srcImage.at<Vec3b>(x, y) == Vec3b(0,0,0) ) {
            m_Markers.at<int>(x, y) = 1000;
          }
        }
    }
    watershed(m_srcImage, m_Markers);

    Mat mark = Mat::zeros(m_Markers.size(), CV_8UC1);
    m_Markers.convertTo(mark, CV_8UC1);
    bitwise_not(mark, mark);
    //imshow("Markers_v2", mark); // uncomment this if you want to see how the mark
                                  // image looks like at that point

    // Generate random colors
    vector<Vec3b> colors;
    for (size_t i = 0; i < contours.size(); i++)
    {
        int b = theRNG().uniform(0, 255);
        int g = theRNG().uniform(0, 255);
        int r = theRNG().uniform(0, 255);

        colors.push_back(Vec3b((uchar)b, (uchar)g, (uchar)r));
    }
	
	//std::vector<vector<Point>> ptArraylist(contours.size());
	//ptArraylist.resize(contours.size());
	for(int i=0;i<contours.size();i++)
	{
		ImageSpreadBlobs tp;
		ptArraylist.push_back(tp);
	}

    // Create the result image
    Mat dst = Mat::zeros(m_Markers.size(), CV_8UC3);

    // Fill labeled objects with random colors
    for (int i = 0; i < m_Markers.rows; i++)
    {
        for (int j = 0; j < m_Markers.cols; j++)
        {
            int index = m_Markers.at<int>(i,j);
            if (index > 0 && index <= static_cast<int>(contours.size()))
			{
				ptArraylist[index-1].pts.push_back(Point(i,j));
                dst.at<Vec3b>(i,j) = colors[index-1];
			}
            else
                dst.at<Vec3b>(i,j) = Vec3b(0,0,0);
        }
    }

	image = dst;


	/*

	Mat dist_8u1;
	cvtColor(dst, dst, CV_BGR2GRAY);
    dst.convertTo(dist_8u1, CV_8U);
	Mat greenmarkers = Mat::zeros(dist.size(), CV_32SC1);
    // Find total markers
    vector<vector<Point> > contours1;
    findContours(dist_8u1, contours1, CV_RETR_EXTERNAL, CV_CHAIN_APPROX_SIMPLE);


	for (size_t i = 0; i < contours1.size(); i++){
		//if(i==3)
		//	continue;
        //drawContours(srcBackup, contours1, static_cast<int>(i), Scalar::all(255), CV_FILLED);//Scalar::all(static_cast<int>(i)+1),-1
		//circle( markers, mc[i], 1, Scalar::all(static_cast<int>(i)+1), -1, 8, 0 );  
		drawContours(greenmarkers, contours1, static_cast<int>(i), Scalar::all(static_cast<int>(i)+1), CV_FILLED);
		cout << i  << "面积：  " << contourArea(contours1[i]) << "周长：  " <<arcLength(contours1[i], true) << endl;

	}

	std::vector<vector<Point>> v1(contours1.size());

	int ncount = 0;
	for( int x = 0; x < greenmarkers.rows; x++ ) {
      for( int y = 0; y < greenmarkers.cols; y++ ) {
		  int nIndex = greenmarkers.at<int>(x, y);
          if ( nIndex>0 ) {
			  v1[nIndex-1].push_back(Point(x,y));
          }
        }
    }
	*/
    return contours.size();
}

		/*//===============================================================================================
		Mat mark = Mat::zeros(result1d.size(), CV_32SC1);
		for (size_t i = 0; i < contours.size(); i++)
			drawContours(mark, contours, static_cast<int>(i), Scalar::all(static_cast<int>(i)+1), CV_FILLED);     

		std::vector<vector<Point>> ptArraylist(contours.size());
		ptArraylist.resize(contours.size());

		for (int i = 0; i < mark.rows; i++)
		{
			for (int j = 0; j < mark.cols; j++)
			{
				int index = mark.at<int>(i,j);
				if (index > 0 && index <= static_cast<int>(contours.size()))
					ptArraylist[index-1].push_back(Point(i,j));

			}
		}
		//===============================================================================================*/
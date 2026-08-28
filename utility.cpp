#include "stdafx.h"
#include "OpenFunc.h"
#include <stdio.h>  
#include <stdlib.h>  
#include <iostream>
using namespace std;

void SplitString(const string& s, vector<string>& v, const string& c)
{
	string::size_type pos1, pos2;
	pos2 = s.find(c);
	pos1 = 0;
	while(string::npos != pos2)
	{
		v.push_back(s.substr(pos1, pos2-pos1));

		pos1 = pos2 + c.size();
		pos2 = s.find(c, pos1);
	}
	if(pos1 != s.length())
		v.push_back(s.substr(pos1));
}
/*
vector<string> v;
SplitString(s, v,","); 
for(vector<string>::size_type i = 0; i != v.size(); ++i)
	cout << v[i] << " ";
	//mat_graymean均值反映了图像的亮度，均值越大说明图像亮度越大，反之越小；
	//mat_stddev标准差反映了图像像素值与均值的离散程度，标准差越大说明图像的质量越好；
	//mean_gradient平均梯度反映了图像的清晰度和纹理变化，平均梯度越大说明图像越清晰；
*/

// 输入图像的路径
// 计算图像的标准差
void cal_mean_stddev(string path) {
	Mat src = imread(path);
	Mat gray, mat_mean, mat_stddev;
	cvtColor(src, gray, CV_RGB2GRAY); // 转换为灰度图
	meanStdDev(gray, mat_mean, mat_stddev);
	double m, s;
	m = mat_mean.at<double>(0, 0);
	s = mat_stddev.at<double>(0, 0);
	cout << path << "的灰度均值是：" << m << endl;
	cout << path << "的标准差是：" << s << endl;
}

// 计算图像的平均梯度
void cal_mean_gradient(string path) {
	Mat src = imread(path);
	Mat img;
	cvtColor(src, img, CV_RGB2GRAY); // 转换为灰度图
	img.convertTo(img, CV_64FC1);
	double tmp = 0;
	int rows = img.rows - 1;
	int cols = img.cols - 1;
	for (int i = 0; i < rows; i++) {
		for (int j = 0; j < cols; j++) {
			double dx = img.at<double>(i, j + 1) - img.at<double>(i, j);
			double dy = img.at<double>(i + 1, j) - img.at<double>(i, j);
			double ds = std::sqrt((dx*dx + dy*dy) / 2);
			tmp += ds;
		}
	}
	double imageAvG = tmp / (rows*cols);
	cout << path << "的平均梯度是：" << imageAvG << endl;
}

double medianMat(cv::Mat Input){    
	Input = Input.reshape(0,1); // spread Input Mat to single row
	std::vector<double> vecFromMat;
	Input.copyTo(vecFromMat); // Copy Input Mat to vector vecFromMat    
	std::sort( vecFromMat.begin(), vecFromMat.end() ); // sort vecFromMat
	if (vecFromMat.size()%2==0) {return (vecFromMat[vecFromMat.size()/2-1]+vecFromMat[vecFromMat.size()/2])/2;} // in case of even-numbered matrix
	return vecFromMat[(vecFromMat.size()-1)/2]; // odd-number of elements in matrix
}


double IQR(cv::Mat Input){    
	Input = Input.reshape(0,1); // spread Input Mat to single row
	std::vector<double> vecFromMat;
	Input.copyTo(vecFromMat); // Copy Input Mat to vector vecFromMat    
	std::sort( vecFromMat.begin(), vecFromMat.end() ); // sort vecFromMat
	//  if (vecFromMat.size()%2==0) {return (vecFromMat[vecFromMat.size()/2-1]+vecFromMat[vecFromMat.size()/2])/2;} // in case of even-numbered matrix
	return vecFromMat[floor(vecFromMat.size()*0.75)]-vecFromMat[floor(vecFromMat.size()*0.25)]; 
}


int stat_mode(cv::Mat Input){    
	int histSize = 256;
	float range[] = {0, 255} ;
	const float* histRange = {range};
	Mat histImg;
	int max_amount=0;
	int max_pixel_amount=0; 
	calcHist(&Input, 1, 0, Mat(), histImg, 1, &histSize, &histRange);
	for(int k=0;k<256;k++){
		if(static_cast<int>(histImg.at<float>(k))>max_pixel_amount){
			max_pixel_amount= static_cast<int>(histImg.at<float>(k));
			max_amount=k;
		}

	}
	return max_amount;
}

int nCheckCtc(Mat src)
{
	Mat color_src = imread("", 1);
	cvtColor(color_src,src,CV_BGR2GRAY);
	int width = src.size().width;
	int height = src.size().height;
	int size=width*height;

	Mat tmp_m,tmp_sd;
	meanStdDev(src, tmp_m, tmp_sd);  
	double mean = tmp_m.at<double>(0,0);  
	double sd = tmp_sd.at<double>(0,0);
	double img_median=medianMat(src);
	double img_iqr=IQR(src);
	int max_amount=stat_mode(src); 
	int positive_counter = 0;
	for(int n=0;n<width;n++){
		for(int m=0;m<height;m++){				
			if(src.at<uchar>(m,n) > 40)
				positive_counter++;		
		}
	}

	double positive_ratio=1.0*positive_counter/size;

	if(sd<4.7||sd>19.4||mean<32||mean>81||size<29||size>529||img_median>79||img_median<31||max_amount>78||img_iqr<6||img_iqr>24||positive_counter>134||positive_ratio<0.08) 
	{	
		// Not CTC
	}
	return 0;
}

Mat testJunheng(Mat img)
{

	Mat imgRGB[3],dst;
	split(img, imgRGB);
	Mat grayImage,matcanny,matblur;
	for (int i = 0; i < 3; i++)
	{
		//针对每个通道进行直方图均衡化
		equalizeHist(imgRGB[i], imgRGB[i]);
	}
	//合并图像

	merge(imgRGB, 3, dst);
	cvtColor(dst,grayImage,CV_BGR2GRAY);
	GaussianBlur(grayImage,matblur,Size(3,3),1); 
	Canny(matblur,matcanny,40,100,3);   
	return dst;
}

Mat testLPLS(Mat image)
{
	Mat grayImage,matcanny,matblur;
	if (image.empty())  
	{  
		std::cout << "打开图片失败,请检查" << std::endl;  
		return Mat();  
	}  
	Mat imageEnhance;  
	Mat kernel = (Mat_<float>(3, 3) << 0, -1, 0, 0, 5, 0, 0, -1, 0);  
	filter2D(image, imageEnhance, CV_8UC3, kernel);  

	cvtColor(imageEnhance,grayImage,CV_BGR2GRAY);
	GaussianBlur(grayImage,matblur,Size(3,3),1); 
	Canny(matblur,matcanny,40,100,3);   
	return imageEnhance;  
}

Mat testlog(Mat image)  
{  
	Mat imageLog(image.size(), CV_32FC3);  
	for (int i = 0; i < image.rows; i++)  
	{  
		for (int j = 0; j < image.cols; j++)  
		{  
			imageLog.at<Vec3f>(i, j)[0] = log(1 + image.at<Vec3b>(i, j)[0]);  
			imageLog.at<Vec3f>(i, j)[1] = log(1 + image.at<Vec3b>(i, j)[1]);  
			imageLog.at<Vec3f>(i, j)[2] = log(1 + image.at<Vec3b>(i, j)[2]);  
		}  
	}  
	//归一化到0~255    
	normalize(imageLog, imageLog, 0, 255, CV_MINMAX);  
	//转换成8bit图像显示    
	convertScaleAbs(imageLog, imageLog);  
 
	return imageLog;  
}  

Mat norm_0_255(const Mat& src) {
	// Create and return normalized image:
	Mat dst;
	switch(src.channels()) {
	case 1:
		cv::normalize(src, dst, 0, 255, NORM_MINMAX, CV_8UC1);
		break;
	case 3:
		cv::normalize(src, dst, 0, 255, NORM_MINMAX, CV_8UC3);
		break;
	default:
		src.copyTo(dst);
		break;
	}
	return dst;
}

Mat testGamma2(Mat image) {
	// Convert to floating point:
	Mat X;
	image.convertTo(X, CV_32FC1);
	//image.convertTo(X, CV_32F);
	// Start preprocessing:
	Mat I;
	float gamma = 5;
	pow(X, gamma, I);

	return norm_0_255(I);  

}



#ifndef SCREEN_XY
#define SCREEN_XY(x, y)  (255 - ((255 - (x))*(255 - (y)) >> 8))
#endif

Mat PSEnhance(Mat image)
{
	#define BLUE 	0
	#define GREEN	1
	#define RED 	2

	Mat src = image.clone();
	int size = src.cols * src.rows;
	uchar r = 0, g = 0, b = 0, g_alpha = 0;
	uchar *pSrcData = src.data;
	for (int i = 0; i < size; i++, pSrcData += 3)//
	{
		g_alpha = 255 - pSrcData[GREEN];
		b = pSrcData[BLUE]*g_alpha  >> 8;
		g = pSrcData[GREEN]*g_alpha >> 8;
		r = pSrcData[RED]*g_alpha   >> 8;

		pSrcData[BLUE]  = SCREEN_XY(pSrcData[BLUE],  b);
		pSrcData[GREEN] = SCREEN_XY(pSrcData[GREEN], g);
		pSrcData[RED]   = SCREEN_XY(pSrcData[RED],   r);
	}

	return src;
}

Mat dNoiseTest001(Mat image)
{
	Mat grayImage1,grayImage2,matcanny1,matcanny2,matblur1,matblur2,result1d,dst;
	cvtColor(image,grayImage2,CV_BGR2GRAY);
	Mat drawing = Mat::zeros(image.size(), CV_8UC3 ); 

	//Mat src = PSEnhance(image);
	cvtColor(image,grayImage2,CV_BGR2GRAY);
	//GaussianBlur(grayImage2,matblur2,Size(3,3),1);

	Canny(grayImage2,matcanny2,40,100,3);  

	int nth = threshold(grayImage2,result1d,0,255, THRESH_OTSU);
	bitwise_and(result1d,matcanny2,dst); 

	vector<vector<Point> > contours;
	findContours(dst, contours, CV_RETR_EXTERNAL, CV_CHAIN_APPROX_NONE);
	RNG rng(12345);  
	for(size_t i = 0; i < contours.size(); i++)  
	{  
		size_t count = contours[i].size();  
		//if( count < nDict )  
		//	continue;  

		Point2f center;  
		float radius;  
		minEnclosingCircle(contours[i], center, radius);  

		static_cast<Point>(center).x;
		static_cast<Point>(center).y;
		Scalar color = Scalar(rng.uniform(0, 255), rng.uniform(0, 255), rng.uniform(0, 255));
		drawContours( drawing, contours, i, color, -1, 8, vector<Vec4i>(), 0, Point() );  
	}
	return matcanny1;
}

double tryTenengrad(Mat imageSource)
{
	Mat imageGrey;

	cvtColor(imageSource, imageGrey, CV_RGB2GRAY);
	Mat imageSobel;
	Sobel(imageGrey, imageSobel, CV_16U, 1, 1);

	//图像的平均灰度
	double meanValue = 0.0;
	meanValue = mean(imageSobel)[0];

	//double to string
	stringstream meanValueStream;
	string meanValueString;
	meanValueStream <<meanValue;
	meanValueStream>> meanValueString;
	meanValueString = "Articulation(Sobel Method): " + meanValueString;
	return meanValue;
}


double tryLaplacian()
{
	Mat imageSource = imread("1.jpg");
	Mat imageGrey;

	cvtColor(imageSource, imageGrey, CV_RGB2GRAY);
	Mat imageSobel;

	Laplacian(imageGrey, imageSobel, CV_16U);
	//Sobel(imageGrey, imageSobel, CV_16U, 1, 1);

	//图像的平均灰度
	double meanValue = 0.0;
	meanValue = mean(imageSobel)[0];

	//double to string
	stringstream meanValueStream;
	string meanValueString;
	meanValueStream << meanValue;
	meanValueStream >> meanValueString;
	return meanValue;

}

double tenengard(cv::Mat image)
{
	assert(image.empty());

	cv::Mat gray_img, sobel_x, sobel_y, G;
	if (image.channels() == 3){
		cv::cvtColor(image, gray_img,CV_BGR2GRAY);
	}

	//分别计算x/y方向梯度
	cv::Sobel(gray_img, sobel_x, CV_32FC1, 1, 0);
	cv::Sobel(gray_img, sobel_y, CV_32FC1, 0, 1);
	cv::multiply(sobel_x, sobel_x, sobel_x);
	cv::multiply(sobel_y, sobel_y, sobel_y);
	cv::Mat sqrt_mat = sobel_x + sobel_y;
	cv::sqrt(sqrt_mat, G);

	return cv::mean(G)[0];
}

double laplacian(cv::Mat image)
{
	assert(image.empty());

	cv::Mat gray_img, lap_image;
	if (image.channels() == 3){
		cv::cvtColor(image, gray_img, CV_BGR2GRAY);
	}

	cv::Laplacian(gray_img, lap_image, CV_32FC1);
	lap_image=cv::abs(lap_image);

	return cv::mean(lap_image)[0];
}

/**         
* SMD（灰度方差）函数 
*   
* Inputs:   
* @param image:  
* Return: double    
*/
double smd(cv::Mat image)
{
	assert(image.empty());

	cv::Mat gray_img, smd_image_x, smd_image_y, G;
	if (image.channels() == 3){
		cv::cvtColor(image, gray_img, CV_BGR2GRAY);
	}

	cv::Mat kernel_x(3, 3, CV_32F, cv::Scalar(0));
	kernel_x.at<float>(1, 2) = -1.0;
	kernel_x.at<float>(1, 1) = 1.0;
	cv::Mat kernel_y(3, 3, CV_32F, cv::Scalar(0));
	kernel_y.at<float>(0, 1) = -1.0;
	kernel_y.at<float>(1, 1) = 1.0;
	cv::filter2D(gray_img, smd_image_x, gray_img.depth(), kernel_x);
	cv::filter2D(gray_img, smd_image_y, gray_img.depth(), kernel_y);

	smd_image_x = cv::abs(smd_image_x);
	smd_image_y = cv::abs(smd_image_y);
	G = smd_image_x + smd_image_y;

	return cv::mean(G)[0];
}
/**         
* SMD2 （灰度方差乘积）函数
*   
* Inputs:   
* @param image:  
* Return: double    
*/
double smd2(cv::Mat image)
{
	assert(image.empty());

	cv::Mat gray_img, smd_image_x, smd_image_y, G;
	if (image.channels() == 3){
		cv::cvtColor(image, gray_img, CV_BGR2GRAY);
	}

	cv::Mat kernel_x(3, 3, CV_32F, cv::Scalar(0));
	kernel_x.at<float>(1, 2) = -1.0;
	kernel_x.at<float>(1, 1) = 1.0;
	cv::Mat kernel_y(3, 3, CV_32F, cv::Scalar(0));
	kernel_y.at<float>(1, 1) = 1.0;
	kernel_y.at<float>(2, 1) = -1.0;
	cv::filter2D(gray_img, smd_image_x, gray_img.depth(), kernel_x);
	cv::filter2D(gray_img, smd_image_y, gray_img.depth(), kernel_y);

	smd_image_x = cv::abs(smd_image_x);
	smd_image_y = cv::abs(smd_image_y);
	cv::multiply(smd_image_x, smd_image_y, G);

	return cv::mean(G)[0];
}


/**         
* 能量梯度函数 
*   
* Inputs:   
* @param image:  
* Return: double    
*/
double energy_gradient(cv::Mat image)
{
	assert(image.empty());

	cv::Mat gray_img, smd_image_x, smd_image_y, G;
	if (image.channels() == 3){
		cv::cvtColor(image, gray_img, CV_BGR2GRAY);
	}

	cv::Mat kernel_x(3, 3, CV_32F, cv::Scalar(0));
	kernel_x.at<float>(1, 2) = -1.0;
	kernel_x.at<float>(1, 1) = 1.0;
	cv::Mat kernel_y(3, 3, CV_32F, cv::Scalar(0));
	kernel_y.at<float>(1, 1) = 1.0;
	kernel_y.at<float>(2, 1) = -1.0;
	cv::filter2D(gray_img, smd_image_x, gray_img.depth(), kernel_x);
	cv::filter2D(gray_img, smd_image_y, gray_img.depth(), kernel_y);

	cv::multiply(smd_image_x, smd_image_x, smd_image_x);
	cv::multiply(smd_image_y, smd_image_y, smd_image_y);
	G = smd_image_x + smd_image_y;

	return cv::mean(G)[0];
}


/**         
* EAV点锐度算法函数 
*   
* Inputs:   
* @param image:  
* Return: double    
*/
double eav(cv::Mat image)
{
	assert(image.empty());

	cv::Mat gray_img, smd_image_x, smd_image_y, G;
	if (image.channels() == 3){
		cv::cvtColor(image, gray_img, CV_BGR2GRAY);
	}

	double result = .0f;
	for (int i = 1; i < gray_img.rows-1; ++i){
		uchar *prev = gray_img.ptr<uchar>(i - 1);
		uchar *cur = gray_img.ptr<uchar>(i);
		uchar *next = gray_img.ptr<uchar>(i + 1);
		for (int j = 0; j < gray_img.cols; ++j){
			result += (abs(prev[j - 1] - cur[i])*0.7 + abs(prev[j] - cur[j]) + abs(prev[j + 1] - cur[j])*0.7 +
				abs(next[j - 1] - cur[j])*0.7 + abs(next[j] - cur[j]) + abs(next[j + 1] - cur[j])*0.7 +
				abs(cur[j - 1] - cur[j]) + abs(cur[j + 1] - cur[j]));
		}
	}

	return result / gray_img.total();
}


/**         
* 误差灵敏度分析和结构相似度分析 
*   
* Inputs:   
* @param i1:  
* @param i2:  
* Return: double    
*/
double ssim(cv::Mat i1, cv::Mat i2)
{
	const double C1 = 6.5025, C2 = 58.5225;
	int d = CV_32F;
	cv::Mat I1, I2;
	i1.convertTo(I1, d);
	i2.convertTo(I2, d);
	cv::Mat I1_2 = I1.mul(I1);
	cv::Mat I2_2 = I2.mul(I2);
	cv::Mat I1_I2 = I1.mul(I2);
	cv::Mat mu1, mu2;
	GaussianBlur(I1, mu1, cv::Size(11, 11), 1.5);
	GaussianBlur(I2, mu2, cv::Size(11, 11), 1.5);
	cv::Mat mu1_2 = mu1.mul(mu1);
	cv::Mat mu2_2 = mu2.mul(mu2);
	cv::Mat mu1_mu2 = mu1.mul(mu2);
	cv::Mat sigma1_2, sigam2_2, sigam12;
	GaussianBlur(I1_2, sigma1_2, cv::Size(11, 11), 1.5);
	sigma1_2 -= mu1_2;
	GaussianBlur(I2_2, sigam2_2, cv::Size(11, 11), 1.5);
	sigam2_2 -= mu2_2;
	GaussianBlur(I1_I2, sigam12, cv::Size(11, 11), 1.5);
	sigam12 -= mu1_mu2;
	cv::Mat t1, t2, t3;
	t1 = 2 * mu1_mu2 + C1;
	t2 = 2 * sigam12 + C2;
	t3 = t1.mul(t2);

	t1 = mu1_2 + mu2_2 + C1;
	t2 = sigma1_2 + sigam2_2 + C2;
	t1 = t1.mul(t2);

	cv::Mat ssim_map;
	divide(t3, t1, ssim_map);
	cv::Scalar mssim = cv::mean(ssim_map);

	double ssim = (mssim.val[0] + mssim.val[1] + mssim.val[2]) / 3;
	return ssim;
}

/**         
* NRSS梯度结构相似度 
*   
* Inputs:   
* @param image:  
* Return: double    
*/
double nrss(cv::Mat image)
{
	assert(image.empty());

	cv::Mat gray_img, Ir, G, Gr;
	if (image.channels() == 3){
		cv::cvtColor(image, gray_img, CV_BGR2GRAY);
	}

	//构造参考图像
	cv::GaussianBlur(gray_img, Ir, cv::Size(7, 7), 6, 6);

	//提取图像和参考图像的梯度信息
	cv::Sobel(gray_img, G, CV_32FC1, 1, 1);//计算原始图像sobel梯度
	cv::Sobel(Ir, Gr, CV_32FC1, 1, 1);//计算构造函数的sobel梯度

	//找出梯度图像 G 中梯度信息最丰富的 N 个图像块，n=64(即划分为8x8的大小)
	//计算每个小方块的宽/高
	int block_cols = G.cols * 2 / 9;
	int block_rows = G.rows * 2 / 9;
	//获取方差最大的block
	cv::Mat best_G,best_Gr;
	float max_stddev = .0f;
	int pos = 0;
	for (int i = 0; i < 64; ++i){
		int left_x = (i % 8)*(block_cols / 2);
		int left_y = (i / 8)*(block_rows / 2);
		int right_x = left_x + block_cols;
		int right_y = left_y + block_rows;

		if (left_x < 0) left_x = 0;
		if (left_y < 0) left_y = 0;
		if (right_x >= G.cols) right_x = G.cols - 1;
		if (right_y >= G.rows) right_y = G.rows - 1;

		cv::Rect roi(left_x,left_y,right_x-left_x,right_y-left_y);
		cv::Mat temp=G(roi).clone();
		cv::Scalar mean,stddev;
		cv::meanStdDev(temp, mean, stddev);
		if (stddev.val[0]>max_stddev){
			max_stddev = static_cast<float>(stddev.val[0]);
			pos = i;
			best_G = temp;
			best_Gr = Gr(roi).clone();
		}
	}

	//计算结构清晰度NRSS
	double result = 1 - ssim(best_G, best_Gr);

	return result;
}

/**         
* 模糊检测 
*   
* Inputs:   
* @param gray_img:  
* @param blur_mean:  
* @param blur_ratio:  
* Return: void    
*/
void comput_blur_IQA(cv::Mat src, float &blur_mean, float &blur_ratio)
{
	cv::Mat gray_img = src.clone();
	//计算水平/竖直差值获取梯度图
	cv::Mat grad_h, grad_v;
	cv::Mat kernel_h = cv::Mat::zeros(cv::Size(3, 3), CV_32FC1);
	kernel_h.at<float>(0, 1) = -1;
	kernel_h.at<float>(2, 1) = 1;
	cv::filter2D(gray_img, grad_h, CV_32FC1, kernel_h);
	cv::Mat kernel_v = cv::Mat::zeros(cv::Size(3, 3), CV_32FC1);
	kernel_v.at<float>(1, 0) = -1;
	kernel_v.at<float>(1, 2) = 1;
	cv::filter2D(gray_img, grad_v, CV_32FC1, kernel_v);

	//获取候选边缘点
	//筛选条件：D_h > D_mean
	float mean = static_cast<float>(cv::mean(grad_v)[0]);
	cv::Mat mask = grad_h > mean;
	mask = mask / 255;
	mask.convertTo(mask, CV_32FC1);
	cv::Mat C_h;
	cv::multiply(grad_h, mask, C_h);


	//进一步筛选边缘点
	//筛选条件：C_h(x,y) > C_h(x,y-1) and C_h(x,y) > C_h(x,y+1)
	cv::Mat edge = cv::Mat::zeros(C_h.rows, C_h.cols, CV_8UC1);
	for (int i = 1; i < C_h.rows-1; ++i){
		float *prev = C_h.ptr<float>(i - 1);
		float *cur = C_h.ptr<float>(i);
		float *next = C_h.ptr<float>(i + 1);
		uchar *data = edge.ptr<uchar>(i);
		for (int j = 0; j < C_h.cols; ++j){
			if (prev[j] < cur[j] && next[j] < cur[j]){
				data[j] = 1;
			}
		}
	}

	//检测边缘点是否模糊
	//获取inverse blur
	cv::Mat A_h = grad_h / 2;
	cv::Mat BR_h=cv::Mat(gray_img.size(),CV_32FC1);
	gray_img.convertTo(gray_img, CV_32FC1);
	cv::absdiff(gray_img, A_h, BR_h);
	cv::divide(BR_h, A_h, BR_h);
	cv::Mat A_v = grad_v / 2;
	cv::Mat BR_v;
	cv::absdiff(gray_img, A_v, BR_v);
	cv::divide(BR_v, A_v, BR_v);

	cv::Mat inv_blur = cv::Mat::zeros(BR_v.rows, BR_v.cols, CV_32FC1);
	for (int i = 0; i < inv_blur.rows; ++i){
		float *data_v = BR_v.ptr<float>(i);
		float *data = inv_blur.ptr<float>(i);
		float *data_h = BR_h.ptr<float>(i);
		for (int j = 0; j < inv_blur.cols; ++j){
			data[j] = data_v[j]>data_h[j] ? data_v[j] : data_h[j];
		}
	}
	//获取最终模糊点
	cv::Mat blur = inv_blur < 0.1 / 255;
	blur.convertTo(blur, CV_32FC1);

	//计算边缘模糊的均值和比例
	int sum_inv_blur = cv::countNonZero(inv_blur);
	int sum_blur = cv::countNonZero(blur);
	int sum_edge = cv::countNonZero(edge);
	blur_mean = static_cast<float>(sum_inv_blur) / sum_blur;
	blur_ratio = static_cast<float>(sum_blur) / sum_edge;
}

/**         
* 噪点检测 
*   
* Inputs:   
* @param gray_img:  
* @param noise_mean:  
* @param noise_ratio:  
* Return: void    
*/
void compute_noise_IQA(cv::Mat src, float &noise_mean, float &noise_ratio)
{
	//均值滤波去除噪声对边缘检测的影响

	cv::Mat blur_img,gray_img;
	cv::cvtColor(src, gray_img, CV_BGR2GRAY);
	cv::blur(gray_img, blur_img, cv::Size(3, 3));

	//进行竖直方向边缘检测
	cv::Mat grad_h, grad_v;
	cv::Mat kernel_h = cv::Mat::zeros(cv::Size(3, 3), CV_32FC1);
	kernel_h.at<float>(0, 1) = -1;
	kernel_h.at<float>(2, 1) = 1;
	cv::filter2D(gray_img, grad_h, CV_32FC1, kernel_h);
	cv::Mat kernel_v = cv::Mat::zeros(cv::Size(3, 3), CV_32FC1);
	kernel_v.at<float>(1, 0) = -1;
	kernel_v.at<float>(1, 2) = 1;
	cv::filter2D(gray_img, grad_v, CV_32FC1, kernel_v);

	//筛选候选点
	//水平/竖直梯度的均值
	float D_h_mean = .0f, D_v_mean = .0f;
	D_h_mean = static_cast<float>(cv::mean(grad_h)[0]);
	D_v_mean = static_cast<float>(cv::mean(grad_v)[0]);

	//获取候选噪声点
	cv::Mat N_cand = cv::Mat::zeros(gray_img.rows, gray_img.cols, CV_32FC1);
	for (int i = 0; i < gray_img.rows; ++i){
		float *data_h = grad_h.ptr<float>(i);
		float *data_v = grad_v.ptr<float>(i);
		float *data = N_cand.ptr<float>(i);
		for (int j = 0; j < gray_img.cols; ++j){
			if (data_v[j] < D_v_mean && data_h[j] < D_h_mean){
				data[j] = data_v[j]>data_h[j] ? data_v[j] : data_h[j];
			}
		}
	}

	//最终的噪声点
	float N_cand_mean = static_cast<float>(cv::mean(N_cand)[0]);
	cv::Mat mask = (N_cand>N_cand_mean)/255;
	mask.convertTo(mask, CV_32FC1);
	cv::Mat N;
	cv::multiply(N_cand, mask, N);

	//计算噪声的均值和比率
	float sum_noise = static_cast<float>(cv::sum(N)[0]);
	int sum_noise_cnt = cv::countNonZero(N);
	noise_mean = sum_noise / (sum_noise_cnt + 0.0001);
	noise_ratio = static_cast<float>(sum_noise_cnt) / N.total();
}

/**         
* 对模糊和噪声进行无参考图像质量评估  
*   
* Inputs:   
* @param image:  
* Return: double    
*/
double blur_noise_IQA(cv::Mat image)
{
	assert(image.empty());

	cv::Mat gray_img=cv::Mat(image.size(),CV_8UC1);
	if (image.channels() == 3){
		cv::cvtColor(image, gray_img, CV_BGR2GRAY);
	}

	//1、模糊检测
	float blur_mean = 0.f, blur_ratio = 0.f;
	comput_blur_IQA(gray_img, blur_mean, blur_ratio);

	//2、噪声点检测
	float noise_mean = 0.f, noise_ratio = 0.f;
	compute_noise_IQA(gray_img, noise_mean, noise_ratio);

	//3、噪声和模糊的组合
	double result = 1 - (blur_mean + 0.95*blur_ratio + 0.3*noise_mean + 0.75*noise_ratio);
	return result;
}

void testHSV(Mat src_color)
{
	Mat src_hsv;
	cvtColor(src_color, src_hsv, CV_BGR2HSV_FULL);
	//cvtColor(src_color, src_hsv, CV_BGR2HSV);
	vector<Mat> hsv_channels;
	split(src_hsv, hsv_channels);
	Mat H = hsv_channels.at(0);
	Mat S = hsv_channels.at(1);
	Mat V = hsv_channels.at(2);
	imshow("src", src_color);
	imshow("H", H);
	imshow("S", S);
	imshow("V", V);
}

int histaver()
{
	Mat srcImg,grayImg;//声明原始图和灰度度
	srcImg = imread("1.jpg");//载入原始图
	if(!srcImg.data)
	{
		std::cout<<"请确认路径下存在图片";
		return -1;
	}
	imshow("原始图",srcImg);//显示原始图
	cvtColor(srcImg,grayImg,CV_RGB2GRAY);//将rgb图像转化为灰度图
	int rowNumber = grayImg.rows;//得到行
	int colNumber = grayImg.cols;//得到列
	int sumNumber = rowNumber*colNumber;//得到图像整个像素个数
	Mat dstImg(rowNumber,colNumber,CV_8UC1,Scalar(0,0,0));//初始化直方图均衡化后的图
	double hist[256] = {0.00};//直方图
	double dhist[256] = {0.00};//直方图归一化图
	double Dhist[256] = {0.00};//直方图积分图，每一个像素点
	for(int i = 0;i<rowNumber;i++)//遍历原始图像，得到直方图
	{
		uchar* data = grayImg.ptr<uchar>(i);
		for(int j = 0;j<colNumber;j++)
		{
			int temp = data[j];//得到图像像素值
			hist[temp] = hist[temp]+1;//将相应像素值在直方图中加1
		}
	}

	for(int i = 0;i<256;i++)//遍历直方图，得到归一化直方图和积分图
	{       
		dhist[i] = hist[i]/sumNumber;//得到归一化图
		for(int j = 0;j<=i;j++)
		{
			Dhist[i] = Dhist[i] + dhist[j]; //得到积分图
		}
	}


	for(int i = 0;i<rowNumber;i++)//以积分图为查找表得到均衡化后的图
	{
		uchar* data1 = dstImg.ptr<uchar>(i);
		uchar* data2 = grayImg.ptr<uchar>(i);
		for(int j = 0;j<colNumber;j++)
		{
			int temp1 = data2[j]; //查找到原始图相应位置的像素值
			int temp2 = (int)(Dhist[temp1]*255); //在积分图中找到相应像素值的映射值
			data1[j] = temp2;//将映射值赋值给目标图像相应值
		}
	}
	imshow("均衡化后的图",dstImg);
	waitKey(0);
	return 0;
}

void HDetect(Mat& mat)
{
	for (int x = 0; x < mat.cols; x++)
	{
		int ave = 0, count = 0;
		for (int y = 0; y < mat.rows; y++)
		{
			unsigned int data = mat.at<unsigned char>(y, x);
			ave += data;
			count++;
		}
		ave /= count;
		for (int y = 0; y < mat.rows; y++)
		{
			unsigned int data = mat.at<unsigned char>(y, x);
			//平均值作为阈值
			int high, low;
			if (ave>200){high = 0; low = 255;}
			else{high = 255; low = 0; }//ave = ave * 20 / 21;
			if (data>ave){data = high;}
			else{data = low;}
			mat.at<unsigned char>(y, x) = data;
		}
	}
}
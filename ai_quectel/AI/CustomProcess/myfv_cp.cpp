#include "myfv_cp.h"

cv::Mat CP::KJY::findBestImg(cv::Mat& oriMat, structAlgRet &sAlgRet) {
    //初始化
    int nrow = oriMat.rows;
    int ncol = oriMat.cols;
    int nscol = ncol / 3;
    sAlgRet.best_angle = 0;       //最佳角度位置标签
    sAlgRet.fLength = 0.0;
    sAlgRet.fWidth = 0.0;
    sAlgRet.fHight = 0.0;

    //二值化
    //double t1 = static_cast<double>(getTickCount());
    sAlgRet.bwMat = Mat::zeros(nrow, ncol, CV_8UC1);
    MyBinary(oriMat, sAlgRet.bwMat, nrow, ncol);

    //开运算
    Mat matElement = getStructuringElement(MORPH_RECT, Size(5, 5));
    Mat openBwImg = Mat::zeros(nrow, ncol, CV_8UC1);
    morphologyEx(sAlgRet.bwMat, openBwImg, MORPH_OPEN, matElement);

    //裁剪图像
    int nArea1 = 0;               //一个角度下的米粒面积
    int nArea2 = 0;               //一个角度下的米粒面积 
    int nArea3 = 0;               //一个角度下的米粒面积
    Mat bImg1, bImg2, bImg3;
    //CutImage(openBwImg, bImg1, bImg2, bImg3, nArea1, nArea2, nArea3);
    bImg1 = sAlgRet.bwMat(Rect(0, 0, nscol, nrow));
    bImg2 = sAlgRet.bwMat(Rect(nscol, 0, nscol, nrow));
    bImg3 = sAlgRet.bwMat(Rect(2 * nscol, 0, nscol, nrow));
    nArea1 = sum(bImg1)[0] / 255;
    nArea2 = sum(bImg2)[0] / 255;
    nArea3 = sum(bImg3)[0] / 255;
    sAlgRet.nArea = max(nArea1, max(nArea2, nArea3));
    //imwrite("bw.png", mat_bw_img);

    if (nArea1 == 0 || nArea2 == 0 || nArea3 == 0) {
        //为异常图片
        sAlgRet.bErroImg = true;
        return sAlgRet.bwMat;
    }

    //计算形状信息
    double fH1 = 0.0;       //第一个角度长
    double fH2 = 0.0;       //第二个角度长
    double fH3 = 0.0;       //第三个角度长
    double fWHRate = 0.0;
    fWHRate = CalWHRate(bImg1, bImg2, bImg3, nrow, nscol, sAlgRet.fLength, sAlgRet.fWidth, sAlgRet.fHight, fH1, fH2, fH3, sAlgRet.best_angle);

    //获取最佳角度对应的图像(原图的三分之一大小)
    int wStart = (sAlgRet.best_angle - 1) * nscol;
    int hStart = 0;
    sAlgRet.singleMat = oriMat(Rect(wStart, hStart, nscol, nrow));

    return sAlgRet.bwMat;
}

cv::Mat CP::KJY::findBestImg(cv::Mat& oriRGBMat, cv::Mat oriInfraMat, struArithRice sAlgRice, structAlgRetRice &sAlgRetRice) {
    //参数初始化
    int norirow = oriRGBMat.rows;
    int noricol = oriRGBMat.cols;
    int nscol = 128;
    bool bPostErrorNotWhite = sAlgRice.bErrorNotWhite;
    cv::Mat ori_img;
    oriRGBMat.copyTo(ori_img);

    //! 输出参数初始化
    sAlgRetRice.best_angle = 0;                          // 最佳角度位置标签
    sAlgRetRice.bErroImg = false;                        // 异常图片标志
    sAlgRetRice.bPosture = false;                        // 姿态异常
    sAlgRetRice.fEveryRiceVolume = 0.0;                  // 当前米粒的体积 
    sAlgRetRice.nEveryRiceMaxArea = 0;                   // 当前米粒最大面积 
    sAlgRetRice.nEveryRiceAveArea = 0;                   // 当前米粒平均面积 
    sAlgRetRice.fEveryRiceLength = 0.0;                  // 当前米粒的长度 
    sAlgRetRice.fEveryRiceWidth = 0.0;                   // 当前米粒的宽度
    sAlgRetRice.fEveryRiceThickness = 0.0;               // 当前米粒的最小宽度
    sAlgRetRice.fEveryRiceWHRate = 0.0;                  // 当前米粒的长宽比
    sAlgRetRice.nEveryRiceBestArea = 0;                  // 当前米粒最佳角度面积 
    sAlgRetRice.nEveryRiceDegreeArea = 0;                // 

    printf("A2preprocess start 1 ...\n");

    //二值化
    Mat tmp_bw_img = Mat::zeros(norirow, noricol, CV_8UC1);
    //double t1 = static_cast<double>(getTickCount());
    MyBinary(oriRGBMat, tmp_bw_img, norirow, noricol);

    //图像128行判断
    int nrow = 128;
    int ncol = 384;
    Mat oriMat, oriNMat, rgbMat;
    sAlgRetRice.bwMat = Mat::zeros(nrow, ncol, CV_8UC1);
    if(norirow == 256){
        MyImgCut(ori_img, oriInfraMat, tmp_bw_img, oriMat, oriNMat);
        oriMat.copyTo(rgbMat);
        sAlgRetRice.RGBPaddyMat = rgbMat;
        MyBinary(oriMat, sAlgRetRice.bwMat, nrow, ncol);
        sAlgRetRice.RGBMat = oriMat;

    }else{
        ori_img.copyTo(rgbMat);
        oriMat = oriRGBMat;
        oriNMat = oriInfraMat;
        sAlgRetRice.bwMat = tmp_bw_img;
        sAlgRetRice.RGBMat = oriRGBMat;
        sAlgRetRice.RGBPaddyMat = rgbMat;
    }

    //printf("A2preprocess binary ...\n");

    //开运算
    Mat matElement = getStructuringElement(MORPH_RECT, Size(5, 5));
    //Mat openBwImg = Mat::zeros(nrow, ncol, CV_8UC1);
    //morphologyEx(sAlgRetRice.bwMat, openBwImg, MORPH_OPEN, matElement);

    //! 裁剪图像并获得每个角度图像米粒面积
    Mat bImg1, bImg2, bImg3;
    int nArea1 = 0;               //一个角度下的米粒面积
    int nArea2 = 0;               //一个角度下的米粒面积 
    int nArea3 = 0;               //一个角度下的米粒面积
    vector<Point> contours1;
    vector<Point> contours2;
    vector<Point> contours3;
    CutImageNew(sAlgRetRice.bwMat, sAlgRetRice.bImg1, sAlgRetRice.bImg2, sAlgRetRice.bImg3, nArea1, nArea2, nArea3, contours1, contours2, contours3);
    if (nArea1 == 0 || nArea2 == 0 || nArea3 == 0) {
        //为异常图片
        sAlgRetRice.bErroImg = true;
        return sAlgRetRice.bwMat;
    }

    //cv::imwrite("bw.png", sAlgRetRice.bwMat);

    //! 红外图片数据复原
    sAlgRetRice.InfraMat = Mat::zeros(nrow, ncol, CV_8UC1);
    MyTimeShare(oriNMat, sAlgRetRice.bwMat, sAlgRetRice.bImg1, sAlgRetRice.bImg2, sAlgRetRice.bImg3, sAlgRetRice.InfraMat, nrow, ncol);
    //sAlgRetRice.InfraMat = oriNMat;
    //cv::imwrite("Infra.png", sAlgRetRice.InfraMat);

    //! 获取RGN图像
    std::vector<Mat> channels;
    split(rgbMat, channels); // channels[0]=R, channels[1]=G, channels[2]=B
    Mat g_channel = channels[1];
    Mat r_channel = channels[0];

    std::vector<Mat> infra_channels;
    split(sAlgRetRice.InfraMat, infra_channels);

    cv::Mat tmp_rgn = Mat::zeros(nrow, ncol, CV_8UC3);
    sAlgRetRice.RGNMat = Mat::zeros(nrow, ncol, CV_8UC3);
    sAlgRetRice.soloRGNMat = Mat::zeros(128, 128, CV_8UC3);
    std::vector<Mat> merged_channels(3);
    merged_channels[0] = r_channel;
    merged_channels[1] = g_channel;
    merged_channels[2] = infra_channels[1];
    merge(merged_channels, tmp_rgn);
    //cv::cvtColor(tmp_rgn, sAlgRetRice.RGNMat, cv::COLOR_BGR2RGB);
    sAlgRetRice.RGNMat = tmp_rgn;

    printf("A2preprocess cut ...\n");

    //! 面积、体积信息
    sAlgRetRice.nEveryRiceMaxArea = (nArea1 > nArea2) ? nArea1 : nArea2;
    sAlgRetRice.nEveryRiceMaxArea = (sAlgRetRice.nEveryRiceMaxArea > nArea3) ? sAlgRetRice.nEveryRiceMaxArea : nArea3;    //每一粒米的最大面积
    sAlgRetRice.nEveryRiceAveArea = (nArea1 + nArea2 + nArea3) / 3;    //每一粒米的平均面积

    //计算形状信息
    double fH1 = 0.0;       //第一个角度长
    double fH2 = 0.0;       //第二个角度长
    double fH3 = 0.0;       //第三个角度长
    sAlgRetRice.fEveryRiceWHRate = calWHRateNew(nArea1, nArea2, nArea3, contours1, contours2, contours3, nrow, nscol, sAlgRetRice.fEveryRiceLength, sAlgRetRice.fEveryRiceWidth, sAlgRetRice.fEveryRiceThickness, fH1, fH2, fH3, sAlgRetRice.best_angle);
    
    printf("A2preprocess WHRate: ... %f\n", sAlgRetRice.fEveryRiceWHRate);
    cout<<"best_angle = "<<sAlgRetRice.best_angle<<endl;

    //! 判定是否姿态异常
    double min_h = 0.0;
    min_h = (fH1 < fH2) ? fH1 : fH2;
    min_h = (min_h < fH3) ? min_h : fH3;
    if (bPostErrorNotWhite && sAlgRetRice.fEveryRiceLength >= (min_h + 10.0))
    {
        sAlgRetRice.bPosture = true;
    }

    //获取最佳角度对应的图像(原图的三分之一大小)和分割推理的RGB+N图像
    int wStart = (sAlgRetRice.best_angle - 1) * nscol;
    int hStart = 0;

    Mat tmp_NNN_img;
    sAlgRetRice.InfraMat.copyTo(tmp_NNN_img);
    sAlgRetRice.soloRGNMat = sAlgRetRice.RGNMat(Rect(wStart, hStart, nscol, nrow));
    sAlgRetRice.singleMat = oriMat(Rect(wStart, hStart, nscol, nrow));
    Mat singleInfraMat = tmp_NNN_img(Rect(wStart, hStart, nscol, nrow));
    for (int int_i = 0; int_i < nrow; int_i++)
    {
        singleInfraMat.at<Vec3b>(int_i, 0)[0] = singleInfraMat.at<Vec3b>(int_i, 1)[0];
        singleInfraMat.at<Vec3b>(int_i, 0)[1] = singleInfraMat.at<Vec3b>(int_i, 1)[1];
        singleInfraMat.at<Vec3b>(int_i, 0)[2] = singleInfraMat.at<Vec3b>(int_i, 1)[2];
    }

    //cv::imwrite("single.png",sAlgRetRice.singleMat);
    //cv::imwrite("sinfra.png",singleInfraMat);

    sAlgRetRice.segInputMat = Mat(nrow, nscol * 4, CV_8UC3, Scalar::all(0));
    Mat roi_1 = sAlgRetRice.segInputMat(Rect(0, 0, ncol, nrow));
    Mat roi_2 = sAlgRetRice.segInputMat(Rect(ncol, 0, nscol, nrow));
    oriMat.copyTo(roi_1);
    singleInfraMat.copyTo(roi_2);
    
    //cv::imwrite("segoutput.png",sAlgRetRice.segInputMat);
    //cv::cvtColor(sAlgRetRice.singleMat, sAlgRetRice.singleMat, COLOR_RGB2BGR);

    printf("A2preprocess singleMat ...\n");

    //! 最佳角度面积总和
    if (sAlgRetRice.best_angle == 1)
    {
        sAlgRetRice.nEveryRiceBestArea = nArea1;    //最佳角度面积                                                                     
        sAlgRetRice.nEveryRiceDegreeArea = nArea1;
    }
    else
    {
        if (sAlgRetRice.best_angle == 2)
        {
            sAlgRetRice.nEveryRiceBestArea = nArea2;    //最佳角度面积     
            sAlgRetRice.nEveryRiceDegreeArea = nArea2;
        }
        else
        {
            sAlgRetRice.nEveryRiceBestArea = nArea3;    //最佳角度面积  
            sAlgRetRice.nEveryRiceDegreeArea = nArea3;
        }
    }

    //! 输出米样基本信息
    sAlgRetRice.fEveryRiceVolume = 1.0 * sAlgRetRice.fEveryRiceLength * sAlgRetRice.fEveryRiceWidth * sAlgRetRice.fEveryRiceThickness;       //每一粒米的体积
    sAlgRetRice.nEveryRiceMaxArea = (nArea1 > nArea2) ? nArea1 : nArea2;
    sAlgRetRice.nEveryRiceMaxArea = (sAlgRetRice.nEveryRiceMaxArea > nArea3) ? sAlgRetRice.nEveryRiceMaxArea : nArea3;    //每一粒米的最大面积
    sAlgRetRice.nEveryRiceAveArea = (nArea1 + nArea2 + nArea3) / 3;    //每一粒米的平均面积

    return sAlgRetRice.bwMat;
}

/*******************************************************
*Function:   图像二值化
*Input:      mat_rimg         输入源R分量图像
*            mat_gimg         输入源G分量图像
*            mat_bimg         输入源B分量图像
*            int_row,int_col  输入图像的行列
*            nbkthr           输入黑背景阈值
*Output:     mat_bwimg    输出二值图像
*Modify:[ADD] BY ZSC 2022/07/05
*******************************************************/
void CP::KJY::MyBinary(Mat &oriMat, Mat &bwMat, int nrow, int ncol)
{
    //初始化
    int nscol = ncol / 3;
    uchar *uchar_data;
    uchar *uchar_data_r;
    uchar *uchar_data_g;
    uchar *uchar_data_b;
    memset(bwMat.data, 255, nrow * ncol);

    //分割3个通道，并存进3个图像
    Mat rMat, gMat, bMat;
    vector<Mat> channels;
    split(oriMat, channels);
    rMat = channels[0];
    gMat = channels[1];
    bMat = channels[2];

    //判断背景为黑背景还是蓝背景
    int nBackGround = 0;    //0为黑背景；1为蓝背景
    int nb = oriMat.at<Vec3b>(1, 1)[2];
    printf("nb:%d\n", oriMat.at<Vec3b>(1, 1)[2]);
    if (nb > 130)
    {
        printf("lbj \n");
        nBackGround = 1;
    }
    else
    {
        nBackGround = 0;
    }

    for (int int_i = 0; int_i < nrow; int_i++)
    {
        oriMat.at<Vec3b>(int_i, 0)[0] = oriMat.at<Vec3b>(int_i, 1)[0];
        oriMat.at<Vec3b>(int_i, 0)[1] = oriMat.at<Vec3b>(int_i, 1)[1];
        oriMat.at<Vec3b>(int_i, 0)[2] = oriMat.at<Vec3b>(int_i, 1)[2];
        oriMat.at<Vec3b>(int_i, nscol)[0] = oriMat.at<Vec3b>(int_i, nscol + 2)[0];
        oriMat.at<Vec3b>(int_i, nscol)[1] = oriMat.at<Vec3b>(int_i, nscol + 2)[1];
        oriMat.at<Vec3b>(int_i, nscol)[2] = oriMat.at<Vec3b>(int_i, nscol + 2)[2];
        oriMat.at<Vec3b>(int_i, 2 * nscol)[0] = oriMat.at<Vec3b>(int_i, 2 * nscol + 2)[0];
        oriMat.at<Vec3b>(int_i, 2 * nscol)[1] = oriMat.at<Vec3b>(int_i, 2 * nscol + 2)[1];
        oriMat.at<Vec3b>(int_i, 2 * nscol)[2] = oriMat.at<Vec3b>(int_i, 2 * nscol + 2)[2];

        uchar_data = bwMat.ptr<uchar>(int_i);
        uchar_data_r = rMat.ptr<uchar>(int_i);
        uchar_data_g = gMat.ptr<uchar>(int_i);
        uchar_data_b = bMat.ptr<uchar>(int_i);
        for (int int_j = 0; int_j < ncol; int_j++)
        {
            if (int_j == 0 || int_j == nscol || int_j == 2 * nscol)
            {
                uchar_data[int_j] = 0;
            }
            int int_a = uchar_data_r[int_j];
            int int_b = uchar_data_g[int_j];
            int int_c = uchar_data_b[int_j];
            if (nBackGround == 0)
            {
                /*! 黑背景 */
                if ((uchar_data_r[int_j] + uchar_data_g[int_j] + uchar_data_b[int_j]) < 30)
                {
                    uchar_data[int_j] = 0;
                }
            }
            else
            {
                /*! 蓝背景 */
                if (int_c > 70 && (100.0 * int_c / (int_a + int_b + int_c)) > 50.0)
                {
                    uchar_data[int_j] = 0;
                }
            }
        }
    }
}

//
double CP::KJY::CalWHRate(Mat &bImg1, Mat &bImg2, Mat &bImg3, int int_row, int int_col, double &fMaxLength, double &fMaxWidth, double &fMinWidth, double &double_h1, double &double_h2, double &double_h3, int &int_label)
{
    int_label = 0;
    int int_area1 = 0, int_area2 = 0, int_area3 = 0;

    //计算长宽比
    vector<Point> contours1;
    vector<Point> contours2;
    vector<Point> contours3;
    uchar *uchar_label_img_data;
    for (int int_i = 0; int_i < int_row; int_i++)
    {
        uchar_label_img_data = bImg1.ptr<uchar>(int_i);
        for (int int_j = 1; int_j < int_col; int_j++)
        {
            if (uchar_label_img_data[int_j] == 255)
            {
                int_area1++;
                Point point;
                point.x = int_j;
                point.y = int_i;

                contours1.push_back(point);
            }
        }
    }

    for (int int_i = 0; int_i < int_row; int_i++)
    {
        uchar_label_img_data = bImg2.ptr<uchar>(int_i);
        for (int int_j = 1; int_j < int_col; int_j++)
        {
            if (uchar_label_img_data[int_j] == 255)
            {
                int_area2++;
                Point point;
                point.x = int_j;
                point.y = int_i;

                contours2.push_back(point);
            }
        }
    }

    for (int int_i = 0; int_i < int_row; int_i++)
    {
        uchar_label_img_data = bImg3.ptr<uchar>(int_i);
        for (int int_j = 1; int_j < int_col; int_j++)
        {
            if (uchar_label_img_data[int_j] == 255)
            {
                int_area3++;
                Point point;
                point.x = int_j;
                point.y = int_i;

                contours3.push_back(point);
            }
        }
    }

    RotatedRect box1, box2, box3;
    double double_w1 = 0.0, double_w2 = 0.0, double_w3 = 0.0;
    if (contours1.size() > 0) {
        box1 = minAreaRect(Mat(contours1));
        double_h1 = box1.size.height > box1.size.width ? box1.size.height : box1.size.width;
        double_w1 = box1.size.height < box1.size.width ? box1.size.height : box1.size.width;
    }
    if (contours2.size() > 0) {
        box2 = minAreaRect(Mat(contours2));
        double_h2 = box2.size.height > box2.size.width ? box2.size.height : box2.size.width;
        double_w2 = box2.size.height < box2.size.width ? box2.size.height : box2.size.width;
    }
    if (contours3.size() > 0) {
        box3 = minAreaRect(Mat(contours3));
        double_h3 = box3.size.height > box3.size.width ? box3.size.height : box3.size.width;
        double_w3 = box3.size.height < box3.size.width ? box3.size.height : box3.size.width;
    }

    double max_h = 0.0;
    max_h = (double_h1 > double_h2) ? double_h1 : double_h2;
    max_h = (max_h > double_h3) ? max_h : double_h3;

    double max_w = 0.0;
    max_w = (double_w1 > double_w2) ? double_w1 : double_w2;
    max_w = (max_w > double_w3) ? max_w : double_w3;

    double min_w = 0.0;
    min_w = (double_w1 < double_w2) ? double_w1 : double_w2;
    min_w = (min_w < double_w3) ? min_w : double_w3;

    int min_area = 0;
    min_area = (int_area1 < int_area2) ? int_area1 : int_area2;
    min_area = (min_area < int_area3) ? min_area : int_area3;

    int max_area = 0;
    max_area = (int_area1 > int_area2) ? int_area1 : int_area2;
    max_area = (max_area > int_area3) ? max_area : int_area3;

    double min_h = 0.0;
    min_h = (double_h1 < double_h2) ? double_h1 : double_h2;
    min_h = (min_h < double_h3) ? min_h : double_h3;

    if (double_w1 == max_w && double_h1 == max_h && int_area1 == max_area)
    {
        int_label = 1;
    }
    else
    {
        if (double_w2 == max_w && double_h2 == max_h && int_area2 == max_area)
        {
            int_label = 2;
        }
        else
        {
            if (double_w3 == max_w && double_h3 == max_h && int_area3 == max_area)
            {
                int_label = 3;
            }
            else
            {
                if (double_w1 == max_w && int_area1 == max_area)
                {
                    int_label = 1;
                }
                else
                {
                    if (double_w2 == max_w && int_area2 == max_area)
                    {
                        int_label = 2;
                    }
                    else
                    {
                        if (double_w3 == max_w && int_area3 == max_area)
                        {
                            int_label = 3;
                        }
                        else
                        {
                            if (double_w1 == max_w && double_h1 == max_h)
                            {
                                int_label = 1;
                            }
                            else
                            {
                                if (double_w2 == max_w && double_h2 == max_h)
                                {
                                    int_label = 2;
                                }
                                else
                                {
                                    if (double_w3 == max_w && double_h3 == max_h)
                                    {
                                        int_label = 3;
                                    }
                                    else
                                    {
                                        if (double_h1 == max_h && int_area1 == max_area)
                                        {
                                            int_label = 1;
                                        }
                                        else
                                        {
                                            if (double_h2 == max_h && int_area2 == max_area)
                                            {
                                                int_label = 2;
                                            }
                                            else
                                            {
                                                if (double_h3 == max_h && int_area3 == max_area)
                                                {
                                                    int_label = 3;
                                                }
                                                else
                                                {
                                                    if (double_w1 == max_w)
                                                    {
                                                        int_label = 1;
                                                    }
                                                    else
                                                    {
                                                        if (double_w2 == max_w)
                                                        {
                                                            int_label = 2;
                                                        }
                                                        else
                                                        {
                                                            int_label = 3;
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    if (int_label == 1 && max_w == double_w1 && min_area == int_area1)
    {
        if (double_w2 >= double_w3)
        {
            int_label = 2;
        }
        else
        {
            int_label = 3;
        }
    }
    else
    {
        if (int_label == 2 && max_w == double_w2 && min_area == int_area2)
        {
            if (double_w1 >= double_w3)
            {
                int_label = 1;
            }
            else
            {
                int_label = 3;
            }
        }
        else
        {
            if (int_label == 3 && max_w == double_w3 && min_area == int_area3)
            {
                if (double_w1 >= double_w2)
                {
                    int_label = 1;
                }
                else
                {
                    int_label = 2;
                }
            }
        }
    }

    double double_rate = 0.0;
    double_rate = 1.0 * max_h / max_w;

    fMaxLength = max_h;
    fMaxWidth = max_w;
    fMinWidth = min_w;
    return double_rate;
}

/*******************************************************
*Function:   裁剪三个128*128的图像
*Input:
*            mat_ori_img       输入源图像
*Output:
*            mat_img1    输出裁剪后的128*128图像
*            mat_img2    输出裁剪后的128*128图像
*            mat_img3    输出裁剪后的128*128图像
*            int_area1   输出对应图像内米粒面积
*            int_area2   输出对应图像内米粒面积
*            int_area3   输出对应图像内米粒面积
*Modify:[ADD] BY ZSC 2019/08/31
*******************************************************/
void CP::KJY::CutImageNew(Mat &oriImg, Mat &img1, Mat &img2, Mat &img3, int &nArea1, int &nArea2, int &nArea3, vector<Point> &contours1, vector<Point> &contours2, vector<Point> &contours3)
{
    //初始化
    int int_row = oriImg.rows;
    int int_col = oriImg.cols;
    int int_small_col = int_col / 3;

    //分为3个角度处理
    img1 = Mat::zeros(int_row, int_small_col, CV_8UC1);
    img2 = Mat::zeros(int_row, int_small_col, CV_8UC1);
    img3 = Mat::zeros(int_row, int_small_col, CV_8UC1);

    img1 = oriImg(Rect(0, 0, int_small_col, int_row));
    img2 = oriImg(Rect(int_small_col, 0, int_small_col, int_row));
    img3 = oriImg(Rect(2 * int_small_col, 0, int_small_col, int_row));

    //保留最大连通域
    bool multi_flag1 = false;
    bool multi_flag2 = false;
    bool multi_flag3 = false;
    RetainMat(img1, multi_flag1);
    RetainMat(img2, multi_flag2);
    RetainMat(img3, multi_flag3);
    //if(multi_flag1 || multi_flag2 || multi_flag3){
        //multi_flag = true;
    //}
    Mat roi_1 = oriImg(Rect(0, 0, int_small_col, int_row));
    Mat roi_2 = oriImg(Rect(int_small_col, 0, int_small_col, int_row));
    Mat roi_3 = oriImg(Rect(2 * int_small_col, 0, int_small_col, int_row));
    img1.copyTo(roi_1);
    img2.copyTo(roi_2);
    img3.copyTo(roi_3);

    uchar *data;
    uchar *data1;
    uchar *data2;
    uchar *data3;
    //裁剪图像并统计每个角度图像面积
    for (int i = 0; i < int_row; i++)
    {
        data = oriImg.ptr<uchar>(i);
        data1 = img1.ptr<uchar>(i);
        for (int j = 3; j < int_small_col - 2; j++)
        {
            data1[j] = data[j];
            if (data[j] == 255)
            {
                nArea1 = nArea1 + 1;
                Point point;
                point.x = j;
                point.y = i;

                contours1.push_back(point);
            }
        }
    }
    for (int i = 0; i < int_row; i++)
    {
        data = oriImg.ptr<uchar>(i);
        data2 = img2.ptr<uchar>(i);
        for (int j = int_small_col + 3; j < 2 * int_small_col - 2; j++)
        {
            data2[j - int_small_col] = data[j];
            if (data[j] == 255)
            {
                nArea2 = nArea2 + 1;
                Point point;
                point.x = j;
                point.y = i;

                contours2.push_back(point);
            }
        }
    }
    for (int i = 0; i < int_row; i++)
    {
        data = oriImg.ptr<uchar>(i);
        data3 = img3.ptr<uchar>(i);
        for (int j = 2 * int_small_col + 4; j < 3 * int_small_col; j++)
        {
            data3[j - 2 * int_small_col] = data[j];
            if (data[j] == 255)
            {
                nArea3 = nArea3 + 1;
                Point point;
                point.x = j;
                point.y = i;

                contours3.push_back(point);
            }
        }
    }
}

double CP::KJY::calWHRateNew(int int_area1, int int_area2, int int_area3, vector<Point> contours1, vector<Point> contours2, vector<Point> contours3, int int_row, int int_col, double &fMaxLength, double &fMaxWidth, double &fMinWidth, double &double_h1, double &double_h2, double &double_h3, int &int_label)
{
    int_label = 0;

    //计算长宽比
    RotatedRect box1 = minAreaRect(Mat(contours1));
    RotatedRect box2 = minAreaRect(Mat(contours2));
    RotatedRect box3 = minAreaRect(Mat(contours3));
    double_h1 = box1.size.height > box1.size.width ? box1.size.height : box1.size.width;
    double double_w1 = box1.size.height < box1.size.width ? box1.size.height : box1.size.width;
    double_h2 = box2.size.height > box2.size.width ? box2.size.height : box2.size.width;
    double double_w2 = box2.size.height < box2.size.width ? box2.size.height : box2.size.width;
    double_h3 = box3.size.height > box3.size.width ? box3.size.height : box3.size.width;
    double double_w3 = box3.size.height < box3.size.width ? box3.size.height : box3.size.width;

    double max_h = 0.0;
    max_h = (double_h1 > double_h2) ? double_h1 : double_h2;
    max_h = (max_h > double_h3) ? max_h : double_h3;
    double max_w = 0.0;
    max_w = (double_w1 > double_w2) ? double_w1 : double_w2;
    max_w = (max_w > double_w3) ? max_w : double_w3;
    double min_w = 0.0;
    min_w = (double_w1 > double_w2) ? double_w2 : double_w1;
    min_w = (min_w > double_w3) ? double_w3 : min_w;
    int min_area = 0;
    min_area = (int_area1 < int_area2) ? int_area1 : int_area2;
    min_area = (min_area < int_area3) ? min_area : int_area3;
    int max_area = 0;
    max_area = (int_area1 > int_area2) ? int_area1 : int_area2;
    max_area = (max_area > int_area3) ? max_area : int_area3;
    double min_h = 0.0;
    min_h = (double_h1 < double_h2) ? double_h1 : double_h2;
    min_h = (min_h < double_h3) ? min_h : double_h3;

    if (double_w1 == max_w && double_h1 == max_h && int_area1 == max_area)
    {
        int_label = 1;
    }
    else
    {
        if (double_w2 == max_w && double_h2 == max_h && int_area2 == max_area)
        {
            int_label = 2;
        }
        else
        {
            if (double_w3 == max_w && double_h3 == max_h && int_area3 == max_area)
            {
                int_label = 3;
            }
            else
            {
                if (double_w1 == max_w && int_area1 == max_area)
                {
                    int_label = 1;
                }
                else
                {
                    if (double_w2 == max_w && int_area2 == max_area)
                    {
                        int_label = 2;
                    }
                    else
                    {
                        if (double_w3 == max_w && int_area3 == max_area)
                        {
                            int_label = 3;
                        }
                        else
                        {
                            if (double_w1 == max_w && double_h1 == max_h)
                            {
                                int_label = 1;
                            }
                            else
                            {
                                if (double_w2 == max_w && double_h2 == max_h)
                                {
                                    int_label = 2;
                                }
                                else
                                {
                                    if (double_w3 == max_w && double_h3 == max_h)
                                    {
                                        int_label = 3;
                                    }
                                    else
                                    {
                                        if (double_h1 == max_h && int_area1 == max_area)
                                        {
                                            int_label = 1;
                                        }
                                        else
                                        {
                                            if (double_h2 == max_h && int_area2 == max_area)
                                            {
                                                int_label = 2;
                                            }
                                            else
                                            {
                                                if (double_h3 == max_h && int_area3 == max_area)
                                                {
                                                    int_label = 3;
                                                }
                                                else
                                                {
                                                    if (double_w1 == max_w)
                                                    {
                                                        int_label = 1;
                                                    }
                                                    else
                                                    {
                                                        if (double_w2 == max_w)
                                                        {
                                                            int_label = 2;
                                                        }
                                                        else
                                                        {
                                                            int_label = 3;
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    if (int_label == 1 && max_w == double_w1 && min_area == int_area1)
    {
        if (double_w2 >= double_w3)
        {
            int_label = 2;
        }
        else
        {
            int_label = 3;
        }
    }
    else
    {
        if (int_label == 2 && max_w == double_w2 && min_area == int_area2)
        {
            if (double_w1 >= double_w3)
            {
                int_label = 1;
            }
            else
            {
                int_label = 3;
            }
        }
        else
        {
            if (int_label == 3 && max_w == double_w3 && min_area == int_area3)
            {
                if (double_w1 >= double_w2)
                {
                    int_label = 1;
                }
                else
                {
                    int_label = 2;
                }
            }
        }
    }

    double double_rate = 0.0;
    double_rate = 1.0 * max_h / max_w;

    fMaxLength = max_h;
    fMaxWidth = max_w;
    fMinWidth = min_w;
    return double_rate;
}

/*! 红外分时图片处理 */
void CP::KJY::MyTimeShare(Mat &mat_ori_img, Mat &mat_bw_img, Mat &mat_bwimg1, Mat &mat_bwimg2, Mat &mat_bwimg3, Mat &mat_dst_infra_img, int int_row, int int_col)
{
    int int_small_col = int_col / 3;
    int int_small_row = (int_row / 3) + 1;
    //提取分时图像数据（原图1/3大小）
    vector <Mat> vec_channels;
    split(mat_ori_img, vec_channels);
    Mat mat_img = vec_channels[0];
    Mat mat_temp_img = vec_channels[1];

    //二值化
    Mat mat_bwimg = Mat::zeros(int_row, int_col, CV_8UC1);
    memcpy(mat_bwimg.data, mat_bw_img.data, int_row * int_col);

    //裁剪
    Mat mat_img1, mat_img2, mat_img3;
    mat_img1 = mat_img(Rect(0, 0, int_small_col, int_row));
    mat_img2 = mat_img(Rect(int_small_col, 0, int_small_col, int_row));
    mat_img3 = mat_img(Rect(2 * int_small_col, 0, int_small_col, int_row));
    //cv::imwrite("nimg3.png", mat_img3);
    //cv::imwrite("mat_bwimg3.png", mat_bwimg3);

    //提取分时数据
    Mat mat_dst_img1, mat_dst_img2, mat_dst_img3;
    MyTimeSharePic(mat_img1, mat_bwimg1, mat_dst_img1, int_row, int_col);
    MyTimeSharePic(mat_img2, mat_bwimg2, mat_dst_img2, int_row, int_col);
    MyTimeSharePic(mat_img3, mat_bwimg3, mat_dst_img3, int_row, int_col);
    //cv::imwrite("dst3.png", mat_dst_img3);

    //合并数据
    uchar *uchar_data;
    uchar *uchar_data1;
    uchar *uchar_data2;
    uchar *uchar_data3;
    Mat mat_dstimg = Mat::zeros(int_small_row, int_col, CV_8UC1);
    int int_row1 = mat_dst_img1.rows;
    for (int int_i = 0; int_i < int_row1; int_i++)
    {
        uchar_data = mat_dstimg.ptr<uchar>(int_i);
        uchar_data1 = mat_dst_img1.ptr<uchar>(int_i);
        uchar_data2 = mat_dst_img2.ptr<uchar>(int_i);
        uchar_data3 = mat_dst_img3.ptr<uchar>(int_i);
        for (int int_j = 0; int_j < int_col; int_j++)
        {
            if (int_j < int_small_col)
            {
                uchar_data[int_j] = uchar_data1[int_j];
            }
            else
            {
                if (int_j < int_small_col * 2)
                {
                    uchar_data[int_j] = uchar_data2[int_j - int_small_col];
                }
                else
                {
                    uchar_data[int_j] = uchar_data3[int_j - int_small_col * 2];
                }
            }
        }
    }
    //cv::imwrite("dstimg.png", mat_dstimg);

    //插值复原图大小
    Mat mat_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);
    resize(mat_dstimg, mat_dst_img, mat_dst_img.size(), INTER_LINEAR);

    mat_dst_infra_img = Mat::zeros(int_row, int_col, CV_8UC3);
    vector<Mat> channels;
    split(mat_dst_infra_img, channels);
    Mat RImg, GImg, BImg;
    RImg = channels[0];
    GImg = channels[1];
    BImg = channels[2];
    resize(mat_dstimg, RImg, mat_dst_img.size(), INTER_LINEAR);
    resize(mat_dstimg, GImg, mat_dst_img.size(), INTER_LINEAR);
    resize(mat_dstimg, BImg, mat_dst_img.size(), INTER_LINEAR);

    uchar *uchar_temp_data;
    uchar *uchar_bw_data;
    uchar *uchar_r_data;
    uchar *uchar_g_data;
    uchar *uchar_b_data;
    for (int int_i = 0; int_i < int_row; int_i++)
    {
        uchar_temp_data = mat_temp_img.ptr<uchar>(int_i);
        uchar_bw_data = mat_bwimg.ptr<uchar>(int_i);
        uchar_r_data = RImg.ptr<uchar>(int_i);
        uchar_g_data = GImg.ptr<uchar>(int_i);
        uchar_b_data = BImg.ptr<uchar>(int_i);
        for (int int_j = 0; int_j < int_col; int_j++)
        {
            if (uchar_bw_data[int_j] == 0)
            {
                uchar_r_data[int_j] = 0;
                uchar_g_data[int_j] = 0;
                uchar_b_data[int_j] = 0;
            }

            if (int_j == 0 || int_j == int_small_col || int_j == int_small_col * 2)
            {
                uchar_r_data[int_j] = uchar_temp_data[int_j];
                uchar_g_data[int_j] = uchar_temp_data[int_j];
                uchar_b_data[int_j] = uchar_temp_data[int_j];
            }
        }
    }
    merge(channels, mat_dst_infra_img);
}

/*! 红外分时图片裁剪 */
void CP::KJY::MyTimeSharePic(Mat ori_img, Mat mat_bwimg, Mat &mat_dst_img, int int_row, int int_col)
{
    vector <Mat> vec_channels;
    split(ori_img, vec_channels);
    Mat mat_ori_img = vec_channels[0];    

    //初始化
    int int_small_col = int_col / 3;
    int int_small_row = int_row / 3 +1;
    int int_a = 0;
    int int_b = 0;
    int int_c = 0;
    int int_col1 = mat_ori_img.cols;

    uchar *uchar_img1 = new uchar[int_row * int_col1];
    memcpy(uchar_img1, mat_ori_img.data, int_row * int_col1);

    uchar *uchar_bw_img1 = new uchar[int_row * int_col1];
    memcpy(uchar_bw_img1, mat_bwimg.data, int_row * int_col1);

    for (int int_i = 0; int_i < int_row; int_i = int_i + 3)
    {
        for (int int_j = 64; int_j < 65; int_j++)
        {
            int_a = uchar_img1[int_i * int_col1 + int_j];
            int_b = uchar_img1[(int_i + 1) * int_col1 + int_j];

            if (int_i == int_row - 2)
            {
                int_c = int_b;
            }
            else
            {
                int_c = uchar_img1[(int_i + 2) * int_col1 + int_j];
            }

            if (int_a == int_b && int_a == int_c)    //三个相同
            {
                uchar_bw_img1[int_i * int_col1 + 0] = 100;
            }
            else
            {
                if (int_a >= int_b && int_a > int_c)    //a最大
                {
                    uchar_bw_img1[int_i * int_col1 + 0] = 100;
                }
                else
                {
                    if (int_b > int_a && int_b >= int_c)     //b最大
                    {
                        uchar_bw_img1[(int_i + 1) * int_col1 + 0] = 100;
                    }
                    else
                    {
                        if (int_c >= int_a && int_c > int_b)     //c最大
                        {
                            uchar_bw_img1[(int_i + 2) * int_col1 + 0] = 100;
                        }
                    }
                }
            }
        }
    }

    //Mat test_bw_img = Mat::zeros(int_row, int_col1, CV_8UC1);
    //memcpy(test_bw_img.data, uchar_bw_img1, int_row * int_col1);
    //cv::imwrite("bw1.png",test_bw_img);

    //uchar *uchar_dst_img1 = new uchar[43 * 128];
    //memset(uchar_dst_img1, 0, 43 * 128);
    uchar *uchar_dst_img1 = new uchar[int_small_row * int_small_col];
    memset(uchar_dst_img1, 0, int_small_row * int_small_col);
    int int_i1 = 0;
    for (int int_i = 0; int_i < int_row; int_i++)
    {
        for (int int_j = 0; int_j < 1; int_j++)
        {
            if (uchar_bw_img1[int_i * int_col1 + int_j] == 100)
            {
                for (int int_j1 = 0; int_j1 < int_col1; int_j1++)
                {
                    uchar_dst_img1[int_i1 * int_col1 + int_j1] = uchar_img1[int_i * int_col1 + int_j1];
                }
                int_i1 = int_i1 + 1;
            }
        }
    }

    mat_dst_img = Mat::zeros(int_small_row, int_small_col, CV_8UC1);
    memcpy(mat_dst_img.data, uchar_dst_img1, int_small_row * int_small_col);
    //cv::imwrite("matdst1.png",mat_dst_img);

    //释放内存
    delete[]uchar_img1;
    uchar_img1 = NULL;
    delete[]uchar_dst_img1;
    uchar_dst_img1 = NULL;
    delete[]uchar_bw_img1;
    uchar_bw_img1 = NULL;
}

void CP::KJY::RetainMat(Mat &ori_img, bool &multi_flag)
{
    multi_flag = false;
    Mat labels, stats, centroids;
    int num_labels = connectedComponentsWithStats(ori_img, labels, stats, centroids);

    if (num_labels > 2)
    {
        multi_flag = true;
    }

    int max_area = 0;
    std::vector<int> indices_to_remove;
    for (int i = 1; i < num_labels; ++i) {
        if (stats.at<int> (i, CC_STAT_AREA) > max_area){
            max_area = stats.at<int> (i, CC_STAT_AREA);
        }
    }

    for (int i = 1; i < num_labels; ++i) {
        if (stats.at<int> (i, CC_STAT_AREA) < max_area){
            indices_to_remove.push_back(i);
        }
    }

    uchar *ori_data;
    for (int y = 0; y < labels.rows; ++y) {
        ori_data = ori_img.ptr<uchar>(y);
        for (int x = 0; x < labels.cols; ++x) {
            if (find(indices_to_remove.begin(), indices_to_remove.end(), labels.at<int>(y, x)) != indices_to_remove.end()){
                ori_data[x] = 0;
            }
        }
    }
}

/*******************************************************
*Function:   糙米稻谷图像裁剪（256TO128）
*Input:
*            ori_img              输入RGB图像（256*768）
*            infra_img            输入N图像（256*768）
*            bw_img               输入二值图像（256*768）
*Output:
*            out_img1             输出结果图像（128*384）
*            out_img2             输出结果图像（128*384）
*Modify:[ADD] BY ZSC(02622) 2023/09/05
*******************************************************/
void CP::KJY::MyImgCut(Mat ori_img, Mat infra_img, Mat bw_img, Mat &out_rgbimg, Mat &out_nimg)
{
    //初始化
    int int_newrow = 128;
    int int_newcol = 384;
    int int_row = ori_img.rows;
    int int_col = ori_img.cols;
    int int_small_col = int_col / 3;
    int int_row1 = 0, int_col1 = 0;
    int int_row2 = 0, int_col2 = 0;
    int int_row3 = 0, int_col3 = 0;
    int int_area1 = 0, int_area2 = 0, int_area3 = 0;

    //分割3个通道，并存进3个图像
    Mat mat_rimg, mat_gimg, mat_bimg;
    vector<Mat> channels;
    split(ori_img, channels);
    mat_bimg = channels[2];
    mat_gimg = channels[1];
    mat_rimg = channels[0];

    uchar *uchar_bw_data;
    for (int int_i = 0; int_i < int_row; int_i++)
    {
        uchar_bw_data = bw_img.ptr<uchar>(int_i);
        for (int int_j = 0; int_j < int_col; int_j++)
        {
            if (int_j < int_small_col && uchar_bw_data[int_j] == 255){
                int_area1++;
                int_row1 = int_row1 + int_i;
                int_col1 = int_col1 + int_j;
            }else if (int_j <  2 * int_small_col && uchar_bw_data[int_j] == 255){
                int_area2++;
                int_row2 = int_row2 + int_i;
                int_col2 = int_col2 + int_j;
            }else if (int_j < 3 * int_small_col && uchar_bw_data[int_j] == 255) {
                int_area3++;
                int_row3 = int_row3 + int_i;
                int_col3 = int_col3 + int_j;
            }

        }
    }
    //计算重心
    if(int_area1 > 0){
        int_row1 = int_row1 / int_area1;
        int_col1 = int_col1 / int_area1;
    } else {
        int_row1 = int_row/2;
        int_col1 = int_small_col/2;
    }

    if(int_area2 > 0){
        int_row2 = int_row2 / int_area2;
        int_col2 = int_col2 / int_area2 ;
    }else{
        int_row2 = int_row/2;
        int_col2 = int_small_col+int_small_col/2;
    }

    if(int_area3 > 0){
        int_row3 = int_row3 / int_area3;
        int_col3 = int_col3 / int_area3;
    }else{
        int_row3 = int_row/2;
        int_col3 = 2*int_small_col+int_small_col/2;
    }

    int_row1 = max(int_row1 - 63, 0);
    int_col1 = max(int_col1 - 63, 0);
    int_row2 = max(int_row2 - 63, 0);
    int_col2 = max(int_col2 - 63, int_small_col);
    int_row3 = max(int_row3 - 63, 0);
    int_col3 = max(int_col3 - 63, int_small_col*2);

    if (int_row1 + 128 > int_small_col)
    {
        int_row1 = int_small_col - 128;
    }
    if (int_col1 + 128 > int_small_col)
    {
        int_col1 = int_small_col - 128;
    }

    if (int_row2 + 128 > int_small_col)
    {
        int_row2 = int_small_col - 128;
    }
    if (int_col2 + 128 > 2 * int_small_col)
    {
        int_col2 =  2 * int_small_col - 128;
    }

    if (int_row3 + 128 > int_row)
    {
        int_row3 = int_row - 128;
    }
    if (int_col3 + 128 > int_col)
    {
        int_col3 = int_col - 128;
    }
    Mat out_img1, out_img2, out_img3;
    out_img1 = ori_img(Rect(int_col1, int_row1, int_newrow, 128));
    out_img2 = ori_img(Rect(int_col2, int_row2, int_newrow, 128));
    out_img3 = ori_img(Rect(int_col3, int_row3, int_newrow, 128));
    Mat out_nimg1, out_nimg2, out_nimg3;
    out_nimg1 = infra_img(Rect(int_col1, int_row1, int_newrow, 128));
    out_nimg2 = infra_img(Rect(int_col2, int_row2, int_newrow, 128));
    out_nimg3 = infra_img(Rect(int_col3, int_row3, int_newrow, 128));

    for (int i = 0; i < int_newrow; i++)
    {
        out_img1.at<Vec3b>(i, 0)[0] = ori_img.at<Vec3b>(0, 0)[0];
        out_img1.at<Vec3b>(i, 0)[1] = ori_img.at<Vec3b>(0, 0)[1];
        out_img1.at<Vec3b>(i, 0)[2] = i;
        out_nimg1.at<Vec3b>(i, 0)[0] = infra_img.at<Vec3b>(0, 0)[0];
        out_nimg1.at<Vec3b>(i, 0)[1] = infra_img.at<Vec3b>(0, 0)[1];
        out_nimg1.at<Vec3b>(i, 0)[2] = infra_img.at<Vec3b>(0, 0)[2];

        out_img2.at<Vec3b>(i, 0)[0] = ori_img.at<Vec3b>(0, int_small_col)[0];
        out_img2.at<Vec3b>(i, 0)[1] = ori_img.at<Vec3b>(0, int_small_col)[1];
        out_img2.at<Vec3b>(i, 0)[2] = i;
        out_nimg2.at<Vec3b>(i, 0)[0] = infra_img.at<Vec3b>(0, int_small_col)[0];
        out_nimg2.at<Vec3b>(i, 0)[1] = infra_img.at<Vec3b>(0, int_small_col)[1];
        out_nimg2.at<Vec3b>(i, 0)[2] = infra_img.at<Vec3b>(0, int_small_col)[2];

        out_img3.at<Vec3b>(i, 0)[0] = ori_img.at<Vec3b>(0, int_small_col * 2)[0];
        out_img3.at<Vec3b>(i, 0)[1] = ori_img.at<Vec3b>(0, int_small_col * 2)[1];
        out_img3.at<Vec3b>(i, 0)[2] = i;
        out_nimg3.at<Vec3b>(i, 0)[0] = infra_img.at<Vec3b>(0, int_small_col * 2)[0];
        out_nimg3.at<Vec3b>(i, 0)[1] = infra_img.at<Vec3b>(0, int_small_col * 2)[1];
        out_nimg3.at<Vec3b>(i, 0)[2] = infra_img.at<Vec3b>(0, int_small_col * 2)[2];
    }

    //合并输出
    out_rgbimg = Mat::zeros(int_newrow, int_newcol, CV_8UC3);
    out_nimg = Mat::zeros(int_newrow, int_newcol, CV_8UC3);
    Mat roi_1 = out_rgbimg(Rect(0, 0, 128, int_newrow));
    Mat roi_2 = out_rgbimg(Rect(128, 0, 128, int_newrow));
    Mat roi_3 = out_rgbimg(Rect(256, 0, 128, int_newrow));
    out_img1.copyTo(roi_1);
    out_img2.copyTo(roi_2);
    out_img3.copyTo(roi_3);

    Mat nroi_1 = out_nimg(Rect(0, 0, 128, int_newrow));
    Mat nroi_2 = out_nimg(Rect(128, 0, 128, int_newrow));
    Mat nroi_3 = out_nimg(Rect(256, 0, 128, int_newrow));
    out_nimg1.copyTo(nroi_1);
    out_nimg2.copyTo(nroi_2);
    out_nimg3.copyTo(nroi_3);

}

#include "AI.h"
#include "myfvb1cm.h"
#include <algorithm>
#include <iostream>

using namespace cv;
using namespace std;

void ScreenCustom::MyfvB1Cm::getB1AreaLength(cv::Mat& inputMat, std::vector<BBox>& bbox, std::vector<BBox>& by_bbox, float yellow_color_thr, float yellow_s_thr, B1_MATERIAL_TYPE material,
    std::vector <std::vector <float>>& m_LenData, int *result_np)
{
    //初始化参数
    double z_len = 0;    // 整米总长度
    int z_num = 0;       // 整米总粒数
    int int_zm_area = 0; // 整米总面积
    double s_len = 0;    // 碎米总长度
    int s_num = 0;       // 碎米总粒数
    int int_sm_area = 0; // 碎米总面积
    int tm_area = 0;     // 计算白度的像素数
    float tmp_v = 0;     // 计算白度的白度值和
    int yellow_s = 0;    // 物料黄色区域面积
    int all_area = 0;    // 所有米类面积
    int white_area = 0;  // 白米面积
    int nby_num = 0;     // 爆腰米数量
    int nby_area = 0;    // 爆腰米面积

    //分离三通道
    std::vector <cv::Mat> vec_channels;
    cv::Mat mat_rimg, mat_gimg, mat_bimg;
    split(inputMat, vec_channels);
    mat_bimg = vec_channels[2];
    mat_gimg = vec_channels[1];
    mat_rimg = vec_channels[0];
    uchar *rdata;
    uchar *gdata;
    uchar *bdata;

    //uchar *img_data;
    int nrow = inputMat.rows;
    int ncol = inputMat.cols;

    //统计爆腰米数据
    for (int i = 0; i < by_bbox.size(); i++)
    {
        if (by_bbox[i].label == 0) {    //为爆腰米
            nby_num++;

            //
            int nx_r = fmax(0, by_bbox[i].cx - 0.5 * by_bbox[i].bw);
            int ny_r = fmax(0, by_bbox[i].cy - 0.5 * by_bbox[i].bh);
            int nx_l = fmin(ncol, by_bbox[i].cx + 0.5 * by_bbox[i].bw);
            int ny_l = fmin(nrow, by_bbox[i].cy + 0.5 * by_bbox[i].bh);

            for (int s_i = ny_r; s_i < ny_l; s_i++)
            {
                rdata = mat_rimg.ptr<uchar>(s_i);
                gdata = mat_gimg.ptr<uchar>(s_i);
                bdata = mat_bimg.ptr<uchar>(s_i);
                for (int s_j = nx_r; s_j < nx_l; s_j++)
                {
                    int r = rdata[s_j];
                    int g = gdata[s_j];
                    int b = bdata[s_j];
                    if (1.0 * b / (r + g + b) < 0.7) {
                        nby_area++;
                    }
                }
            }
        }
    }

    if (MATERIAL_BROWN == material)    // 糙米段后处理
    {
        for (int i = 0; i < bbox.size(); i++)
        {
            int int_tmp_zm = 0;    //单个整米的面积
            int int_tmp_sm = 0;    //单个碎米的面积

            int nx_r = fmax(0, bbox[i].cx - 0.5 * bbox[i].bw);
            int ny_r = fmax(0, bbox[i].cy - 0.5 * bbox[i].bh);
            int nx_l = fmin(ncol, bbox[i].cx + 0.5 * bbox[i].bw);
            int ny_l = fmin(nrow, bbox[i].cy + 0.5 * bbox[i].bh);

            // dg,zt,zh,zl,st,sh,sl,zz,dp标签顺序
            if (bbox[i].label == 8) {    
                result_np[bbox[i].label]++;//稻皮算杂质
            }
            else {
                result_np[bbox[i].label + 1]++;
            }
            // 计算整米米粒长度（对角线）
            if (bbox[i].label == 1 || bbox[i].label == 2 || bbox[i].label == 3)
            {
                z_len += sqrt(pow(bbox[i].bw, 2) + pow(bbox[i].bh, 2));
                z_num++;

                for (int s_i = ny_r; s_i < ny_l; s_i++)
                {
                    rdata = mat_rimg.ptr<uchar>(s_i);
                    gdata = mat_gimg.ptr<uchar>(s_i);
                    bdata = mat_bimg.ptr<uchar>(s_i);
                    for (int s_j = nx_r; s_j < nx_l; s_j++)
                    {
                        int r = rdata[s_j];
                        int g = gdata[s_j];
                        int b = bdata[s_j];
                        //float r = float(img_data[(s_i*ncol + s_j) * 3]);
                        //float g = float(img_data[(s_i*ncol + s_j) * 3] + 1);
                        //float b = float(img_data[(s_i*ncol + s_j) * 3] + 2);
                        if (1.0 * b / (r + g + b) < 0.7) {
                            int_tmp_zm++;
                        }
                    }
                }
            }
            // 计算碎米米米粒长度（对角线）
            if (bbox[i].label == 4 || bbox[i].label == 5 || bbox[i].label == 6)
            {
                s_len += sqrt(pow(bbox[i].bw, 2) + pow(bbox[i].bh, 2));
                s_num++;
                for (int s_i = ny_r; s_i < ny_l; s_i++)
                {
                    rdata = mat_rimg.ptr<uchar>(s_i);
                    gdata = mat_gimg.ptr<uchar>(s_i);
                    bdata = mat_bimg.ptr<uchar>(s_i);
                    for (int s_j = nx_r; s_j < nx_l; s_j++)
                    {
                        int r = rdata[s_j];
                        int g = gdata[s_j];
                        int b = bdata[s_j];
                        //float r = float(img_data[(s_i*ncol + s_j) * 3]);
                        //float g = float(img_data[(s_i*ncol + s_j) * 3] + 1);
                        //float b = float(img_data[(s_i*ncol + s_j) * 3] + 2);
                        if (1.0 * b / (r + g + b) < 0.7) {
                            int_tmp_sm++;
                        }
                    }
                }
            }
            //计算整米总面积
            int_zm_area = int_zm_area + int_tmp_zm;
            int_sm_area = int_sm_area + int_tmp_sm;
        }

    }
    else if (MATERIAL_RICE == material)    // 抛光色选段后处理
    {
        for (int i = 0; i < bbox.size(); i++)
        {
            // tm,sm,bm （B1大米标签顺序：透明米0，碎米1，白米2，碎白米3）
            int tmp_s = 0;  // 物料面积
            int tmp_yellow_s = 0;  // 物料黄色区域

            int nx_r = fmax(0, bbox[i].cx - 0.5 * bbox[i].bw);
            int ny_r = fmax(0, bbox[i].cy - 0.5 * bbox[i].bh);
            int nx_l = fmin(ncol, bbox[i].cx + 0.5 * bbox[i].bw);
            int ny_l = fmin(nrow, bbox[i].cy + 0.5 * bbox[i].bh);

            //判断是否满足黄米判断条件
            result_np[bbox[i].label + 1]++;
            for (int s_i = ny_r; s_i < ny_l; s_i++)
            {
                rdata = mat_rimg.ptr<uchar>(s_i);
                gdata = mat_gimg.ptr<uchar>(s_i);
                bdata = mat_bimg.ptr<uchar>(s_i);
                for (int s_j = nx_r; s_j < nx_l; s_j++)
                {
                    int r = rdata[s_j];
                    int g = gdata[s_j];
                    int b = bdata[s_j];
                    //float r = float(img_data[(s_i*ncol + s_j) * 3]);
                    //float g = float(img_data[(s_i*ncol + s_j) * 3] + 1);
                    //float b = float(img_data[(s_i*ncol + s_j) * 3] + 2);
                    if (1.0 * b / (r + g + b) < 0.7)
                    {
                        // 物料面积
                        tmp_s++;
                        if ((1.0 * r / (r + g)) > yellow_color_thr &&  bbox[i].label != 2 && bbox[i].label != 3)
                        {
                            // 黄米面积
                            tmp_yellow_s++;
                        }

                        //只在透明米中计算白度
                        if (bbox[i].label == 0)
                        {
                            // 白度总和
                            tm_area++;
                            tmp_v += fmax(fmax(b, r), g);
                        }
                    }
                }
            }
            if (1.0 * tmp_yellow_s / tmp_s > yellow_s_thr)//黄米判断条件
            {
                yellow_s += tmp_s;
            }

            // 计算整米米粒面积和长度（对角线）
            if (bbox[i].label == 0 || bbox[i].label == 2)
            {
                //float fLen = (double(bbox[i].x1) - double(bbox[i].x2))*(double(bbox[i].y1) - double(bbox[i].y2));
                float fLen = sqrt(pow(bbox[i].bw, 2) + pow(bbox[i].bh, 2));
                m_LenData[0].push_back(fLen);
                z_len += tmp_s;
                z_num++;
            }
            // 计算碎米米米粒面积和长度（对角线）
            if (bbox[i].label == 1 || bbox[i].label == 3)
            {
                //float fLen = (double(bbox[i].x1) - double(bbox[i].x2))*(double(bbox[i].y1) - double(bbox[i].y2));
                float fLen = sqrt(pow(bbox[i].bw, 2) + pow(bbox[i].bh, 2));
                m_LenData[1].push_back(fLen);
                m_LenData[2].push_back(tmp_s);
                s_len += tmp_s;
                s_num++;

                //原按面积对碎米分级
                //if (tmp_s < suimi_small_thr)
                //{
                //    // 小碎
                //    s_small_area += tmp_s;
                //}
                //else {
                //    if (tmp_s > suimi_big_thr)
                //    {
                //        // 大碎
                //        s_big_area += tmp_s;
                //    }
                //    else
                //    {
                //        // 中碎
                //        s_mid_area += tmp_s;
                //    }
                //}
            }
            // 计算所有米粒面积
            //all_area+=(double(bbox.x1)-double(bbox.x2))*(double(bbox.y1)-double(bbox.y2));
            all_area += tmp_s;
            // 计算白米米粒面积
            if (bbox[i].label == 2 || bbox[i].label == 3)
            {
                //white_area+=(double(bbox.x1)-double(bbox.x2))*(double(bbox.y1)-double(bbox.y2));
                white_area += tmp_s;
            }
        }
    }

    //! 糙米段统计计算
    if (MATERIAL_BROWN == material) {
        //    // 计算脱壳率
        //    double z_len_mean = z_len/double(picked_size);
        //    result_np[9] = 1-(result_np[1])/(result_np[2]+result_np[3]+result_np[4]+s_len/z_len_mean+result_np[1]);
        //
        //    // 计算碎糙率
        //    result_np[10] = (s_len/z_len_mean)/(result_np[2]+result_np[3]+result_np[4]+s_len/z_len_mean);

        // 统计整米总面积
        result_np[0] = int_zm_area;
        // 统计整米总长度
        result_np[9] = z_len;
#if 1
        // 统计碎米总面积
        result_np[10] = int_sm_area;
#endif

#if 0
        // 统计碎米总个数
        result_np[10] = s_num;
#endif
        // 统计碎米总长度
        result_np[11] = s_len;
        // 统计整米总粒数
        result_np[12] = z_num;
        // 统计爆腰米总数
        result_np[13] = nby_num;
        //
        result_np[14] = nby_area;
    }
    //! 抛光段统计计算
    else if (MATERIAL_RICE == material) {
        // 总个数
        result_np[0] = bbox.size();
        // 统计整米总面积
        result_np[4] = z_len;
        // 统计碎米总面积
        result_np[5] = s_len;

        if (tm_area > 0) {
            // 统计米粒白度均值
            result_np[6] = tmp_v / tm_area;
        }
        else {
            result_np[6] = 0;
        }

        if (all_area > 0) {
            // 统计黄米面积占比
            result_np[7] = yellow_s /*/ all_area*/;
        }
        else {
            result_np[7] = 0;
        }

        // 统计所有米总面积
        result_np[8] = all_area;
        // 统计白米总面积
        result_np[9] = white_area;
        //// 统计小碎米总面积
        //result_np[10] = s_small_area;
        //// 统计中碎米总面积
        //result_np[11] = s_mid_area;
        //// 统计大碎米总面积
        //result_np[12] = s_big_area;
        // 统计爆腰米总数
        result_np[13] = nby_num;
        //
        result_np[14] = nby_area;
    }
}

void ScreenCustom::MyfvB1Cm::getSimulatinResult(cv::Mat input_img, cv::Mat &input_img_by, std::vector<BBox> &detect_outputs, B1_MATERIAL_TYPE material, cv::Mat &out_img, std::vector<cv::Mat> &vec_out_img, std::vector<int> &vec_label,
                                                float yellow_color_thr, float yellow_s_thr)
{
    if(MATERIAL_RICE == material)
        IsYellowRice(input_img, detect_outputs, yellow_color_thr, yellow_s_thr);

    //初始化
    int ntmp_row = 96;
    int ntmp_col = 96;

    int x1, y1, x2, y2;
    int new_x, new_y;
    for (int int_i = 0; int_i < detect_outputs.size(); int_i++)
    {
//        Mat tmp_img(ntmp_row, ntmp_col, CV_8UC3, Scalar(255, 22, 14));
//        Mat tmp_img(ntmp_row, ntmp_col, CV_8UC3, Scalar(21, 23, 251));
        x1 = detect_outputs[int_i].cx - detect_outputs[int_i].bw/2;
        y1 = detect_outputs[int_i].cy - detect_outputs[int_i].bh/2;
        x2 = x1 + detect_outputs[int_i].bw-1;
        y2 = y1 + detect_outputs[int_i].bh-1;

        x1 = max(x1, 0);
        y1 = max(y1, 0);

        x2 = min(x2, input_img.cols-1);
        y2 = min(y2, input_img.rows-1);

        int width = x2 - x1+1;
        int height = y2 - y1+1;

        //            printf("i:%d,x1,y1,x2,y2:(%d,%d) (%d,%d), w:%d, h:%d\n",int_i+1,x1,y1,x2,y2,width,height);
        //            fflush(0);

        //Draw a rectangle displaying the bounding box
        //rectangle(input_img, Point(x1, y1), Point(x2, y2), Scalar(255, 0, 0), 1);
        //Get the label for the class name and its confidence
        //cout<<"fz_label = "<<detect_outputs[int_i].label<<endl;

//        int width = detect_outputs[int_i].bw;
//        int height = detect_outputs[int_i].bh;

        if(width > 96){
            printf("width too big:%d\n", width);
            fflush(0);
        }

        if(height > 96){
            printf("height too big:%d\n", height);
            fflush(0);
        }

        width = min(width, 95);
        height = min(height, 95);

        string label;
        if (MATERIAL_BROWN == material)    // dg,zt,zh,zl,st,sh,sl,zz,dp标签顺序
        {
            vector<string> labelVct = {"dg",   //黄色
                                        "zt",   //橙色
                                        "zh",   //红色
                                        "zl",   //绿色
                                        "st",   //白色
                                        "sh",   //深红色
                                        "sl",   //青绿色
                                        "zz",   //黑色
                                        "dp",    //土色
                                        "by"
                                       };

            int tmplabel = detect_outputs[int_i].label;
            if(tmplabel >= 0 && tmplabel <=9){
                label = labelVct[tmplabel];
                 //putText(input_img, label, Point(x1 + width / 2, y1 + height / 2), 0, 1, Scalar(0, 0, 255), 1);
                vec_label.push_back(tmplabel+1);
                Mat mask_img, roi_img;
                if (width > 95)
                {
                    width = ntmp_col - 1;
                }
                if (height > 95)
                {
                    height = ntmp_row - 1;
                }
                Mat tmp_img;
                if(tmplabel <= 8){
                    mask_img = input_img(Rect(x1, y1, width, height));
                    tmp_img = Mat(ntmp_row, ntmp_col, CV_8UC3, Scalar(21, 23, 251));
                }else{
                    mask_img = input_img_by(Rect(x1, y1, width, height));
                    tmp_img = Mat(ntmp_row, ntmp_col, CV_8UC3, Scalar(0, 0, 0));
                }

//                new_x = detect_outputs[int_i].cx-x1;
//                new_y = detect_outputs[int_i].cy-y1;

                cv::Mat max_img;
                mask_img.copyTo(max_img);
                getRice(mask_img, height, width, max_img, 9 == tmplabel);

                roi_img = tmp_img(Rect(48-width/2, 48-height/2, width, height));

                max_img.copyTo(roi_img, max_img/*mask_img*/);
                vec_out_img.push_back(tmp_img);
            }

        }
        else if (MATERIAL_RICE == material)    // tm,sm,bm
        {
            vector<string> labelVct = {"tm",    //黄色
                                        "sm",    //橙色
                                        "bm",    //红色
                                        "zl"
                                       };
            int tmplabel = detect_outputs[int_i].label;

            if((tmplabel >= 0 && tmplabel <=4) || (9 == tmplabel)){
//                label = labelVct[tmplabel];
                //putText(input_img, label, Point(x1 + width / 2, y1 + height / 2), 0, 1, Scalar(0, 255, 255), 1);
                Mat mask_img, roi_img;
                if (width > 95)
                {
                    width = ntmp_col - 1;
                }
                if (height > 95)
                {
                    height = ntmp_row - 1;
                }

                Mat tmp_img;
                if(tmplabel <= 4){
                    mask_img = input_img(Rect(x1, y1, width, height));
                    tmp_img = Mat(ntmp_row, ntmp_col, CV_8UC3, Scalar(21, 23, 251));
                }else{
                    mask_img = input_img_by(Rect(x1, y1, width, height));
                    tmp_img = Mat(ntmp_row, ntmp_col, CV_8UC3, Scalar(0, 0, 0));
                }

//                new_x = detect_outputs[int_i].cx-x1;
//                new_y = detect_outputs[int_i].cy-y1;

                cv::Mat max_img;
                mask_img.copyTo(max_img);
                getRice(mask_img, height, width, max_img, 9 == tmplabel);

                roi_img = tmp_img(Rect(48-width/2, 48-height/2, width, height));

                max_img.copyTo(roi_img, max_img/*mask_img*/);
                vec_out_img.push_back(tmp_img);
                vec_label.push_back(tmplabel+1);
            }
        }
        //string label = format("%d", detect_outputs[int_i].label);
        //putText(input_img, label, Point(x1 + width / 2, y1 + height / 2), 0, 3, Scalar(0, 255, 0), 1);
    }

    out_img = input_img;
    //cvtColor(input_img, out_img, COLOR_RGB2BGR);
}

void ScreenCustom::MyfvB1Cm::getRice(cv::Mat& image, int x, int y, cv::Mat& outimg, bool bBy/*=false*/)
{
    int col = image.cols;
    int row = image.rows;

    uchar *imgData = new uchar[col*row];
    memset(imgData, 0, sizeof(uchar)*col*row);

    cv::Mat src_mat = cv::Mat::zeros(row, col, CV_8UC1);
    cv::Mat des_mat = cv::Mat::zeros(row, col, CV_8UC1);

    int r, g, b;
    uchar *uchar_data_r;
    uchar *uchar_data_g;
    uchar *uchar_data_b;

    //分割3个通道，并存进3个图像
    Mat mat_rimg, mat_gimg, mat_bimg;

    vector<Mat> channels;
    split(image, channels);
    mat_rimg = channels[0];
    mat_gimg = channels[1];
    mat_bimg = channels[2];

    for(int i = 0; i < row; i++){
        uchar_data_r = mat_rimg.ptr<uchar>(i);
        uchar_data_g = mat_gimg.ptr<uchar>(i);
        uchar_data_b = mat_bimg.ptr<uchar>(i);

        for(int j = 0; j < col; j++){
            r = uchar_data_r[j];
            g = uchar_data_g[j];
            b = uchar_data_b[j];

            int total = r + b + g;
            if(bBy){
                if(total > 10)
                    imgData[i*col+j] = 1;
            } else {
                if (total != 0) {
                    float tmp =(float)b/total;
                    if (tmp < 0.7) {
                        imgData[i*col+j] = 255;
                    }
                }
            }
        }
    }

    memcpy(src_mat.data, imgData, sizeof(uchar)*col*row);
    //int conn_num = cv::connectedComponents(src_mat, des_mat, 8);
    delete[]imgData;

    //腐蚀
    Mat mat_element = getStructuringElement(MORPH_RECT, Size(3, 3));
    morphologyEx(src_mat, src_mat, MORPH_ERODE, mat_element);

    //保留最大连通域
    Mat max_img;
    RetainMaxConnectted(src_mat, row, col, max_img);
    morphologyEx(max_img, max_img, MORPH_DILATE, mat_element);

    uchar *max_data;
    for(int i = 0; i < row; i++){
        max_data = max_img.ptr<uchar>(i);
        for(int j = 0; j < col; j++){
            if (max_data[j] != 255){
                if(!bBy){
                    outimg.at<Vec3b>(i,j)[0] = 5;
                    outimg.at<Vec3b>(i,j)[1] = 5;
                    outimg.at<Vec3b>(i,j)[2] = 255;
                } else {
                    outimg.at<Vec3b>(i,j)[0] = 0;
                    outimg.at<Vec3b>(i,j)[1] = 0;
                    outimg.at<Vec3b>(i,j)[2] = 0;
                }
            }
        }
    }
}

/*******************************************************
*Function:   保留最大连通域
*Input:
*            ori_img              输入的二值图像(0, 255两个值)
*            int_row,int_col      输入图像的行列
*Output:
*            out_img              最大连通域图像
*Modify:     BY ZhuShangcheng 2023/06/07
*******************************************************/
void ScreenCustom::MyfvB1Cm::RetainMaxConnectted(Mat &ori_img, int nrow, int ncol, Mat &out_img)
{
    // 定义变量
    Mat tmp_img;
    Mat labels_img;
    ori_img.copyTo(tmp_img);

    // 标记连通域
    int n_comps = connectedComponents(tmp_img, labels_img, 8, CV_16U);
    vector<int> historgram_of_labels;
    for (int i = 0; i < n_comps; i++)
    {
        historgram_of_labels.push_back(0);//初始化labels的个数为0
    }

    for (int i = 0; i < nrow; i++)
    {
        for (int j = 0; j < ncol; j++)
        {
            historgram_of_labels.at(labels_img.at<unsigned short>(i, j)) += 1;
        }
    }
    historgram_of_labels.at(0) = 0;//背景的labels个数置为0

                                   // 计算最大连通域索引
    int maxinum = 0;
    int max_idx = 0;
    for (int i = 0; i < n_comps; i++)
    {
        if (historgram_of_labels.at(i) > maxinum)
        {
            maxinum = historgram_of_labels.at(i);
            max_idx = i;
        }
    }

    // 保留最大连通域
    for (int i = 0; i < nrow; i++)
    {
        for (int j = 0; j < ncol; j++)
        {
            if (labels_img.at<unsigned short>(i, j) == max_idx)
            {
                labels_img.at<unsigned short>(i, j) = 255;
            }
            else
            {
                labels_img.at<unsigned short>(i, j) = 0;
            }
        }
    }

    labels_img.convertTo(out_img, CV_8U);
}

void ScreenCustom::MyfvB1Cm::IsYellowRice(cv::Mat inputMat, std::vector<BBox> &bbox, float yellow_color_thr, float yellow_s_thr)
{
    //分离三通道
    std::vector <cv::Mat> vec_channels;
    cv::Mat mat_rimg, mat_gimg, mat_bimg;
    split(inputMat, vec_channels);
    mat_bimg = vec_channels[2];
    mat_gimg = vec_channels[1];
    mat_rimg = vec_channels[0];
    uchar *rdata;
    uchar *gdata;
    uchar *bdata;

    //uchar *img_data;
    int nrow = inputMat.rows;
    int ncol = inputMat.cols;

    for (int i = 0; i < bbox.size(); i++)
    {
        int tmplabel = bbox[i].label;
        if(9 == tmplabel || 2 == tmplabel || 3 == tmplabel){
            continue;
        }
        // tm,sm,bm （B1大米标签顺序：透明米0，碎米1，白米2，碎白米3）
        int tmp_s = 0;  // 物料面积
        int tmp_yellow_s = 0;  // 物料黄色区域

        int nx_r = fmax(0, bbox[i].cx - 0.5 * bbox[i].bw);
        int ny_r = fmax(0, bbox[i].cy - 0.5 * bbox[i].bh);
        int nx_l = fmin(ncol, bbox[i].cx + 0.5 * bbox[i].bw);
        int ny_l = fmin(nrow, bbox[i].cy + 0.5 * bbox[i].bh);

        //判断是否满足黄米判断条件
        for (int s_i = ny_r; s_i < ny_l; s_i++)
        {
            rdata = mat_rimg.ptr<uchar>(s_i);
            gdata = mat_gimg.ptr<uchar>(s_i);
            bdata = mat_bimg.ptr<uchar>(s_i);
            for (int s_j = nx_r; s_j < nx_l; s_j++)
            {
                int r = rdata[s_j];
                int g = gdata[s_j];
                int b = bdata[s_j];
                //float r = float(img_data[(s_i*ncol + s_j) * 3]);
                //float g = float(img_data[(s_i*ncol + s_j) * 3] + 1);
                //float b = float(img_data[(s_i*ncol + s_j) * 3] + 2);
                if (1.0 * b / (r + g + b) < 0.7)
                {
                    // 物料面积
                    tmp_s++;
                    if ((1.0 * r / (r + g)) > yellow_color_thr)
                    {
                        // 黄米面积
                        tmp_yellow_s++;
                    }
                }
            }
        }
        if (1.0 * tmp_yellow_s / tmp_s > yellow_s_thr)//黄米判断条件
        {
             bbox[i].label = 4;
        }
    }
}

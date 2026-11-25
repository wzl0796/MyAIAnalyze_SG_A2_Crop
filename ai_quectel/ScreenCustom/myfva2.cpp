#include "../AI.h"
#include "myfva2.h"
#include <algorithm>
#include <iostream>

using namespace cv;
using namespace std;

namespace {
const BBox* getMaxScoreBox(const std::vector<BBox>& vecBoxes) {
    if (vecBoxes.empty()) {
        return nullptr;
    }
    return &(*std::max_element(
            vecBoxes.begin(), vecBoxes.end(),
            [](const BBox& a, const BBox& b) {
                return a.prob < b.prob;
            }));
}
}

/*******************************************************
*Function:   分类结果处理
*Input:
*            vecPaddyBoxes       分类结果
*            sAlgRetRice         输入参数
*Output:
*            sAlgRet             输出参数
*Modify:[ADD] BY 02622(zsc) 2026/09/11
*******************************************************/
int ScreenCustom::MyfvA2::getGenericClsResult(std::vector<BBox> &vecBoxes){

    //分类结果，根据labels文件读取，取得分最高的类别
    const BBox* pBest = getMaxScoreBox(vecBoxes);
    int intLabel = pBest ? pBest->label : -1;
    printf("varity: %d\n", intLabel);

    return intLabel;
}

/*******************************************************
*Function:   A2分析仪稻谷分类结果处理
*Input:
*            vecBoxes            分类结果
*Output:
*            sAlgRet             输出参数
*Modify:[ADD] BY 02622(zsc) 2025/11/04
*******************************************************/
void ScreenCustom::MyfvA2::getDomesticPaddyClsResult(const cv::Mat& paddyImage, std::vector<BBox> detect_outputs, structAlgRetRice sAlgRetRice, struArithBrown sAlgRice, structAlgRet &sAlgRet){
    //! 输入参数初始化
    double  fBlackPaddyThr = (100.0 - sAlgRice.fBlackPaddyThr) / 100.0;          // 黑稻谷阈值 90
    double  fBlackSpotPaddyThr = (100.0 - sAlgRice.fBlackSpotPaddy) / 100.0;     // 黑斑带骨阈值 90
    double  fMoldyPaddytThr = (100.0 - sAlgRice.fMoldyPaddytThr) / 100.0;        // 霉粒阈值 90
    double  fBaoYaThr = (100.0 - sAlgRice.fBaoYaThr) / 100.0;                    // 爆芽阈值 90
    double  fZhongYaThr = (100.0 - sAlgRice.fZhongYaThr) / 100.0;                // 中芽阈值 90
    double  fChangYaThr = (100.0 - sAlgRice.fChangYaThr) / 100.0;                // 长芽阈值 90
    double  fdeepGreenColorThrershed = 1.0 * sAlgRice.fDeepGreenPaddy;          // 青谷阈值 90
    double  fBrownRiceThr = (100.0 - sAlgRice.fBrownThr) / 100.0;                // 糙米阈值 90
    double  fImmatureThr = (100.0 - sAlgRice.fImmature) / 100.0;                 // 瘪壳阈值 90
    double  fContaminantThr = (100.0 - sAlgRice.fContaminantThr) / 100.0;        // 杂质阈值 90
    double  fErroImgThr = (100.0 - sAlgRice.fErroImgThr) / 100.0;                // 异常阈值 90
    double  fSpiralPaddyThr = (100.0 - sAlgRice.fSpiralThr) / 100.0;             // SpiralPaddy阈值 90
    double  fPaddyThr[16] = { fBlackPaddyThr, fBlackSpotPaddyThr, fMoldyPaddytThr, fBaoYaThr, fZhongYaThr, fChangYaThr, 0.0, fBrownRiceThr, fBrownRiceThr, fImmatureThr, fContaminantThr, fErroImgThr, 0.0, fSpiralPaddyThr, fBrownRiceThr, fBrownRiceThr };

    Mat bwImg = sAlgRetRice.bwMat;

    //! 输出标签初始化
    sAlgRet.Black_Kernel = false;
    sAlgRet.BlackSpot = false;
    sAlgRet.Moldy_Paddy = false;
    sAlgRet.BaoYa = false;
    sAlgRet.ZhongYa = false;
    sAlgRet.ChangYa = false;
    sAlgRet.DeepGreenPaddy = false;
    sAlgRet.cm_label = false;
    sAlgRet.redcm_label = false;
    sAlgRet.brokencm_label = false;
    sAlgRet.brokenredcm_label = false;
    sAlgRet.Immature = false;
    sAlgRet.Contaminant = false;
    sAlgRet.bErroImg = false;
    sAlgRet.PureVarity = false;
    sAlgRet.Spiral = false;

    /*std::cout << "output size:" << detect_outputs.size()<<std::endl;
    for (int int_i = 0; int_i < detect_outputs.size(); int_i++)
    {
        std::cout<<"leibei = "<<detect_outputs[int_i].label<<"defen = "<<detect_outputs[int_i].prob<<std::endl;
    }*/

    //! 糙米模型类别判断
    int enum_classify = -1;
    int int_col = 384;
    //! 分类模型推理结果
    //enum_classify = vecBoxes[0].label;
    //printf("enum_classify: %d\n", enum_classify);
    //! 检测结果单标签处理
    std::vector<BBox> single_detect_outputs;
    double mylabelsprob[16] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
    std::vector<int> output_labels;
    //enum_classify = _MyDomesticPaddyLabelPriority(detect_outputs, int_col, fPaddyThr, single_detect_outputs, mylabelsprob);
    enum_classify = _MyDomesticPaddyLabelPriority(detect_outputs, int_col, fPaddyThr, single_detect_outputs, mylabelsprob, output_labels);
    printf("enum_classify: %d\n", enum_classify);

    // 绿度分数直接由原图像素计算，不使用 YOLO BBox.prob。
    _AdjustDeepGreenAndPureVarityByColorThreshold(
            paddyImage, bwImg, fdeepGreenColorThrershed, output_labels, mylabelsprob);
    if (!output_labels.empty()) {
        enum_classify = output_labels[0];
    }

    // Black_Paddy = 0, BlackSpot_Paddy, Moldy_Paddy, BaoYa, ZhongYa, ChangYa, DeepGreen_Paddy, Brown_Rice,
    // Immature_Padd, Contaminant_Label, Erro_Img, PureVarity_Paddy
    for (int i = 0; i < (int)output_labels.size(); ++i) {
        switch((PaddyClassify)output_labels[i]){
            case Black_Paddy:
                sAlgRet.Black_Kernel = true;//黑稻谷
                break;
            case BlackSpot_Paddy:
                sAlgRet.BlackSpot = true;//黑斑稻谷
                break;
            case Moldy_Paddy:
                sAlgRet.Moldy_Paddy = true;//霉变稻谷
                break;
            case BaoYa:
                sAlgRet.BaoYa = true;//爆芽稻谷
                break;
            case ZhongYa:
                sAlgRet.ZhongYa = true;//中芽稻谷
                break;
            case ChangYa:
                sAlgRet.ChangYa = true;//长芽稻谷
                break;
            case DeepGreen_Paddy:
                sAlgRet.DeepGreenPaddy = true;//深绿稻谷
                break;
            case Brown_Rice:
                sAlgRet.cm_label = true;//糙米
                break;
            case RedBrown_Rice:
                sAlgRet.redcm_label = true;//红糙米
                sAlgRet.cm_label = true;//糙米
                break;
            case Immature_Padd:
                sAlgRet.Immature = true;//瘪壳
                break;
            case Contaminant_Label:
                sAlgRet.Contaminant = true;//杂质
                break;
            case Erro_Img:
                sAlgRet.bErroImg = true;//异常图片
                break;
            case PureVarity_Paddy:
                sAlgRet.PureVarity = true;//纯种稻谷
                break;
            case Spiral_Paddy:
                sAlgRet.Spiral = true;//扭曲稻谷
                break;
            case BrokenBrown_Rice:
                sAlgRet.brokencm_label = true;//碎糙米
                sAlgRet.cm_label = true;//糙米
                break;    
            case BrokenRedBrown_Rice:
                sAlgRet.brokenredcm_label = true;//碎红糙米
                sAlgRet.cm_label = true;//糙米
                break;    
        }
    }
    
}


/*******************************************************
*Function:   A2分析仪稻谷分类结果处理
*Input:
*            vecBoxes            分类结果
*Output:
*            sAlgRet             输出参数
*Modify:[ADD] BY 02622(zsc) 2025/11/04
*******************************************************/
void ScreenCustom::MyfvA2::getPaddyClsResult(const cv::Mat& paddyImage, std::vector<BBox> &vecBoxes, std::vector<BBox> detect_outputs, structAlgRetRice sAlgRetRice, struArithBrown sAlgRice, structAlgRet &sAlgRet){
    //! 输入参数初始化
    double  fBlackPaddyThr = (100.0 - sAlgRice.fBlackPaddyThr) / 100.0;          // BlackPaddy阈值 90
    double  fBlackSpotPaddyThr = (100.0 - sAlgRice.fBlackSpotPaddy) / 100.0;     // BlackSpot阈值 90
    //double  fLightGreenPaddyThr = (100.0 - sAlgRice.fLightGreenPaddy) / 100.0;   // LightGreen阈值 90
    //double  fDeepGreenPaddyThr = (100.0 - sAlgRice.fDeepGreenPaddy) / 100.0;     // DeepGreen阈值 90
    double  fLightGreenPaddyThr = 0.01;
    double  fDeepGreenPaddyThr = 0.01;
    double  fGreenColorThrershed = 1.0 * sAlgRice.fGreenPaddy;                     // 青谷阈值 70
    double  fdeepGreenColorThrershed = 1.0 * sAlgRice.fDeepGreenPaddy;             // 深绿稻谷阈值 50
    double  fSpiralPaddyThr = (100.0 - sAlgRice.fSpiralThr) / 100.0;               // SpiralPaddy阈值 90
    double  fMutantContantThr = (100.0 - sAlgRice.fMutantContant) / 100.0;         // MutantContant阈值 90
    double  fImmatureThr = (100.0 - sAlgRice.fImmature) / 100.0;                   // Immature阈值 90
    /*double  fFailedKernelPaddyThr = (100.0 - sAlgRice.fFailedKernelPaddy) / 100.0; // FailedKernel阈值 90*/
    double  fPaddyThr[14] = { fBlackPaddyThr, fBlackSpotPaddyThr, 0.0, fDeepGreenPaddyThr, 0.0, 0.0, fImmatureThr, fLightGreenPaddyThr, 0.0, fSpiralPaddyThr, 0.0, 0.0, 0.0, fMutantContantThr };

    Mat bwImg = sAlgRetRice.bwMat;

    //! 输出标签初始化
    sAlgRet.Black_Kernel = false;
    sAlgRet.BlackSpot = false;
    sAlgRet.Contaminant = false;
    sAlgRet.DeepGreenPaddy = false;
    sAlgRet.LightGreenPaddy = false;
    sAlgRet.FailedKernel = false;
    sAlgRet.Immature = false;
    sAlgRet.Spiral = false;
    sAlgRet.PureVarity = false;
    sAlgRet.bErroImg = false;
    sAlgRet.cm_label = false;
    sAlgRet.MutantContant = false;

    //! 糙米模型类别判断
    int enum_classify = -1;
    int int_col = 384;
    //! 分类模型推理结果
    //enum_classify = vecBoxes[0].label;
    //printf("enum_classify: %d\n", enum_classify);
    //! 检测结果单标签处理
    std::vector<BBox> single_detect_outputs;
    double mylabelsprob[14] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
    enum_classify = _MyPaddyLabelPriority(detect_outputs, int_col, fPaddyThr, single_detect_outputs, mylabelsprob);
    printf("enum_classify: %d\n", enum_classify);

    // 绿度分数直接由原图像素计算，不使用 YOLO BBox.prob。
    sAlgRet.fGreenNess = 0.0;
    if (enum_classify == 3 || enum_classify == 7 || enum_classify == 8){
        bool bGreenPaddy = false;
        bool bDeepGreenPaddy = false;
        _AdjustGreenAndPureVarityByColorThreshold(paddyImage, bwImg, fGreenColorThrershed, fdeepGreenColorThrershed, bGreenPaddy, bDeepGreenPaddy, sAlgRet.fGreenNess);
        if (bGreenPaddy) {
            if (bDeepGreenPaddy){
                enum_classify = 3;
            }
            else{
                enum_classify = 7;
            }
        }
        else{
            enum_classify = 8;
        }
    }

    //黑稻谷/Black_Kernel 黑斑稻谷/BlackSpot 杂质/Contaminant 深绿稻谷/DeepGreenPaddy 异常图片/ErroImg
    //变异稻谷/FailedKernel 瘪壳/Immature 浅绿稻谷/LightGreenPaddy 纯种稻谷/PureVarity 扭曲稻谷/Spiral 糙米/cm_label
    switch((PaddyClassify)enum_classify){
        case Black_Kernel:
            sAlgRet.Black_Kernel = true;//黑稻谷
            break;
        case BlackSpot:
            sAlgRet.BlackSpot = true;//黑斑稻谷
            break;
        case Contaminant:
            sAlgRet.Contaminant = true;//杂质
            break;
        case DeepGreenPaddy:
            sAlgRet.DeepGreenPaddy = true;//深绿稻谷
            break;
        case ErroImg:
            sAlgRet.bErroImg = true;//异常图片
            break;
        case FailedKernel:
            sAlgRet.FailedKernel = true;//变异稻谷
            break;
        case Immature:
            sAlgRet.Immature = true;//瘪壳
            break;
        case LightGreenPaddy:
            sAlgRet.LightGreenPaddy = true;//浅绿稻谷
            break;
        case PureVarity:
            sAlgRet.PureVarity = true;//纯种稻谷
            break;
        case Spiral:
            sAlgRet.Spiral = true;//扭曲稻谷
            break;
        case BrownRice:
            sAlgRet.cm_label = true;//糙米
            break;
        case MutantContant:
            sAlgRet.MutantContant = true;//突变稻谷、圆粒稻谷
            break;
    }
}

/*******************************************************
*Function:   A2分析仪稻谷品种分类结果处理
*Input:
*            vecPaddyBoxes       稻谷品种分类结果
*            sAlgRetRice         输入参数
*Output:
*            sAlgRet             输出参数
*Modify:[ADD] BY 02622(zsc) 2025/11/04
*******************************************************/
void ScreenCustom::MyfvA2::getPaddyVarityResult(std::vector<BBox> &vecBoxes, structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet){
    //! 初始化
    sAlgRet.best_area = 0;
    sAlgRet.best_length = 0;

    //计算每个角度物料周长
    int nLength1 = 0, nLength2 = 0, nLength3 = 0;
    Mat mat_element1 = getStructuringElement(MORPH_RECT, Size(3, 3));
    Mat bw_img1, bw_img2, bw_img3;
    morphologyEx(sAlgRetRice.bImg1, bw_img1, MORPH_ERODE, mat_element1);
    morphologyEx(sAlgRetRice.bImg2, bw_img2, MORPH_ERODE, mat_element1);
    morphologyEx(sAlgRetRice.bImg3, bw_img3, MORPH_ERODE, mat_element1);
    bw_img1 = sAlgRetRice.bImg1 - bw_img1;
    bw_img2 = sAlgRetRice.bImg2 - bw_img2;
    bw_img3 = sAlgRetRice.bImg3 - bw_img3;
    nLength1 = sum(bw_img1)[0] / 255;
    nLength2 = sum(bw_img2)[0] / 255;
    nLength3 = sum(bw_img3)[0] / 255;

    int best_area = 0;
    int best_length = 0;
    //计算稻谷特征
    if (sAlgRetRice.best_angle == 1){
        best_length = nLength1;
    } else if (sAlgRetRice.best_angle == 2){
        best_length = nLength2;
    } else if (sAlgRetRice.best_angle == 3){
        best_length = nLength3;
    }

    sAlgRet.best_area = sAlgRetRice.nEveryRiceBestArea;
    sAlgRet.best_length = best_length;

    //稻谷品种分类结果，稻谷品种识别根据labels文件读取，取得分最高的类别
    const BBox* pBest = getMaxScoreBox(vecBoxes);
    int int_paddy = pBest ? pBest->label : -1;
    sAlgRet.nPaddy_Label = int_paddy;

    printf("paddy_varity: %d\n", int_paddy);
}

/*******************************************************
*Function:   A2分析仪砻谷段糙米稻谷分类结果处理
*Input:
*            ori_img             输入RGB图像
*            vecBoxes            糙米分类结果
*            vecPaddyBoxes       稻谷品种分类结果
*            sAlgRetRice         输入参数
*Output:
*            sAlgRet             输出参数
*Modify:[ADD] BY 02622(zsc) 2025/12/24
*******************************************************/
int ScreenCustom::MyfvA2::getBrownRiceClsResult(cv::Mat& ori_img, std::vector<BBox> &vecBoxes,
                                                double fWhiteThr, double fWhiteRate, double fYellowThr, double yellowRate, int nBwsThr, bool bool_paddy,
                                                structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet)
{
    //! 输入参数初始化
    int int_label = -1;
    int int_row = ori_img.rows;
    int int_col = ori_img.cols;
    /*bool bool_paddy = sAlgRice.isBoolQYS;               // 稻谷品种识别标志位
    double fWhiteThr = sAlgRice.fOtherKindSen[0];       // 糙白米阈值
    double fYellowThr = sAlgRice.fOtherKindSen[1];      // 糙黄米阈值
    double yellowRate = ;
    double nBwsThr = ;*/

    //! 输出标签初始化
    sAlgRet.nPaddy_Label = -1;
    sAlgRet.bYellowRice = false;
    sAlgRet.fWhiteRate = 0.0;
    sAlgRet.fBrownYellowAreaRate = 0.0;
    sAlgRet.fRedNess = 0.0;
    sAlgRet.tmh = false;
    sAlgRet.cmbws = false;
    sAlgRet.hmbws = false;

    //! 糙米模型类别判断，取得分最高的类别
    const BBox* pBest = getMaxScoreBox(vecBoxes);
    int enum_classify = pBest ? pBest->label : -1;
    //printf("enum_classify: %d\n", enum_classify);

    switch((BrownRiceClassify)enum_classify){
        case dg:
            int_label = 0;//稻谷
            break;
        case fydg:
            int_label = 1;//发芽稻谷
            break;
            /*case baoya:
                int_label = 1;//爆芽稻谷
                break;*/
        case sc:
            sAlgRet.fWhiteRate = _Get850Feature(sAlgRetRice.InfraMat, sAlgRetRice.bwMat, fWhiteThr, int_row, int_col, sAlgRetRice.best_angle);
            //cout << "fWhiteRate " << sAlgRet.fWhiteRate << endl;
            if (sAlgRet.fWhiteRate <= fWhiteRate*100.0){
                int_label = 2;//为碎透糙米
            }else {
                int_label = 3;//为碎白糙米
            }
            break;
        case sh:
            int_label = 4;//碎红
            break;
        case sl:
            int_label = 5;//碎绿
            break;
        case zl:
            int_label = 6;//整绿
            break;
        case zh:
            int_label = 7;//整红
            break;
        case zc:
            sAlgRet.fWhiteRate = _Get850Feature(sAlgRetRice.InfraMat, sAlgRetRice.bwMat, fWhiteThr, int_row, int_col, sAlgRetRice.best_angle);
            //cout << "fWhiteRate " << sAlgRet.fWhiteRate << endl;
            if (sAlgRet.fWhiteRate <= fWhiteRate*100.0){
                int_label = 8; //为整透糙米
            }else {
                int_label = 9; //为整白糙米
            }
            break;
        case yc:
            int_label = 10;//异常
            break;
        case zz:
            int_label = 11;//杂质
            break;
        case dp:
            int_label = 12;//稻皮
            break;
        case wcsdg:
            int_label = 13;//未成熟稻谷
            break;
        case suiheimi:
            int_label = 14;//碎黑米
            break;
        case zhenheimi:
            int_label = 15;//整黑米
            break;
        case suibaimi:
            sAlgRet.fWhiteRate = _Get850Feature(sAlgRetRice.InfraMat, sAlgRetRice.bwMat, fWhiteThr, int_row, int_col, sAlgRetRice.best_angle);
            //cout << "fWhiteRate " << sAlgRet.fWhiteRate << endl;
            if (sAlgRet.fWhiteRate <= fWhiteRate*100.0){
                int_label = 16;//碎精透米
            }else {
                int_label = 17; //为碎精白米
            }
            break;
        case zhenbaimi:
            sAlgRet.fWhiteRate = _Get850Feature(sAlgRetRice.InfraMat, sAlgRetRice.bwMat, fWhiteThr, int_row, int_col, sAlgRetRice.best_angle);
            //cout << "fWhiteRate " << sAlgRet.fWhiteRate << endl;
            if (sAlgRet.fWhiteRate <= fWhiteRate*100.0){
                int_label = 18;//为整精透米
            }else {
                int_label = 19; //为整精白米
            }
            break;
        default:
            break;
    }

    //! 糙米中黄米识别
    if (int_label == 2 || int_label == 3 || int_label == 8 || int_label == 9 || int_label == 16 || int_label == 17 || int_label == 18 || int_label == 19){
        sAlgRet.fBrownYellowAreaRate = _MyBrownRegYellow(ori_img, sAlgRetRice.bwMat, int_row, int_col, fYellowThr);
        //fBrownYellowAreaRate /= 100.0;
        if (sAlgRet.fBrownYellowAreaRate >= yellowRate)
        {
            sAlgRet.bYellowRice = true;    //是黄米
        }
    }

    //! 红米中透明和白区分
    if (int_label == 4 || int_label == 7){
        //红米红色度计算
        //sAlgRet.fRedNess = _GetRedNess(ori_img, sAlgRetRice.bwMat, int_row, int_col);
        sAlgRet.fRedNess = _CalculateRiceRednessLab(ori_img, sAlgRetRice.bwMat);

        sAlgRet.fWhiteRate = _Get850Feature(sAlgRetRice.InfraMat, sAlgRetRice.bwMat, fWhiteThr, int_row, int_col, sAlgRetRice.best_angle);
        if (sAlgRet.fWhiteRate > fWhiteRate*100.0){
            //为白红米
            sAlgRet.tmh = false;
        }
        else {
            //为透明红米
            sAlgRet.tmh = true;
        }
    }

    //! 识别不完善粒
    if (int_label == 6 || int_label == 8 || int_label == 9  ){
        double fBlackRate = 0.0;
        //int int_thr = 60;
        fBlackRate = _GetLesionFeature(ori_img, sAlgRetRice.bwMat, nBwsThr, int_row, int_col, sAlgRet.nBwsArea);
        if (sAlgRet.nBwsArea > 0){
            //为糙米不完善粒
            sAlgRet.cmbws = true;
        }
        else {
            //非不完善
            sAlgRet.cmbws = false;
        }
    }
    else if (int_label == 7)
    {
        double fBlackRate = 0.0;
//        int int_thr = 45;
        fBlackRate = _GetLesionFeature(ori_img, sAlgRetRice.bwMat, nBwsThr, int_row, int_col, sAlgRet.nBwsArea);
        if (sAlgRet.nBwsArea > 0) {
            //为红米不完善粒
            sAlgRet.hmbws = true;
        }
        else {
            //非不完善
            sAlgRet.hmbws = false;
        }
    }

    return int_label;
}

/*******************************************************
*Function:   A2分析仪碾米段结果处理
*Input:
*            ori_img             输入RGB图像
*            vecBoxes            分类结果
*            segOutMat           分割结果
*            sAlgRetRice         输入参数
*Output:
*            sAlgRet             输出参数
*Modify:[ADD] BY 02622(zsc) 2025/07/16
*******************************************************/
int ScreenCustom::MyfvA2::getRollongRiceResult(cv::Mat& ori_img, std::vector<BBox> &vecBoxes, cv::Mat& segOutMat, struArithRice &sAlgRice, structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet)
{
    //! 1.输入参数初始化
    int int_label = -1;
    int int_row = ori_img.rows;
    int int_col = ori_img.cols;
    double fYellowThr = sAlgRice.nSen[LIGHT_YELLOW];       // 浅黄阈值 47.0
    double fDeepYellowThr = sAlgRice.nSen[DARK_YELLOW];    // 深黄阈值 44.0
    double flpd_thr = 100.0 - sAlgRice.fBranDegreeThr;     // 留皮度阈值 44.0

    Mat mat_embroy_img = Mat::zeros(int_row, int_col, CV_8UC1);
    Mat mat_lesion_img = Mat::zeros(int_row, int_col, CV_8UC1);
    Mat mat_line_img = Mat::zeros(int_row, int_col, CV_8UC1);
    Mat mat_white_img = Mat::zeros(int_row, int_col, CV_8UC1);
    sAlgRet.mat_lpd_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);
    sAlgRet.mat_lesion_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);
    sAlgRet.mat_line_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);
    sAlgRet.mat_white_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);           //保存图像
    sAlgRet.mat_embroy_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);
    sAlgRet.mat_yellow_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);    //深黄米二值结果图像
    sAlgRet.mat_ligthyellow_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);    //浅黄识别结果二值图

    //! 2.输出标签初始化
    sAlgRet.fColorRate = 0.0;

    //! 3.糙米模型类别判断
    int enum_classify = -1;
#if 0
    const BBox* pBest = getMaxScoreBox(vecBoxes);
    enum_classify = pBest ? pBest->label : -1;
#else
    std::vector<BBox> detect_outputs;
    double mylabelsprob[16] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
    enum_classify = _MyMillingLabelPriority(vecBoxes, int_col, detect_outputs, mylabelsprob);
#endif

    /*if(enum_classify == 1|| enum_classify == 5){
        int_label = 0;    //为白糙米、透明糙米

        //! 4.计算亨特白度值
        sAlgRet.fColorRate = getHTGray(ori_img, sAlgRetRice, 1);
        //cout << "BDArea = " << sAlgRet.fColorRate << endl;

        //! 5.识别留胚和留皮
        _MyRollingLineEmbroyWhite(ori_img, sAlgRetRice.InfraMat, sAlgRetRice.bwMat, segOutMat, sAlgRetRice.best_angle, sAlgRet);

        //! 6.计算留皮度
        _MyPosterizeImg(ori_img, sAlgRetRice.bwMat, int_row, int_col, sAlgRet.nLPDRegArea);
        sAlgRet.nLPDArea = sum(sAlgRetRice.bwMat)[0] / 255;
    }else if(enum_classify == 0){
        //为碎糙米
        int_label = 4;
    }else if(enum_classify == 2){
        //为未发芽稻谷
        int_label = 5;
    }else if(enum_classify == 6){
        //为发芽稻谷
        int_label = 6;
    }else if(enum_classify == 4 || enum_classify == 7){
        //为杂质
        int_label = 7;
    }else if(enum_classify == 3){
        //为异常图片
        int_label = 255;
    }*/

    //daogu-0,fydg-1,sc-2,ssh-3,sqh-4,sl-5,zl-6,zsh-7,zh-8,zqh-9,toubaicao-10,yc-11,zz-12,dp-13,suiheimi-14,zheimi-15
    if(enum_classify == 10){
        int_label = 0;    //为白糙米、透明糙米
        //! 4.计算亨特白度值
        sAlgRet.fColorRate = getHTGray(ori_img, sAlgRetRice, 1);
        //cout << "BDArea = " << sAlgRet.fColorRate << endl;
    }else if(enum_classify == 6){
        int_label = 2;    //为绿糙米
    }else if(enum_classify == 7 || enum_classify == 8 || enum_classify == 9 || enum_classify == 15){
        //为红糙米
        int_label = 3;
    }else if(enum_classify == 2 || enum_classify == 3 || enum_classify == 4 || enum_classify == 5 || enum_classify == 14){
        //为碎糙米
        int_label = 4;
        sAlgRet.bBrokenRice = true;
    }else if(enum_classify == 0){
        //为未发芽稻谷
        int_label = 5;
    }else if(enum_classify == 1){
        //为发芽稻谷
        int_label = 6;
    }else if(enum_classify == 12){
        //为杂质
        int_label = 7;
    }else if(enum_classify == 13){
        //为稻皮
        int_label = 8;
    }else if(enum_classify == 11){
        //为异常图片
        int_label = 255;
    }

    if (enum_classify == 10 || enum_classify == 6 || enum_classify == 2 || enum_classify == 5){
        //! 5.识别留胚和留皮
        _MyRollingLineEmbroyWhite(ori_img, sAlgRetRice.InfraMat, sAlgRetRice.bwMat, segOutMat, sAlgRetRice.best_angle, fYellowThr, fDeepYellowThr, sAlgRetRice, sAlgRet);

        //! 6.计算留皮度
        _MyPosterizeImg(ori_img, sAlgRetRice.bwMat, int_row, int_col, flpd_thr, sAlgRet);
        sAlgRet.nLPDArea = sum(sAlgRetRice.bwMat)[0] / 255;
    }

    /*switch((RollingRiceClassify)enum_classify){
        case TBCM:
            int_label = 0;    //为白糙米、透明糙米

            //! 4.计算亨特白度值
            sAlgRet.fColorRate = getHTGray(ori_img, sAlgRetRice, 1);
            //cout << "BDArea = " << sAlgRet.fColorRate << endl;

            //! 5.识别留胚和留皮
            _MyRollingLineEmbroyWhite(ori_img, sAlgRetRice.InfraMat, sAlgRetRice.bwMat, segOutMat, sAlgRetRice.best_angle, sAlgRet);

            //! 6.计算留皮度
            _MyPosterizeImg(ori_img, sAlgRetRice.bwMat, int_row, int_col, sAlgRet.nLPDRegArea);
            sAlgRet.nLPDArea = sum(sAlgRetRice.bwMat)[0] / 255;

            break;
        case ZL:
            int_label = 2;    //为绿糙米

            //! 4.识别留胚和留皮
            _MyRollingLineEmbroyWhite(ori_img, sAlgRetRice.InfraMat, sAlgRetRice.bwMat, segOutMat, sAlgRetRice.best_angle, sAlgRet);

            //计算留皮度
            _MyPosterizeImg(ori_img, sAlgRetRice.bwMat, int_row, int_col, sAlgRet.nLPDRegArea);
            sAlgRet.nLPDArea = sum(sAlgRetRice.bwMat)[0] / 255;

            break;
        case ZH:
            //为红糙米
            int_label = 3;
            break;
        case SCM:
            //为碎糙米
            int_label = 4;
            break;
        case DG:
            //为未发芽稻谷
            int_label = 5;
            break;
        case FYDG:
            //为发芽稻谷
            int_label = 6;
            break;
        case ZZ:
            //为杂质
            int_label = 7;
            break;
        case DP:
            //为稻皮
            int_label = 8;
            break;
        case YC:
            //为异常图片
            int_label = 9;
            break;
        default:
            break;
    }*/

    sAlgRet.nLabel = int_label;
    return int_label;
}

void ScreenCustom::MyfvA2::getClsResult(std::vector<BBox> &vecBoxes, struArithRice &sAlgRice, structAlgRetRice &sAlgRetRice)
{
    //! 输入参数初始化
    bool isBoolQYS = sAlgRice.isBoolQYS;               //扦样室标志位
    double fRoundThr1 = sAlgRice.fOtherKindSen[0];     // 互混阈值1 2.2
    double fRoundThr2 = sAlgRice.fOtherKindSen[1];     // 互混阈值2 2.7

    //! 输出标签初始化
    sAlgRetRice.bBrokenRice = false;                     // 碎米标志
    sAlgRetRice.bImcompleteRice = false;                 // 米尖破碎标志
    sAlgRetRice.bHoleRice = false;                       // 整米标志
    sAlgRetRice.bMixedUpRice = false;                    // 互混米标志
    sAlgRetRice.bPaddyRice = false;                      // 稻谷标志
    sAlgRetRice.bStoneOtherKind = false;                 // 其它垩杂标志
    sAlgRetRice.bPaddyError = false;                     // 稻谷黏连异常标志
    sAlgRetRice.bImpurityError = false;                  // 杂质黏连异常标志
    sAlgRetRice.bBrannyRice = false;                     // 糠米标志
    sAlgRetRice.bDeformedRice = false;                   // 畸形米标志
    sAlgRetRice.bBrokenBrownRice = false;                // 碎糙米标志
    sAlgRetRice.bWholeBrownRice = false;                 // 整糙米标志
    sAlgRetRice.bWhitePlastic = false;                   // 白塑料标志
    sAlgRetRice.bTransPlastic = false;                   // 透明塑标志

    const BBox* pBest = getMaxScoreBox(vecBoxes);
    int enum_classify = pBest ? pBest->label : -1;
    printf("enum_classify: %d\n", enum_classify);

    //! 类别判断
    switch ((RiceClassify)enum_classify) {
        case BRORICE:
            sAlgRetRice.bBrokenRice = true;    //是碎米
            break;
        case IMCOMPLETERICE:
            sAlgRetRice.bImcompleteRice = true;    //是米尖破碎
            if (sAlgRetRice.fEveryRiceWHRate <= fRoundThr1 || sAlgRetRice.fEveryRiceWHRate >= fRoundThr2)
            {
                sAlgRetRice.bMixedUpRice = true;    //为互混米
            }
            break;
        case WHOLERICE:
            if(sAlgRetRice.bPosture){
                sAlgRetRice.bImcompleteRice = true;    //姿态异常整米归为米尖破碎
            }else{
                sAlgRetRice.bHoleRice = true;
            }
            if (sAlgRetRice.fEveryRiceWHRate <= fRoundThr1 || sAlgRetRice.fEveryRiceWHRate >= fRoundThr2)
            {
                sAlgRetRice.bMixedUpRice = true;    //为互混米
            }
            break;
        case PADDYRICE:
            sAlgRetRice.bPaddyRice = true;    //为稻谷
            break;
        case IMPURITY:
            sAlgRetRice.bStoneOtherKind = true;    //为杂质
            break;
        case ERRORICE:
            sAlgRetRice.bErroImg = true;     //异常米
            break;
        case PADDYREEO:
            if(isBoolQYS){
                sAlgRetRice.bErroImg = true;     //异常米
                sAlgRetRice.bPaddyError = false;
            }else{
                sAlgRetRice.bPaddyError = true;    //为稻谷黏连异常
            }
            break;
        case IMPURITYERRO:
            if(isBoolQYS){
                sAlgRetRice.bBrannyRice = true;  //糠米
                sAlgRetRice.bErroImg = false;     //异常米
                sAlgRetRice.bImpurityError = false;
            }else{
                sAlgRetRice.bImpurityError = true;    //为杂质黏连异常
            }
            break;
        case REDRICE:
            sAlgRetRice.bRedRice = true;    //为红米
            sAlgRetRice.bHoleRice = true;   //是整米
            break;
        case BROREDRICE:
            sAlgRetRice.bBroRedRice = true;    //为碎红米
            sAlgRetRice.bBrokenRice = true;    //是碎米
            break;
        case DEFORMED:
            sAlgRetRice.bDeformedRice = true;     //畸形米
            break;
        case BROKENBROWNRICE:
            sAlgRetRice.bBrokenBrownRice = true;    //为碎糙米
            break;
        case WHOLEBROWNRICE:
            sAlgRetRice.bWholeBrownRice = true;     //为整糙米
            break;
        case WHITEPLASTIC:
            sAlgRetRice.bWhitePlastic = true;    // 白塑料标志
            break;
        case TRANSPLASTIC:
            sAlgRetRice.bTransPlastic = true;    // 透明塑标志
            break;
    }

    //! 碎米重量修正
    if(sAlgRetRice.bBrokenRice){
        //cout<<"Volume = "<<sAlgRetRice.fEveryRiceVolume<<endl;
        if(sAlgRetRice.fEveryRiceLength < 21.0){
            sAlgRetRice.fEveryRiceVolume = 0.8481 * sAlgRetRice.fEveryRiceVolume + 347.08;
            //cout<<"Volume1 = "<<sAlgRetRice.fEveryRiceVolume<<endl;
        }else if(sAlgRetRice.fEveryRiceLength >= 21.0 && sAlgRetRice.fEveryRiceLength < 32.0){
            sAlgRetRice.fEveryRiceVolume = 0.8481 * sAlgRetRice.fEveryRiceVolume + 747.08;
            //cout<<"Volume2 = "<<sAlgRetRice.fEveryRiceVolume<<endl;
        }else if(sAlgRetRice.fEveryRiceLength >= 32.0){
            sAlgRetRice.fEveryRiceVolume = 1.0827 * sAlgRetRice.fEveryRiceVolume - 1000.75;
            sAlgRetRice.fEveryRiceVolume = max(sAlgRetRice.fEveryRiceVolume, 0.0);
            //cout<<"Volume3 = "<<sAlgRetRice.fEveryRiceVolume<<endl;
        }
    }
}

void ScreenCustom::MyfvA2::getSegResultMat(cv::Mat& ori_img, cv::Mat& infra_img, cv::Mat& segOutMat, std::vector<BBox> detect_outputs, 
                                           const std::vector<cv::Mat>& vecMasks, const std::vector<BBox>& vecBoxes, struArithRice &sAlgRice,
                                           structAlgRetRice &sAlgRetRice)
{
    //! 1、参数初始化（白米方案、蒸谷米方案）
    int int_row = ori_img.rows;
    int int_col = ori_img.cols;

    //! 白米方案输入参数初始化
    double fYellowThr = sAlgRice.nSen[LIGHT_YELLOW];       // 浅黄阈值 47.0
    double fDeepYellowThr = sAlgRice.nSen[DARK_YELLOW];    // 深黄阈值 44.0
    int    nLesionThr1 = 30;                               //黑病斑灰度阈值
    float  fwhite_rate = sAlgRice.holeWhiteGrade;          // 重垩分级阈值
    bool   isBoolQYS = sAlgRice.isBoolQYS;                 // 扦样室标志位
    float  fBlackHeadRiceThr = sAlgRice.fDarkSen[0];       // 黑头暗米阈值 10.0
    float  fDeepDarkThr = sAlgRice.fDarkSen[1];            // 重度暗米阈值 65.0
    float  fMildDarkThr = sAlgRice.fDarkSen[2];            // 轻度暗米阈值 80.0
    double fRedLineThr =  sAlgRice.fRedLineSen;            // 红线米阈值 50.0
    bool   isBellyWhiteRice = sAlgRice.bEdgeWhiteRice;     // 边白计算白
    //int    nBellyWhiteThr = sAlgRice.nEdgeWhiteThr;        // 边白识别灰度阈值
    double fNGray = 0.0;

    bool isBoolDark = true;                          // 暗米识别标志位
    if(fDeepDarkThr < 0.1 && fMildDarkThr < 0.1)
        isBoolDark = false;

    //! 白米方案输出标签初始化
    sAlgRetRice.bTransparnet = false;                    // 透明米标志
    sAlgRetRice.bLineRice = false;                       // 背线米标志
    sAlgRetRice.bRedLineRice = false;                    // 红线米标志
    sAlgRetRice.bOtherLineRice = false;                  // 其他背线标志
    sAlgRetRice.bLesionRice = false;                     // 病斑米标志
    sAlgRetRice.bEmbroyRice = false;                     // 留胚米标志
    sAlgRetRice.bYellowRice = false;                     // 深黄粒米标志
    sAlgRetRice.bLightYellowRice = false;                // 浅黄粒米标志
    sAlgRetRice.bWhiteRice = false;                      // 白米标志
    sAlgRetRice.bDarkRice = false;                       // 暗米标志
//    sAlgRetRice.bBlackHeadRice = false;                  // 黑头米标志
    sAlgRetRice.bDeepDarkRice = false;                   // 重度暗米标志
    sAlgRetRice.bMildDarkRice = false;                   // 轻度暗米标志

    //! 白米方案输出二值结果图像初始化
    sAlgRetRice.mat_embroy_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);       // 留胚米结果二值图
    sAlgRetRice.mat_lesion_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);       // 病斑米结果二值图
    sAlgRetRice.mat_line_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);         // 背线米结果二值图
    sAlgRetRice.mat_white_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);        // 白米结果二值图
    sAlgRetRice.mat_yellow_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);       // 深黄米结果二值图
    sAlgRetRice.mat_ligthyellow_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);  // 浅黄米结果二值图
    sAlgRetRice.mat_dark_img = Mat::zeros(int_row, int_col, CV_8UC1);             // 暗米结果二值图
    //imwrite("seg_bw.png.png", sAlgRetRice.bwMat);

    //! 白米方案输出分级信息初始化
    sAlgRetRice.nLesionArea = 0;                         // 病斑米的识别区域面积
    sAlgRetRice.nLesionGray = 0;                         // 病斑米颜色的深浅
    sAlgRetRice.nLineArea = 0;                           // 当前米粒背线识别区域面积
    sAlgRetRice.fLineLength = 0.0;                       // 当前背线米的长度
    sAlgRetRice.nLineGray = 0;                           // 当前背线米颜色的分级
    //sAlgRetRice.nWhiteDegreeArea = 0;                  // 当前白米计算垩白度的面积
    sAlgRetRice.nWhiteArea = 0;                          // 当前白米的识别区域面积
    sAlgRetRice.nEmbroyGray = 0.0;                       // 当前米粒留胚识别区域深浅
    sAlgRetRice.nEmbroyNum = 0;                          // 当前米粒留胚识别的角度个数
    sAlgRetRice.fWhiteRate = 0;                          // 当前米粒白区域面积占比
    sAlgRetRice.nEmbroyArea = 0;                         // 当前米粒留胚识别区域面积
    sAlgRetRice.nEmbroyGray = 0.0;                       // 当前米粒留胚识别区域深浅
    sAlgRetRice.nEmbroyNum = 0;                          // 当前米粒留胚识别的角度个数
    sAlgRetRice.fYellowDegree = 0;                       // 当前米粒背线识别区域面积
    //    sAlgRetRice.bHuHun = -1;
    //sAlgRetRice.nEveryRiceDegreeArea = 0;                //
    sAlgRetRice.fTransparnetGray = 0;                    //当前透明米灰度
    sAlgRetRice.fNGray = 0;                              //当前米N均值


    //! 蒸谷米方案输入参数初始化
    bool    isBoolZGM = sAlgRice.isBoolZGM;                 // 蒸谷米标志位
    int     nhbthr = sAlgRice.nHeiBanSen;                   // 黑斑米阈值 45
    float   fhbrate = sAlgRice.nHeiBanRateSen;              // 黑斑米面积占比阈值 25.0
    int     nhdthr = sAlgRice.nHeiDianSen;                  // 黑点米面积阈值 15
    double  fDamageThr = sAlgRice.fDamageSen;               // 损伤米阈值 90
    float   fDarkYellowThr = sAlgRice.fZGMDarkYellowSen;    // 蒸谷米黄米粒阈值43.5
    int     nZGMWhiteThr = sAlgRice.nZGMWhiteThr;           // 蒸谷米白阈值 120
    double  fZGMYellowThr = sAlgRice.fZGMYellowThr;         // 黄分级 0.3
    float   fZGMRedLineThr = sAlgRice.fZGMRedLineThr;       // 蒸谷米红线分级 8
    float   fZGMLineThr = sAlgRice.fZGMLineThr;                // 蒸谷米其他背线分级 8
    double  fHoneyRiceGrayThr1 = sAlgRice.fHoneyRiceGrayThr1;  //蒸谷米蜜蜡阈值
    double  fHoneyRiceGrayThr2 = sAlgRice.fHoneyRiceGrayThr2;  //蒸谷米浅蜜蜡阈值

    //! 蒸谷米方案输出标签初始化
    sAlgRetRice.bKaoHuRice = false;                      // 烤糊粒标志
    sAlgRetRice.bHeiBanRice = false;                     // 黑斑米标志
    sAlgRetRice.bHeiDianRice = false;                    // 黑点米标志
    sAlgRetRice.bDarkYellowRice = false;                 // 黄米标志
    sAlgRetRice.bTouSeRice = false;                      // 透色粒、好米标志
    sAlgRetRice.bZGMWhiteRice = false;                   // 白蒸谷米标志
    sAlgRetRice.bDamagedRice = false;                    // 损伤粒标志 (意大利：算黑点粒)
    sAlgRetRice.bZongRice = false;                       // 棕米粒、深黄米标志 (意大利：棕米粒）
    sAlgRetRice.bHoneyRice = false;                      // 重度蜜蜡色米标志 （泰国：HoneyRice）
    sAlgRetRice.bLightHoneyRice = false;                 // 轻度蜜蜡色米标志 （泰国：LightHoneyRice）
    sAlgRetRice.bHeiXianRice = false;                    // 黑线米标志 (意大利：红线米）
    sAlgRetRice.bHongXianRice = false;                   // 红线米标志 (意大利：红线米）

    //! 2、计算亨特白度值
    if(sAlgRetRice.bHoleRice || sAlgRetRice.bImcompleteRice || sAlgRetRice.bDeformedRice) {
        //sAlgRetRice.fTransparnetGray = getHTGray(ori_img, sAlgRetRice, 1);
        sAlgRetRice.fTransparnetGray = getHTGrayFast(ori_img, sAlgRetRice, fNGray, 1);
        sAlgRetRice.fNGray = fNGray;
        sAlgRetRice.bCalWhiteDegree = true;

        sAlgRetRice.fRiceGray = sAlgRetRice.fTransparnetGray;
        sAlgRetRice.bCalRiceWhiteDegree = sAlgRetRice.bCalWhiteDegree;
    }else if (sAlgRetRice.bBrokenRice){
        //sAlgRetRice.fRiceGray = getHTGray(ori_img, sAlgRetRice, 1);
        sAlgRetRice.fRiceGray = getHTGrayFast(ori_img, sAlgRetRice, fNGray, 1);
        sAlgRetRice.fNGray = fNGray;
        sAlgRetRice.bCalRiceWhiteDegree = true;
    }

    if(isBoolZGM){
        //! 检测结果单标签处理
        std::vector<BBox> single_detect_outputs;
        int enum_zgm_classify = -1;
        bool nzgmlabel[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
        double mylabelsprob[8] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
        enum_zgm_classify = _MyZGMLabelPriority(detect_outputs, int_col, single_detect_outputs, nzgmlabel, mylabelsprob);
        //! test
        /*for (int int_i = 0; int_i < single_detect_outputs.size(); int_i++)
        {
            cout<<"single_leibei = "<<single_detect_outputs[int_i].label<<"single_defen = "<<single_detect_outputs[int_i].prob<<endl;
        }
        for (int int_i = 0; int_i < 8; int_i++)
        {
          if(nzgmlabel[int_i]){
              cout<<int_i<<" label = true"<<endl;
          }else{
              cout<<int_i<<" label = false"<<endl;
          }
        }*/

        if (nzgmlabel[2]) {
            sAlgRetRice.bKaoHuRice = true;    //为烤糊粒
            return;
        }
        if (nzgmlabel[1]) {
            sAlgRetRice.fHeiBanAreaRate = 0.0;
            int nBwsArea = 0;
            sAlgRetRice.fHeiBanAreaRate = _GetLesionFeature(ori_img, sAlgRetRice.bwMat, nhbthr, int_row, int_col, nBwsArea);
            sAlgRetRice.fHeiBanAreaRate /= 100.0;
            //sAlgRetRice.fHeiBanAreaRate = max(sAlgRetRice.fHeiBanAreaRate, (float)0.01);    //黑斑面积占比
            sAlgRetRice.nHeiBanArea = nBwsArea;
            //根据面积占比判断黑斑与黑点米
            if (sAlgRetRice.fHeiBanAreaRate >= fhbrate){
                sAlgRetRice.bHeiBanRice = true;    //为黑斑米
                return;
            }else if (nBwsArea >= nhdthr){
                sAlgRetRice.bHeiDianRice = true;    //为黑点米
                return;
            }else{
                sAlgRetRice.fZGMYellowAreaRate = _MyZGMRegYellow(ori_img, sAlgRetRice.bwMat, int_row, int_col, fDarkYellowThr, sAlgRetRice);
                sAlgRetRice.fZGMYellowAreaRate /= 100.0;
                if (sAlgRetRice.fZGMYellowAreaRate >= fZGMYellowThr)
                {
                    sAlgRetRice.bDarkYellowRice = true;    //是黄米
                }else{
                    sAlgRetRice.bTouSeRice = true;    //透色粒、好米
                }

                //白、黄可交叉，是白则不是好
                sAlgRetRice.fZGMWhiteAreaRate = 0.0;
                sAlgRetRice.fZGMWhiteAreaRate = _Get850Feature(sAlgRetRice.InfraMat, sAlgRetRice.bwMat, nZGMWhiteThr, int_row, int_col, sAlgRetRice.best_angle);
                sAlgRetRice.fZGMWhiteAreaRate /= 100.0;
                if (sAlgRetRice.fZGMWhiteAreaRate > 0.0){
                    //白蒸谷米米
                    sAlgRetRice.bZGMWhiteRice = true;
                }
            }
        }
        if (nzgmlabel[3]) {
            sAlgRetRice.fDamageRiceProb = 100.0 * mylabelsprob[3];   //损伤米预测得分（0.0-100.0）
            if(sAlgRetRice.fDamageRiceProb > 100.0 - fDamageThr){
                sAlgRetRice.bDamagedRice = true;    //是损伤粒(意大利：算黑点粒)
            }
            return;
        }
        if (nzgmlabel[4]) {
            sAlgRetRice.bZongRice = true;    //是棕米粒、深黄米(意大利：棕米粒）

            sAlgRetRice.fZGMYellowAreaRate = _MyZGMRegYellow(ori_img, sAlgRetRice.bwMat, int_row, int_col, fDarkYellowThr, sAlgRetRice);
            sAlgRetRice.fZGMYellowAreaRate /= 100.0;
            if (sAlgRetRice.fZGMYellowAreaRate >= fZGMYellowThr)
            {
                sAlgRetRice.bDarkYellowRice = true;    //是黄米
            }else{
                sAlgRetRice.bTouSeRice = true;    //透色粒、好米
            }

        }
        if (nzgmlabel[7]) {
            sAlgRetRice.fHoneyRiceProb = 100.0 * mylabelsprob[7];   //蜜蜡色米预测得分（0.0-100.0）

            double fHTGray1 = 0.0, fHTGray2 = 0.0, fHTGray3 = 0.0;
            fHTGray2 = getHTGrayFast(ori_img, sAlgRetRice, fNGray, 2);
            fHTGray3 = getHTGrayFast(ori_img, sAlgRetRice, fNGray, 3);
            fHTGray1 = sAlgRetRice.fRiceGray;
            sAlgRetRice.fHoneyRiceGray = min(fHTGray1, min(fHTGray2, fHTGray3));
            if(sAlgRetRice.fHoneyRiceGray <= fHoneyRiceGrayThr1){
                sAlgRetRice.bHoneyRice = true;    //是重度蜜蜡色米（泰国：HoneyRice）
            }else if(sAlgRetRice.fHoneyRiceGray <= fHoneyRiceGrayThr2){
                sAlgRetRice.bLightHoneyRice = true;    //是轻度蜜蜡色米（泰国：LightHoneyRice）
            }else{
                sAlgRetRice.bTouSeRice = true;    //透色粒、好米
            }
        }
        if (nzgmlabel[0] || nzgmlabel[6]) {
            //根据标准阈值判定
            sAlgRetRice.fHongXianLength = 0.0;
            sAlgRetRice.fHongXianLength = _MyZGMRegLine(ori_img, sAlgRetRice.bwMat, int_row, int_col);
            //红线米和其他背线分级分开设置
            if(sAlgRetRice.fHongXianLength >= fZGMRedLineThr && nzgmlabel[6] > 0.0){
                sAlgRetRice.bHongXianRice = true;    //是红线米(意大利：红线米）
            }else if(sAlgRetRice.fHongXianLength >= fZGMLineThr && nzgmlabel[0] > 0.0){
                sAlgRetRice.bHeiXianRice = true;    //是黑线米(意大利：红线米）
            }else {
                sAlgRetRice.fZGMYellowAreaRate = _MyZGMRegYellow(ori_img, sAlgRetRice.bwMat, int_row, int_col, fDarkYellowThr, sAlgRetRice);
                sAlgRetRice.fZGMYellowAreaRate /= 100.0;
                if (sAlgRetRice.fZGMYellowAreaRate >= fZGMYellowThr)
                {
                    sAlgRetRice.bDarkYellowRice = true;    //是黄米
                }else {
                    sAlgRetRice.bTouSeRice = true;    //透色粒、好米
                }

                //白、黄可交叉，是白则不是好
                sAlgRetRice.fZGMWhiteAreaRate = 0.0;
                sAlgRetRice.fZGMWhiteAreaRate = _Get850Feature(sAlgRetRice.InfraMat, sAlgRetRice.bwMat, nZGMWhiteThr, int_row, int_col, sAlgRetRice.best_angle);
                sAlgRetRice.fZGMWhiteAreaRate /= 100.0;
                if (sAlgRetRice.fZGMWhiteAreaRate > 0.0) {
                    //白蒸谷米米
                    sAlgRetRice.bZGMWhiteRice = true;
                }
            }
        }
        if (nzgmlabel[5] || sAlgRetRice.bTouSeRice) {
            //透色粒中识别漏的黑斑黑点粒
            sAlgRetRice.fHeiBanAreaRate = 0.0;
            int nBwsArea = 0;
            sAlgRetRice.fHeiBanAreaRate = _GetLesionFeature(ori_img, sAlgRetRice.bwMat, nhbthr, int_row, int_col, nBwsArea);
            sAlgRetRice.fHeiBanAreaRate /= 100.0;
            sAlgRetRice.nHeiBanArea = nBwsArea;
            //根据面积占比判断黑斑与黑点米
            if (sAlgRetRice.fHeiBanAreaRate >= fhbrate){
                sAlgRetRice.bHeiBanRice = true;    //为黑斑米
                sAlgRetRice.bTouSeRice = false;
                return;
            }else if (nBwsArea >= nhdthr){
                sAlgRetRice.bHeiDianRice = true;    //为黑点米
                sAlgRetRice.bTouSeRice = false;
                return;
            }else{
                sAlgRetRice.bTouSeRice = true;    //透色粒、好米
            }

            sAlgRetRice.fZGMYellowAreaRate = _MyZGMRegYellow(ori_img, sAlgRetRice.bwMat, int_row, int_col, fDarkYellowThr, sAlgRetRice);
            sAlgRetRice.fZGMYellowAreaRate /= 100.0;
            if (sAlgRetRice.fZGMYellowAreaRate >= fZGMYellowThr)
            {
                sAlgRetRice.bDarkYellowRice = true;    //是黄米
            }

            //白、黄可交叉，是白则不是好
            sAlgRetRice.fZGMWhiteAreaRate = 0.0;
            sAlgRetRice.fZGMWhiteAreaRate = _Get850Feature(sAlgRetRice.InfraMat, sAlgRetRice.bwMat, nZGMWhiteThr, int_row, int_col, sAlgRetRice.best_angle);
            sAlgRetRice.fZGMWhiteAreaRate /= 100.0;
            if (sAlgRetRice.fZGMWhiteAreaRate > 0.0){
                //白蒸谷米米
                sAlgRetRice.bZGMWhiteRice = true;
            }
        }
        //透色粒判断是否为蜜蜡米
        if(sAlgRetRice.bTouSeRice){
            double fHTGray1 = 0.0, fHTGray2 = 0.0, fHTGray3 = 0.0;
            fHTGray2 = getHTGrayFast(ori_img, sAlgRetRice, fNGray, 2);
            fHTGray3 = getHTGrayFast(ori_img, sAlgRetRice, fNGray, 3);
            fHTGray1 = sAlgRetRice.fRiceGray;
            sAlgRetRice.fHoneyRiceGray = min(fHTGray1, min(fHTGray2, fHTGray3));
            if(sAlgRetRice.fHoneyRiceGray <= fHoneyRiceGrayThr1){
                sAlgRetRice.bHoneyRice = true;    //是重度蜜蜡色米（泰国：HoneyRice）
                sAlgRetRice.bTouSeRice = false;    //透色粒、好米
            }else if(sAlgRetRice.fHoneyRiceGray <= fHoneyRiceGrayThr2){
                sAlgRetRice.bLightHoneyRice = true;    //是轻度蜜蜡色米（泰国：LightHoneyRice）
                sAlgRetRice.bTouSeRice = false;    //透色粒、好米
            }else{
                sAlgRetRice.bTouSeRice = true;    //透色粒、好米
            }
        }
    }else{
        //! 3、分割推理结果后处理
        Mat mat_embroy_img = Mat::zeros(int_row, int_col, CV_8UC1);
        Mat mat_lesion_img = Mat::zeros(int_row, int_col, CV_8UC1);
        Mat mat_line_img = Mat::zeros(int_row, int_col, CV_8UC1);
        Mat mat_out_line_img = Mat::zeros(int_row, int_col, CV_8UC1);
        Mat mat_white_img = Mat::zeros(int_row, int_col, CV_8UC1);
        _MySegmentProcess(ori_img, segOutMat, sAlgRetRice.bwMat, int_row, int_col, sAlgRetRice.best_angle, sAlgRetRice, mat_embroy_img, mat_lesion_img, mat_line_img, mat_out_line_img, mat_white_img, nLesionThr1);
        //imwrite("white.png", mat_white_img);
        //imwrite("lesion.png", mat_lesion_img);
        //imwrite("embroy.png", mat_embroy_img);
        //imwrite("line.png", mat_line_img);

        //test
        //cout<<"lesionareae = "<<sAlgRetRice.nLesionArea<<endl;
        //cout<<"whitereae = "<<sAlgRetRice.nWhiteArea<<endl;
        //printf("MySegment\n");

        //! 预测为背线米
        if (sAlgRetRice.nLineArea > 0)
        {
            printf("BXReg\n");
            sAlgRetRice.bLineRice = _MyPredictRegBackLine(ori_img, mat_line_img, mat_out_line_img, int_row, int_col, fRedLineThr, sAlgRetRice);
        }
        //! 预测为留胚米
        if (sAlgRetRice.nEmbroyArea > 0)
        {
            printf("LPReg\n");
            sAlgRetRice.bEmbroyRice = _MyPredictRegEmbroy(ori_img, mat_embroy_img, int_row, int_col, sAlgRetRice);
        }
        //! 预测为病斑米
        if (sAlgRetRice.nLesionArea > 0)
        {
            printf("BBReg\n");
            sAlgRetRice.bLesionRice = _MyPredictRegLesion(ori_img, mat_lesion_img, sAlgRetRice.mat_line_dst_img, int_row, int_col, sAlgRetRice);
        }

        cout<<"whitereae1 = "<<sAlgRetRice.nWhiteArea<<endl;

        //! 预测为白米(姿态异常不识别白)
        if (sAlgRetRice.nWhiteArea > 0){
            printf("BReg\n");
            sAlgRetRice.bWhiteRice = _MyPredictRegWhite(sAlgRetRice.InfraMat, sAlgRetRice.bwMat, mat_white_img, int_row, int_col, sAlgRetRice.best_angle, sAlgRetRice);
            if (sAlgRetRice.bWhiteRice && sAlgRetRice.bPosture && sAlgRetRice.fWhiteRate < fwhite_rate && !sAlgRetRice.bBrokenRice){
                sAlgRetRice.bPstWhit = true;
                sAlgRetRice.bWhiteRice = false;
                return;
            }
        }
        if ((sAlgRetRice.nWhiteArea == 0 || !sAlgRetRice.bWhiteRice) && isBellyWhiteRice){
            cout<<"bianbai1"<<endl;
            Mat bellyWhiteImg = Mat::zeros(int_row, int_col, CV_8UC1);
            bellyWhiteImg =  _MyPredictRegBellyWhite(sAlgRetRice.InfraMat, sAlgRetRice.bwMat, mat_white_img, vecMasks, vecBoxes, int_row, int_col, sAlgRetRice.best_angle);
            int bellywhiteArea = countNonZero(bellyWhiteImg);
            cout<<"bellywhiteArea = "<<bellywhiteArea<<endl;

            if (bellywhiteArea > 0)
            {
                sAlgRetRice.bEdgeWhiteRice = _MyPredictRegWhite(sAlgRetRice.InfraMat, sAlgRetRice.bwMat, bellyWhiteImg, int_row, int_col, sAlgRetRice.best_angle, sAlgRetRice);
                if (sAlgRetRice.bEdgeWhiteRice && sAlgRetRice.bPosture && sAlgRetRice.fWhiteRate < fwhite_rate && !sAlgRetRice.bBrokenRice)
                {
                    sAlgRetRice.bPstWhit = true;
                    sAlgRetRice.bEdgeWhiteRice = false;
                    return;
                }
            }
        }

        /*if (sAlgRetRice.nWhiteArea == 0 && isBellyWhiteRice){  //判断边白
            cout<<"bianbai1"<<endl;
            Mat bellyWhiteImg = Mat::zeros(int_row, int_col, CV_8UC1);
            bellyWhiteImg =  _MyPredictRegBellyWhite(sAlgRetRice.InfraMat, sAlgRetRice.bwMat, mat_white_img, nBellyWhiteThr, int_row, int_col, sAlgRetRice.best_angle);
            int bellywhiteArea = countNonZero(bellyWhiteImg);
            cout<<"bellywhiteArea = "<<bellywhiteArea<<endl;

            if (bellywhiteArea > 0)
            {
                sAlgRetRice.bEdgeWhiteRice = _MyPredictRegWhite(sAlgRetRice.InfraMat, sAlgRetRice.bwMat, bellyWhiteImg, int_row, int_col, sAlgRetRice.best_angle, sAlgRetRice);
                if (sAlgRetRice.bEdgeWhiteRice && sAlgRetRice.bPosture && sAlgRetRice.fWhiteRate < fwhite_rate && !sAlgRetRice.bBrokenRice)
                {
                    sAlgRetRice.bPstWhit = true;
                    sAlgRetRice.bEdgeWhiteRice = false;
                    return;
                }else {
                    sAlgRetRice.bWhiteRice = sAlgRetRice.bEdgeWhiteRice;
                }
            }
        }else{
            if (sAlgRetRice.nWhiteArea > 0)
            {
                printf("BReg\n");
                sAlgRetRice.bWhiteRice = _MyPredictRegWhite(sAlgRetRice.InfraMat, sAlgRetRice.bwMat, mat_white_img, int_row, int_col, sAlgRetRice.best_angle, sAlgRetRice);
                if (sAlgRetRice.bWhiteRice && sAlgRetRice.bPosture && sAlgRetRice.fWhiteRate < fwhite_rate && !sAlgRetRice.bBrokenRice)
                {
                    sAlgRetRice.bPstWhit = true;
                    sAlgRetRice.bWhiteRice = false;
                    return;
                }
            }
        }*/
        //imwrite("liupei_img.png", sAlgRetRice.mat_embroy_dst_img);
        //imwrite("line_img.png", sAlgRetRice.mat_line_dst_img);
        //imwrite("bb.png", sAlgRetRice.mat_lesion_dst_img);

        /*******************************************************/
        /*! 暗米、黄米、透明米LR模型分类 */
        string slabel = "unknown";
        if (isBoolDark) {
            //cout << "暗米占比 = " << sAlgRetRice.fLRDarkRate << endl;
            //cout << "透明占比 = " << sAlgRetRice.fLRTransRate << endl;
            //cout << "黄占比 = " << sAlgRetRice.fLRYellowRate << endl;
            //根据设定比例确定类别
            double ratemax = max(sAlgRetRice.fLRDarkRate, sAlgRetRice.fLRTransRate);
            ratemax = max(ratemax, sAlgRetRice.fLRYellowRate);

            if (ratemax == sAlgRetRice.fLRDarkRate){
                slabel = "dark";
            }else if (ratemax == sAlgRetRice.fLRTransRate){
                if (sAlgRetRice.fLRDarkRate > 15.0){
                    slabel = "dark";
                }else {
                    slabel = "transparent";
                }
            }else if (ratemax == sAlgRetRice.fLRYellowRate) {;
                slabel = "yellow";
            }
        }

        /*******************************************************/
        /*! 识别黄米 */
        if (slabel != "dark")    //整白不参与黄米识别
        {
            //! 识别深黄米
            Mat mat_ly_img;
            float fLYellowRate = 0.0;    //深黄识别区域色差值
            if (_MyPredictRegYellow(ori_img, sAlgRetRice.bwMat, int_row, int_col, fDeepYellowThr, fYellowThr, sAlgRetRice, mat_ly_img, fLYellowRate))
            {
                sAlgRetRice.bYellowRice = true;    //是深黄米
            }
            else
            {
                //cout <<"huang = "<< fLYellowRate <<endl;
                //imwrite("huang.png", mat_LY_IMG);
                //! 识别浅黄米
                sAlgRetRice.bLightYellowRice = _MyPredictRegLightYellow(ori_img, sAlgRetRice.bwMat, mat_ly_img, int_row, int_col, fLYellowRate, sAlgRetRice);
            }
        }

        /*******************************************************/
        /*! 识别暗头米 */
        if (!sAlgRetRice.bLightYellowRice && !sAlgRetRice.bYellowRice) {
//            sAlgRetRice.fDarkImgRate = 0.0;
            //sAlgRetRice.fDarkImgRate = _MyDarkImgReg(ori_img, sAlgRetRice.bwMat, int_row, int_col, sAlgRetRice);
            //cout<<"fDarkImgRate"<<sAlgRetRice.fDarkImgRate<<endl;
            double fHTGray1 = 0.0, fHTGray2 = 0.0, fHTGray3 = 0.0;
            fHTGray2 = getHTGrayFast(ori_img, sAlgRetRice, fNGray, 2);
            fHTGray3 = getHTGrayFast(ori_img, sAlgRetRice, fNGray, 3);
            fHTGray1 = sAlgRetRice.fRiceGray;
            sAlgRetRice.fDarkImgHT = min(fHTGray1, min(fHTGray2, fHTGray3));
            if(sAlgRetRice.fDarkImgHT < fDeepDarkThr){
                sAlgRetRice.bDeepDarkRice = true;    //重度暗米米
            }else if(sAlgRetRice.fDarkImgHT < fMildDarkThr){
                sAlgRetRice.bMildDarkRice = true;    //轻度暗米
            }else{
                sAlgRetRice.bDarkRice = false;    //非暗米
            }
        }

        /*! 识别透明米 */
        if ((!sAlgRetRice.bLesionRice && !sAlgRetRice.bWhiteRice && !sAlgRetRice.bLightYellowRice && !sAlgRetRice.bYellowRice) || (isBoolQYS &&
                                                                                                                                   !sAlgRetRice.bLesionRice && !sAlgRetRice.bWhiteRice && !sAlgRetRice.bLightYellowRice && !sAlgRetRice.bYellowRice && !sAlgRetRice.bDarkRice))
        {
            sAlgRetRice.bTransparnet = true;
//        Mat hsv_img;
//        cvtColor(ori_img, hsv_img, COLOR_RGB2HSV);
//        vector<Mat> channels;
//        split(hsv_img, channels);
//        Mat v_img = channels[2];
//        sAlgRetRice.nTransparnetGray = mean(v_img, sAlgRetRice.bwMat)[0];
        }
    }

}

/*******************************************************
*Function:   化验室分割图像后处理
*Input:
*            ori_img              输入RGB图像
*            infra_img            输入N图像
*            int_white_angle      输入最佳角度
*Output:
*            out_img              输出结果图像
*Modify:[ADD] BY ZSC(02622) 2022/10/27
*******************************************************/
void ScreenCustom::MyfvA2::_MySegmentProcess(Mat rgb_img, Mat &ori_img, Mat bw_img, int int_row, int int_col, int int_best_angle, structAlgRetRice &sAlgRetRice, Mat &mat_embroy_img, Mat &mat_lesion_img, Mat &mat_line_img, Mat &mat_out_line_img, Mat &mat_white_img, int nLesionThr1)
{
    //初始化
    sAlgRetRice.nEmbroyArea = 0, sAlgRetRice.nLesionArea = 0, sAlgRetRice.nLineArea = 0, sAlgRetRice.nWhiteArea = 0;
    int int_newcol = int_col + 128;
    uchar *uchar_bw_data;
    uchar *uchar_embroy_data;
    uchar *uchar_lesion_data;
    uchar *uchar_line_data;
    uchar *uchar_out_line_data;
    uchar *uchar_white_data;
    uchar *uchar_input_data;

    // 预计算常量
    const int int_best_angle_offset = (4 - int_best_angle) * 128;

    //病斑、背线和留胚识别区域判断
    for (int int_i = 0; int_i < int_row; int_i++)
    {
        uchar_input_data = ori_img.ptr<uchar>(int_i);
        uchar_bw_data = bw_img.ptr<uchar>(int_i);
        uchar_white_data = mat_white_img.ptr<uchar>(int_i);
        uchar_lesion_data = mat_lesion_img.ptr<uchar>(int_i);
        uchar_line_data = mat_line_img.ptr<uchar>(int_i);
        uchar_out_line_data= mat_out_line_img.ptr<uchar>(int_i);
        uchar_embroy_data = mat_embroy_img.ptr<uchar>(int_i);
        for (int int_j = 0; int_j < int_newcol; int_j++){
            int score = uchar_input_data[int_j];
            if (int_j < 384){
                if (uchar_bw_data[int_j] == 255){
                    //颜色识别病斑
                    int int_val = 0;
                    int_val = rgb_img.at<Vec3b>(int_i, int_j)[2];

                    //test
                    /*if (int_i == 73 && int_j == 72){
                        int c = 1;
                        printf("int_val:%d  ;nLesionThr1:%d\n", int_val, nLesionThr1);
                    }
                    if (int_val < nLesionThr1 && int_j != 0 && int_j != 128 && int_j != 256 && score != 1 && score != 3)
                    {
                        uchar_lesion_data[int_j] = 255;
                        sAlgRetRice.nLesionArea++;
                    }*/
                    if (score == 1) {
                        uchar_embroy_data[int_j] = 255;
                        sAlgRetRice.nEmbroyArea++;
                    }else if (score == 2) {
                        if (uchar_lesion_data[int_j] != 255)
                        {
                            uchar_lesion_data[int_j] = 255;
                            sAlgRetRice.nLesionArea++;
                        }
                    }else if (score == 3) {
                        uchar_line_data[int_j] = 255;
                        sAlgRetRice.nLineArea++;
                    }
                }else if (score == 3){
                    uchar_out_line_data[int_j] = 255;
                    sAlgRetRice.nLineArea++;
                }

            }else
            {
                if (int_j > 384 && score == 4 && uchar_bw_data[int_j - int_best_angle_offset] == 255)
                {
                    uchar_white_data[int_j - (4 - int_best_angle) * 128] = 255;
                    sAlgRetRice.nWhiteArea++;
                }
            }
        }
    }
    //imwrite("test_img.png", mat_test_img);

}

/*******************************************************
*Function:   识别背线米(true:是背线米)
*Input:
*            mat_ori_img         输入RGB图像
*            mat_des_img         输入深度识别图像
*            int_row，int_col    输入图像的行列值
*            double_thr          输入背线长度阈值
*Output:
*            sAlgRetRice.mat_line_dst_img    输出的结果图像
*Modify:[ADD] BY ZSC 2025/06/06
*******************************************************/
bool ScreenCustom::MyfvA2::_MyPredictRegBackLine(Mat &mat_ori_img, Mat &mat_des_img, Mat &mat_out_des_img, int int_row, int int_col, double fRedLineThr, structAlgRetRice &sAlgRetRice)
{
    //! 1、初始化
    bool flag = false;            //是否为背线米标签
    int int_connect_num = 0;      //连通域个数
    int int_line_dst_area = 0;    //背线识别区域面积
    double fmaxlength = 0.0;      //背线长度
    int int_gray = 0;             //背线识别区域灰度
    double fLineRBGray = 0.0;     //背线识别区域色差值
    int rbSum = 0;
    sAlgRetRice.mat_line_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);    //背线识别结果二值图像
    uchar *uchar_des_data;
    uchar *uchar_new_test_img = new uchar[int_row * int_col];
    unsigned int *int_label_map_tmp = new unsigned int[int_row * int_col];
    uchar *uchar_temp_img1 = new uchar[int_row * int_col];

    //bitwise_and
    Mat element = getStructuringElement(MORPH_RECT, Size(7, 7));
    Mat mat_line_img = Mat::zeros(int_row, int_col, CV_8UC1);
    morphologyEx(mat_out_des_img, mat_line_img, MORPH_DILATE, element);
    Mat mat_result_img1 = Mat::zeros(int_row, int_col, CV_8UC1);
    Mat mat_result_img2 = Mat::zeros(int_row, int_col, CV_8UC1);
    bitwise_and(mat_line_img, sAlgRetRice.bwMat, mat_result_img1);
    bitwise_or(mat_result_img1, mat_des_img, mat_result_img2);

    //! 2、拟合直线判断背线
    Mat mat_des_img1 = Mat::zeros(int_row, int_col, CV_8UC1);
    memcpy(mat_des_img1.data, mat_result_img2.data, int_row * int_col);
    vector<Vec4i> lines;
    HoughLinesP(mat_des_img1, lines, 1, CV_PI / 180, 6, 3, 15);
    for (size_t i = 0; i < lines.size(); i++)
    {
        Vec4i I = lines[i];
        line(mat_des_img1, Point(I[0], I[1]), Point(I[2], I[3]), Scalar(255, 255, 255), 1);

    }

    //! 3、求连通域
    uchar *uchar_dst_line_data;
    uchar *uchar_dst_img = new uchar[int_row * int_col];
    memset(uchar_dst_img, 0, int_row * int_col);
    memcpy(uchar_dst_img, mat_des_img1.data, int_row * int_col);
    unsigned int *int_label_map = new unsigned int[int_row * int_col];
    RegionLabel(uchar_dst_img, int_label_map, int_connect_num, int_row, int_col);
    uchar *uchar_temp_img = new uchar[int_row * int_col];
    //memset(uchar_temp_img, 0, int_row * int_col);
    for (int int_n = 1; int_n <= int_connect_num; int_n++)
    {
        vector<Point> contours;
        double double_diagonal = 0.0;
        memset(uchar_temp_img, 0, int_row * int_col);
        for (int int_i = 0; int_i < int_row; int_i++)
        {
            for (int int_j = 0; int_j < int_col; int_j++)
            {
                if (int_label_map[int_i * int_col + int_j] == int_n)
                {
                    uchar_temp_img[int_i * int_col + int_j] = 255;    //单个连通域

                    Point point;
                    point.x = int_j;
                    point.y = int_i;
                    contours.push_back(point);
                }
            }
        }
        //求连通域最小外接矩形
        RotatedRect box = minAreaRect(Mat(contours));
        double double_h = box.size.height;
        double double_w = box.size.width;
        double double_rate = 0.0;
        if (double_w == 0)
        {
            double_w = 1;
        }
        if (double_h == 0)
        {
            double_h = 1;
        }

        if (double_h > 0 && double_w > 0)
        {
            if (double_h > double_w)
            {
                double_rate = 1.0 * double_h / double_w;
                double_diagonal = double_h;
            }
            else
            {
                double_rate = 1.0 * double_w / double_h;
                double_diagonal = double_w;
            }
        }

        //计算最小外接圆
        Point2f center;
        float radius = 0;
        minEnclosingCircle(Mat(contours), center, radius);
        float fCircleRate = contours.size() / (3.14* radius * radius);
        //cout<< "lwrate = " <<double_rate<<endl;
        //cout<< "fCirlceRate = "<< fCircleRate<<endl;
        if (double_rate < 1.6 && fCircleRate > 0.75)
        {
            double_diagonal = 0.0;    //删除背线的误识别
        }
        if (double_diagonal > 0.0)
        {
            flag = true;    //是背线米

            //求真实连通域的长度
            Mat test_img = Mat::zeros(int_row, int_col, CV_8UC1);
            memcpy(test_img.data, uchar_temp_img, int_row * int_col);
            Mat new_test_img = Mat::zeros(int_row, int_col, CV_8UC1);
            bitwise_and(test_img, mat_des_img, new_test_img);
            memcpy(uchar_new_test_img, new_test_img.data, int_row * int_col);

            double_diagonal = 0.0;
            int int_tmp_connect_num = 0;      //连通域个数
            RegionLabel(uchar_new_test_img, int_label_map_tmp, int_tmp_connect_num, int_row, int_col);
            for(int int_k = 1; int_k <= int_tmp_connect_num; int_k++){

                double double_diagonal_tmp = 0.0;
                vector<Point> contours_tmp;
                memset(uchar_temp_img1, 0, int_row * int_col);
                for (int int_x = 0; int_x < int_row; int_x++)
                {
                    for (int int_y = 0; int_y < int_col; int_y++)
                    {
                        if (int_label_map_tmp[int_x * int_col + int_y] == int_k)
                        {
                            uchar_temp_img1[int_x * int_col + int_y] = 255;    //单个连通域

                            Point point_tmp;
                            point_tmp.x = int_y;
                            point_tmp.y = int_x;
                            contours_tmp.push_back(point_tmp);
                        }
                    }
                }
                //求该连通域最小外接矩形
                RotatedRect box_tmp = minAreaRect(Mat(contours_tmp));
                double double_h_tmp = 0.0;
                double_h_tmp = box_tmp.size.height;
                double double_w_tmp = 0.0;
                double_w_tmp = box_tmp.size.width;
                if (double_w_tmp == 0)
                {
                    double_w_tmp = 1;
                }
                if (double_h_tmp == 0)
                {
                    double_h_tmp = 1;
                }

                if (double_h_tmp > 0 && double_w_tmp > 0)
                {
                    if (double_h_tmp > double_w_tmp)
                    {
                        double_diagonal_tmp = double_h_tmp;
                    }
                    else
                    {
                        double_diagonal_tmp = double_w_tmp;
                    }
                }

                //累加不同背线连通域的长度
                double_diagonal = double_diagonal + double_diagonal_tmp;
            }

            if (double_diagonal > fmaxlength)    //找背线的最大长度
            {
                fmaxlength = double_diagonal;
            }
            for (int int_x = 0; int_x < int_row; int_x++)
            {
                uchar_dst_line_data = sAlgRetRice.mat_line_dst_img.ptr<uchar>(int_x);
                uchar_des_data = mat_result_img2.ptr<uchar>(int_x);
                for (int int_y = 0; int_y < int_col; int_y++)
                {
                    if (uchar_temp_img[int_x * int_col + int_y] == 255 && uchar_des_data[int_y] == 255)
                    {
                        int_line_dst_area++;
                        uchar_dst_line_data[int_y] = 255;
                        int_gray = int_gray + mat_ori_img.at<Vec3b>(int_x, int_y)[0];

                        rbSum = mat_ori_img.at<Vec3b>(int_x, int_y)[0] + mat_ori_img.at<Vec3b>(int_x, int_y)[2];
                        double frbval = rbSum > 0 ? (100.0 * mat_ori_img.at<Vec3b>(int_x, int_y)[0] / rbSum) : 0.0;
                        fLineRBGray = fLineRBGray + frbval;
                    }
                }
            }

        }
    }

    //输出背线米识别区域面积
    if (flag)
    {
        //! 红背线和其他背线区分
        string result = _MyRedlineReg(mat_ori_img, sAlgRetRice.mat_line_dst_img, fRedLineThr);
        if(result == "red_line"){
            sAlgRetRice.bRedLineRice = true;  //红线米
        }else{
            sAlgRetRice.bOtherLineRice = true;  //其他背线
        }

        sAlgRetRice.nLineArea = int_line_dst_area;                      //背线识别区域面积
        sAlgRetRice.fLineLength = fmaxlength;                           //背线长度
        if(int_line_dst_area > 0){
            sAlgRetRice.nLineGray = (int)(int_gray / int_line_dst_area);    //背线的灰度值
            sAlgRetRice.fLineRBGray = 1.0 * fLineRBGray/ int_line_dst_area;    //背线的色差值
        }else{
            sAlgRetRice.nLineGray = 0;
            sAlgRetRice.fLineRBGray = 0.0;
        }
        //cout<< "linelength =  "<< fmaxlength<<endl;
        //cout<<"linrGray = "<< sAlgRetRice.nLineGray<<endl;
    }else{
        sAlgRetRice.nLineArea = 0;
        sAlgRetRice.fLineLength = 0;
        sAlgRetRice.nLineGray = 0;
        sAlgRetRice.fLineRBGray = 0.0;
    }

    //释放内存
    delete[]uchar_temp_img;
    uchar_temp_img = NULL;
    delete[]uchar_dst_img;
    uchar_dst_img = NULL;
    delete[]int_label_map;
    int_label_map = NULL;

    delete[]uchar_new_test_img;
    uchar_new_test_img = NULL;
    delete[]int_label_map_tmp;
    int_label_map_tmp = NULL;
    delete[]uchar_temp_img1;
    uchar_temp_img1 = NULL;

    return flag;
}

/*******************************************************
*Function:   识别留胚米（true:是留胚米）
*Input:
*            mat_rgb_img         输入原RGB图像
*            mat_dst_img         输入深度识别图像
*            int_row，int_col    输入图像的行列值
*Output:
*            sAlgRetRice.mat_embroy_dst_img  输出留胚米二值图像
*Modify:[ADD] BY ZSC 2022/10/28
*******************************************************/
bool ScreenCustom::MyfvA2::_MyPredictRegEmbroy(Mat &mat_rgb_img, Mat &mat_dst_img, int int_row, int int_col, structAlgRetRice &sAlgRetRice)
{
    //初始化
    bool flag = false;                      //是否为留胚标志
    int int_embroy_area = 0;                //当前米粒留胚识别面积
    int int_embroy_area1 = 0;               //留胚相机1的米粒面积
    int int_embroy_area2 = 0;               //留胚相机2的米粒面积
    int int_embroy_area3 = 0;               //留胚相机3的米粒面积
    sAlgRetRice.nEmbroyGray = 0.0;            //留胚的灰度值
    sAlgRetRice.mat_embroy_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);    //留胚识别结果二值图
    memcpy(sAlgRetRice.mat_embroy_dst_img.data, mat_dst_img.data, int_row * int_col);

    uchar *uchar_tmp_data;
    if (sAlgRetRice.nLineArea > 0)
    {
        Mat element = getStructuringElement(MORPH_RECT, Size(3, 3));
        Mat mat_line_img = Mat::zeros(int_row, int_col, CV_8UC1);
        morphologyEx(sAlgRetRice.mat_line_dst_img, mat_line_img, MORPH_DILATE, element);

        //背线误识别区域
        uchar *uchar_dst_data;
        uchar *uchar_line_data;
        for (int int_i = 0; int_i < int_row; int_i++)
        {
            uchar_tmp_data = sAlgRetRice.mat_embroy_dst_img.ptr<uchar>(int_i);
            uchar_dst_data = mat_dst_img.ptr<uchar>(int_i);
            uchar_line_data = mat_line_img.ptr<uchar>(int_i);
            for (int int_j = 0; int_j < int_col; int_j++)
            {
                if (uchar_dst_data[int_j] == 255 && uchar_line_data[int_j] == 255)
                {
                    uchar_tmp_data[int_j] = 0;
                }
            }
        }
    }

    float int_gray_total = 0.0;
    for (int int_i = 0; int_i < int_row; int_i++)
    {
        uchar_tmp_data = sAlgRetRice.mat_embroy_dst_img.ptr<uchar>(int_i);
        for (int int_j = 0; int_j < int_col; int_j++)
        {
            if (uchar_tmp_data[int_j] == 255)
            {
                //strPixel pixel;
                //pixel.nX = int_j;
                //pixel.nY = int_i;
                //sAlgRetRice.pixInfo.embroy_pix.push_back(pixel);

                int_embroy_area++;
                int int_val = 0;
                int int_val_b = 0;
                int_val = mat_rgb_img.at<Vec3b>(int_i, int_j)[0];
                int_val_b = mat_rgb_img.at<Vec3b>(int_i, int_j)[2];
                //计算每个角度留胚识别面积
                if (int_j < 128)
                {
                    int_embroy_area1++;
                }
                else
                {
                    if (int_j < 256)
                    {
                        int_embroy_area2++;
                    }
                    else
                    {
                        int_embroy_area3++;
                    }
                }
                int_gray_total += int_val_b;
            }
        }
    }

    //留皮度计算分母处理
    if (int_embroy_area1 != 0)
    {
        flag = true;
        sAlgRetRice.nEmbroyNum += 1;
    }
    if (int_embroy_area2 != 0)
    {
        flag = true;
        sAlgRetRice.nEmbroyNum += 1;
    }
    if (int_embroy_area3 != 0)
    {
        flag = true;
        sAlgRetRice.nEmbroyNum += 1;
    }

    //cout<< "embroy1 = "<< int_embroy_area1<<endl;
    //cout<< "embroy2 = "<< int_embroy_area2<<endl;
    //cout<< "embroy3 = "<< int_embroy_area3<<endl;
    //输出留胚部分的面积
    if (flag)
    {
        sAlgRetRice.nEmbroyArea = max(int_embroy_area1, max(int_embroy_area2, int_embroy_area3));
        sAlgRetRice.nEmbroyGray = (int_gray_total / (int_embroy_area1 + int_embroy_area2 + int_embroy_area3));
        //cout<<"EmbroyGray = "<< sAlgRetRice.nEmbroyGray<<endl;
    }
    else
    {
        sAlgRetRice.nEmbroyArea = 0;
    }

    return flag;
}

/*******************************************************
*Function:   识别病斑米（true:是病斑米）
*Input:
*            mat_rgb_img         输入原RGB图像
*            mat_bwimg           输入的二值图像
*            mat_dst_img         输入深度识别图像
*            int_lesion_area_thr 输入病斑面积阈值
*            int_row，int_col    输入图像的行列值
*Output:
*            mat_lesion_dst_img  输出病斑米结果二值图像
*Modify:[ADD] BY ZSC 2022/07/22
*******************************************************/
bool ScreenCustom::MyfvA2::_MyPredictRegLesion(Mat &mat_rgb_img, Mat &mat_dst_img, Mat mat_dst_line_img, int int_row, int int_col, structAlgRetRice &sAlgRetRice)
{

    printf("lesion1\n");
    //初始化
    bool flag = false;      //是否为病斑米标志
    int int_dst_area = 0;   //病斑米识别区域面积
    int int_gray = 0;       //病斑识别区灰度
    int int_gray1 = 0;
    int int_gray2 = 0;
    int int_gray3 = 0;
    int int_small_col = int_col / 3;
    uchar *uchar_tmp_data;
    sAlgRetRice.mat_lesion_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);
    memcpy(sAlgRetRice.mat_lesion_dst_img.data, mat_dst_img.data, int_row * int_col);
    Mat element = getStructuringElement(MORPH_RECT, Size(3, 3));

    //printf("lesion2");
    //cout<<"bbThr = "<< nLesionThr1<<endl;

    //留胚最大缺口处误识别的病斑去除
    if (sAlgRetRice.bHoleRice) {
        int int_notch_x = 0, int_notch_y = 0;
        int int_notch_x1 = 0, int_notch_y1 = 0;
        int int_notch_x2 = 0, int_notch_y2 = 0;
        int int_notch_x3 = 0, int_notch_y3 = 0;
        int int_notch_area1 = 0, int_notch_area2 = 0, int_notch_area3 = 0;
        FindMaxNotch(sAlgRetRice.bImg1, sAlgRetRice.box1, int_row, int_small_col, int_notch_x1, int_notch_y1, int_notch_area1);
        if(int_notch_y1 - int_notch_x1 > 16){
            int_notch_area1 = 0;
        }
        FindMaxNotch(sAlgRetRice.bImg2, sAlgRetRice.box2, int_row, int_small_col, int_notch_x2, int_notch_y2, int_notch_area2);
        if(int_notch_y2 - int_notch_x2 > 16){
            int_notch_area2 = 0;
        }
        FindMaxNotch(sAlgRetRice.bImg3, sAlgRetRice.box3, int_row, int_small_col, int_notch_x3, int_notch_y3, int_notch_area3);
        if(int_notch_y3 - int_notch_x3 > 16){
            int_notch_area3 = 0;
        }

        int notch_maxarea = 0;
        notch_maxarea = max(int_notch_area1, max(int_notch_area2, int_notch_area3));
        if(notch_maxarea > 0){
            if (notch_maxarea == int_notch_area1)
            {
                int_notch_x = int_notch_x1;
                int_notch_y = int_notch_y1;
            }
            else if (notch_maxarea == int_notch_area2)
            {
                int_notch_x = int_notch_x2;
                int_notch_y = int_notch_y2;
            }
            else if (notch_maxarea == int_notch_area3)
            {
                int_notch_x = int_notch_x3;
                int_notch_y = int_notch_y3;
            }
            uchar *uchar_dst_data;
            for (int int_i = int_notch_x; int_i < int_notch_y; int_i++)
            {
                uchar_tmp_data = sAlgRetRice.mat_lesion_dst_img.ptr<uchar>(int_i);
                uchar_dst_data = mat_dst_img.ptr<uchar>(int_i);
                for (int int_j = 0; int_j < int_col; int_j++)
                {
                    int int_val = 0;
                    int_val = mat_rgb_img.at<Vec3b>(int_i, int_j)[0];

                    if (uchar_dst_data[int_j] == 255 && int_val >= 70)
                    {
                        uchar_tmp_data[int_j] = 0;
                    }
                }
            }
        }
    }

//    imwrite("recg_bb.png",sAlgRetRice.mat_lesion_dst_img);

    if (sAlgRetRice.nLineArea > 0 || sAlgRetRice.nEmbroyArea > 0)
    {
        Mat element1 = getStructuringElement(MORPH_RECT, Size(9, 9));
        Mat mat_line_img = Mat::zeros(int_row, int_col, CV_8UC1);
        Mat mat_embroy_img = Mat::zeros(int_row, int_col, CV_8UC1);
        morphologyEx(mat_dst_line_img, mat_line_img, MORPH_DILATE, element1);
        morphologyEx(sAlgRetRice.mat_embroy_dst_img, mat_embroy_img, MORPH_DILATE, element1);

        //背线误识别区域
        uchar *uchar_line_data;
        uchar *uchar_embroy_data;
        for (int int_i = 0; int_i < int_row; int_i++)
        {
            uchar_embroy_data = mat_embroy_img.ptr<uchar>(int_i);
            uchar_tmp_data = sAlgRetRice.mat_lesion_dst_img.ptr<uchar>(int_i);
            uchar_line_data = mat_line_img.ptr<uchar>(int_i);
            for (int int_j = 0; int_j < int_col; int_j++)
            {
                if (uchar_tmp_data[int_j] == 255 && (uchar_embroy_data[int_j] == 255 || uchar_line_data[int_j] == 255))
                {
                    uchar_tmp_data[int_j] = 0;
                }
            }
        }
//        imwrite("mat_line.png",mat_line_img);
//        imwrite("recg_bb1.png",sAlgRetRice.mat_lesion_dst_img);
    }



    //删除小连通域,删除小于输入参数int_area_thr面积的识别区域，默认值设为5
    uchar *uchar_pure_img = new uchar[int_row * int_col];
    memset(uchar_pure_img, 0, int_row * int_col);
    memcpy(uchar_pure_img, sAlgRetRice.mat_lesion_dst_img.data, int_row * int_col);
    //DeleteSmallConnect(uchar_pure_img, int_lesion_area_thr, 510, int_row, int_col, 1);

    //imwrite("recg_bb.png",sAlgRetRice.mat_lesion_dst_img);

    //求连通域，判断长宽比
    int int_connect_num = 0;
    unsigned int *int_label_map = new unsigned int[int_row * int_col];
    RegionLabel(uchar_pure_img, int_label_map, int_connect_num, int_row, int_col);
    uchar *uchar_temp_img = new uchar[int_row * int_col];
    memset(uchar_temp_img, 0, int_row * int_col);
    Mat mat_dst_erode_img = Mat::zeros(int_row, int_col, CV_8UC1);
    uchar* uchar_dst_erode_data;
    //uchar *uchar_b_data;
    if (int_connect_num > 0)
    {
        for (int int_n = 1; int_n <= int_connect_num; int_n++)
        {
            vector<Point> contours;
            double double_diagonal = 0.0;
            int int_connect_area = 0;
            memset(uchar_temp_img, 0, int_row * int_col);
            for (int int_i = 0; int_i < int_row; int_i++)
            {
                for (int int_j = 0; int_j < int_col; int_j++)
                {
                    if (int_label_map[int_i * int_col + int_j] == int_n)
                    {
                        uchar_temp_img[int_i * int_col + int_j] = 255;
                        int_connect_area++;

                        Point point;
                        point.x = int_j;
                        point.y = int_i;

                        contours.push_back(point);
                    }
                }
            }

            //计算长宽比
            RotatedRect box = minAreaRect(Mat(contours));
            double double_h = box.size.height;
            double double_w = box.size.width;
            double double_min = 0.0;
            double double_rate = 0.0;
            if (double_h == 0)
            {
                double_h = 1;
            }
            if (double_w == 0)
            {
                double_w = 1;
            }
            if (double_h > double_w)
            {
                double_rate = 1.0 * double_h / double_w;
                double_diagonal = double_h;
                double_min = double_w;
            }
            else
            {
                double_rate = 1.0 * double_w / double_h;
                double_diagonal = double_w;
                double_min = double_h;
            }
            if (double_rate > 3.8 && double_min < 4.0 && double_diagonal >= 4.0)
            {
                for (int int_i = 0; int_i < int_row; int_i++)
                {
                    uchar_tmp_data = sAlgRetRice.mat_lesion_dst_img.ptr<uchar>(int_i);
                    for (int int_j = 0; int_j < int_col; int_j++)
                    {
                        if (uchar_temp_img[int_i * int_col + int_j] == 255)
                        {
                            //uchar_pure_img[int_i * int_col + int_j] = 0;
                            uchar_tmp_data[int_j] = 0;
                        }
                    }
                }
            } else{
                Mat mat_tmp_img = Mat::zeros(int_row, int_col, CV_8UC1);
                memcpy(mat_tmp_img.data, uchar_temp_img, int_row * int_col);
                Mat mat_erode_img = Mat::zeros(int_row, int_col, CV_8UC1);
                if (int_connect_area > 50){
                    morphologyEx(mat_tmp_img, mat_erode_img, MORPH_ERODE, element);
                } else{
                    mat_erode_img = mat_tmp_img;
                }
                uchar* uchar_erode_data;
                for (int int_i = 0; int_i < int_row; int_i++)
                {
                    uchar_erode_data = mat_erode_img.ptr<uchar>(int_i);
                    uchar_dst_erode_data = mat_dst_erode_img.ptr<uchar>(int_i);
                    for (int int_j = 0; int_j < int_col; int_j++)
                    {
                        if (uchar_temp_img[int_i * int_col + int_j] == 255 && uchar_erode_data[int_j] == 255)
                        {
                            //uchar_pure_img[int_i * int_col + int_j] = 0;
                            uchar_dst_erode_data[int_j] = 255;
                        }
                    }
                }
            }
        }
    }

    //memcpy(sAlgRetRice.mat_lesion_dst_img.data, uchar_pure_img, int_row * int_col);
    delete[] uchar_pure_img;
    delete[] int_label_map;
    delete[] uchar_temp_img;

    //计算病斑识别区域面积
    //int_dst_area = sum(sAlgRetRice.mat_lesion_dst_img)[0] / 255;

    //计算病斑识别区域灰度
    int int_area1 = 0;
    int int_area2 = 0;
    int int_area3 = 0;
    int int_area11= 0;
    int int_area22 = 0;
    int int_area33 = 0;
    int int_gray_r1= 0;
    int int_gray_r2 = 0;
    int int_gray_r3 = 0;

    float fgray_1 = 0.0;
    float fgray_2 = 0.0;
    float fgray_3 = 0.0;
    int int_gray11 = 0;
    int int_gray22 = 0;
    int int_gray33 = 0;

    for (int int_i = 0; int_i < int_row; int_i++)
    {
        uchar_tmp_data = sAlgRetRice.mat_lesion_dst_img.ptr<uchar>(int_i);
        uchar_dst_erode_data = mat_dst_erode_img.ptr<uchar>(int_i);
        for (int int_j = 0; int_j < int_col; int_j++)
        {
            int int_val = 0;
            int_val = mat_rgb_img.at<Vec3b>(int_i, int_j)[2];
            int int_val_r = 0;
            int_val_r = mat_rgb_img.at<Vec3b>(int_i, int_j)[0];
            if (uchar_tmp_data[int_j] == 255 && int_val > 145)
            {
                uchar_tmp_data[int_j] = 0;
            }
            else if (uchar_tmp_data[int_j] == 255 && int_val <= 145)
            {
                int_gray = int_gray + int_val;

                if (int_j < int_small_col)
                {
                    int_gray1 += int_val;
                    //fgray_1 += int_val;
                    //int_gray_r1 += int_val_r;
                    int_area1++;
                }
                else if (int_j < int_small_col * 2)
                {
                    int_gray2 += int_val;
                    //fgray_2 += int_val;
                    //int_gray_r2 += int_val_r;
                    int_area2++;
                }
                else if (int_j < int_small_col * 3)
                {
                    int_gray3 += int_val;
                    //fgray_3 += int_val;
                    //int_gray_r3 += int_val_r;
                    int_area3++;
                }
            }

            if (uchar_dst_erode_data[int_j] == 255 && int_val > 145){
                uchar_dst_erode_data[int_j] = 0;
            } else if (uchar_dst_erode_data[int_j] ==255 && int_val <= 145){
                //strPixel pixel;
                //pixel.nX = int_j;
                //pixel.nY = int_i;
                //sAlgRetRice.pixInfo.lesion_pix.push_back(pixel);

                if (int_j < int_small_col) {
                    int_gray11 += int_val;
                    fgray_1 += int_val;
                    int_gray_r1 += int_val_r;
                    int_area11++;
                } else if (int_j < int_small_col * 2) {
                    int_gray22 += int_val;
                    fgray_2 += int_val;
                    int_gray_r2 += int_val_r;
                    int_area22++;
                } else if (int_j < int_small_col * 3) {
                    int_gray33 += int_val;
                    fgray_3 += int_val;
                    int_gray_r3 += int_val_r;
                    int_area33++;
                }
            }
        }
    }

    int narea = int_area1 + int_area2 + int_area3;
    int ngray = (int)(int_gray / narea);
    if (int_area1 > 0){
        if (int_area11 > 0){
            int_gray1 = (int)(int_gray11 / int_area11);
        }
        else{
            int_gray1 = (int)(int_gray1 / int_area1);
        }
    }
    else{
        int_gray1 = 256;
    }
    if (int_area2 > 0){
        if (int_area22 > 0){
            int_gray2 = (int)(int_gray22 / int_area22);
        }
        else{
            int_gray2 = (int)(int_gray2 / int_area2);
        }
    }
    else{
        int_gray2 = 256;
    }
    if (int_area3 > 0){
        if (int_area33 > 0){
            int_gray3 = (int)(int_gray33 / int_area33);
        }
        else{
            int_gray3 = (int)(int_gray3 / int_area3);
        }
    }
    else{
        int_gray3 = 256;
    }

    int_dst_area = int_area1 + int_area2 + int_area3;
    //cout<<"area = "<<int_dst_area<<"gray = "<<ngray<<endl;

    if (int_dst_area > 0)
    {
        sAlgRetRice.nLesionGray = ngray;               //识别的病斑灰度值
        sAlgRetRice.nLesionArea = max(int_area1, max(int_area2, int_area3));    //识别的病斑最大面积
        flag = true;    //是病斑米
        //cout<<"lesionarea = "<< sAlgRetRice.nLesionArea<<endl;
        //cout<<"lesionFray = "<< sAlgRetRice.nLesionGray <<endl;
    }else{
        sAlgRetRice.nLesionGray = 0;
        sAlgRetRice.nLesionArea = 0;
    }

    return flag;
}

/*******************************************************
*Function:   识别白米(true:是白米)
*Input:
*            mat_ori_img         输入RGB图像
*            mat_bw_img          输入物料二值图
*            mat_dst_img         输入深度识别图像
*            int_row，int_col    输入图像的行列值
*            int_best_angle      输入最佳角度位置标签
*Output:
*            mat_white_dst_img     输出的结果图像
*Modify:[ADD] BY ZSC 2022/10/31
*******************************************************/
bool ScreenCustom::MyfvA2::_MyPredictRegWhite(Mat &mat_ori_img, Mat &mat_bw_img, Mat &mat_dst_img, int int_row, int int_col, int int_best_angle, structAlgRetRice &sAlgRetRice)
{
    //初始化
    bool flag = false;        //判定是否为整白米标签
    int int_dst_area = 0;     //白米识别区域面积
    int int_bw_area = 0;      //白米识别角度物料面积
    int int_gray = 0;
    double double_rate = 0.0;
    sAlgRetRice.mat_white_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);           //保存图像

    //! 1.选取识别角度
    int int_col1 = 0;
    int int_col2 = 0;
    int int_notch_x = 0;
    int int_notch_y = 0;
    int int_notch_area = 0;
    if (int_best_angle == 1)
    {
        int_col1 = 0;
        int_col2 = 128;
        int_bw_area = sum(sAlgRetRice.bImg1)[0] / 255;
    }
    else
    {
        if (int_best_angle == 2)
        {
            int_col1 = 128;
            int_col2 = 256;
            int_bw_area = sum(sAlgRetRice.bImg2)[0] / 255;
        }
        else
        {
            int_col1 = 256;
            int_col2 = int_col;
            int_bw_area = sum(sAlgRetRice.bImg3)[0] / 255;
        }
    }
    Mat element = getStructuringElement(MORPH_RECT, Size(3, 3));
    vector<Point> contours1;
    //! 2.过纯度
    //Mat mat_pure_img = Mat::zeros(int_row, int_col, CV_8UC1);
    //RegPure(mat_dst_img, mat_bw_img, mat_pure_img, 4, 4, 6, int_row, int_col);
    Mat mat_pure_img = mat_dst_img;
    //imwrite("white1.png", mat_dst_img);

    //! 3保留留胚区域误识别
    //1.计算面积比
    int_dst_area = sum(mat_pure_img)[0] / 255;
    if (int_bw_area > 0)
    {
        double_rate = 1.0 * int_dst_area / int_bw_area;
    }
    //cout<<"ori_double_rate = "<<double_rate<<endl;
    //2.小区域则对胚头缺口区域保留
    uchar *uchar_tmp_data;
    uchar *uchar_embroy_data;
    if (double_rate < 0.45 && double_rate > 0.0){
        if (int_best_angle == 1) {
            FindMaxNotch(sAlgRetRice.bImg1, sAlgRetRice.box1, int_row, 128, int_notch_x, int_notch_y, int_notch_area);
        }
        else if (int_best_angle == 2) {
            FindMaxNotch(sAlgRetRice.bImg2, sAlgRetRice.box2, int_row, 128, int_notch_x, int_notch_y, int_notch_area);
        }
        else {
            FindMaxNotch(sAlgRetRice.bImg3, sAlgRetRice.box3, int_row, 128, int_notch_x, int_notch_y, int_notch_area);
        }
        //cout<<"int_notch_x = "<<int_notch_x<<endl;
        //cout<<"int_notch_y = "<<int_notch_y<<endl;
        for (int int_i = 0; int_i < int_row; int_i++)
        {
            uchar_tmp_data = mat_pure_img.ptr<uchar>(int_i);
            uchar_embroy_data = sAlgRetRice.mat_embroy_dst_img.ptr<uchar>(int_i);
            for (int int_j = 0; int_j < int_col; int_j++)
            {
                if (uchar_tmp_data[int_j] == 255 && ((int_i >= int_notch_x && int_i < int_notch_y) || uchar_embroy_data[int_j] == 255))
                {
                    uchar_tmp_data[int_j] = 0;
                    int_dst_area = int_dst_area - 1;
                }
            }
        }

    }
    //cout<<"int_dst_area = "<<int_dst_area<<endl;

    //腐蚀膨胀
    Mat mat_tmp_img = Mat::zeros(int_row, int_col, CV_8UC1);
    Mat bImg = Mat::zeros(int_row, int_col, CV_8UC1);
    //morphologyEx(mat_bw_img, bImg, MORPH_ERODE, element);
    bImg = mat_bw_img;
    //morphologyEx(mat_tmp_img, mat_tmp_img, MORPH_DILATE, element);

    //! 4.病斑区域不计算白
    cv::Mat result_simple = sAlgRetRice.mat_lesion_dst_img.clone();
    morphologyEx(result_simple, result_simple, MORPH_DILATE, element);
    cv::Mat condition = (result_simple == 255) & (mat_pure_img == 255); // 创建布尔掩码
    mat_pure_img.setTo(0, condition); // 将满足条件的位置置为0
    int_dst_area = sum(mat_pure_img)[0] / 255;

    //! 5.识别区域形状判断
    double double_min = 0.0;
    double double_hw = 0.0;
    int int_gray_area = 0;
    uchar *uchar_bw_data;
    //uchar *uchar_matbw_data;
    if (int_dst_area > 0){
        //1.保留最大连通域
        uchar *uchar_pure_img = new uchar[int_row * int_col];
        memset(uchar_pure_img, 0, int_row * int_col);
        uchar *uchar_pure_img1 = new uchar[int_row * int_col];
        memset(uchar_pure_img1, 0, int_row * int_col);
        memcpy(uchar_pure_img, mat_pure_img.data, int_row * int_col);
        RetainMaxConnect(uchar_pure_img, uchar_pure_img1, int_row, int_col);
        memcpy(mat_tmp_img.data, uchar_pure_img1, int_row *int_col);
        delete[]uchar_pure_img;
        delete[]uchar_pure_img1;
        //imwrite("white2.png", mat_tmp_img);

        //2.计算灰度长宽比
        for (int int_i = 0; int_i < int_row; int_i++)
        {
            //uchar_matbw_data = mat_bw_img.ptr<uchar>(int_i);
            uchar_bw_data = bImg.ptr<uchar>(int_i);
            uchar_tmp_data = mat_tmp_img.ptr<uchar>(int_i);
            for (int int_j = 0; int_j < int_col; int_j++)
            {
                if (uchar_bw_data[int_j] == 255 && uchar_tmp_data[int_j] == 255)
                {
                    Point point1;
                    point1.x = int_j;
                    point1.y = int_i;
                    contours1.push_back(point1);

                    int_gray_area++;
                    int_gray = int_gray + mat_ori_img.at<Vec3b>(int_i, int_j)[0];
                }
            }
        }

        double double_h =  0.0;
        double double_w = 0.0;
        if(contours1.size() > 0) {
            RotatedRect tmp_box2 = minAreaRect(Mat(contours1));
            double_h = tmp_box2.size.height;
            double_w = tmp_box2.size.width;
        }
        double double_diagonal = 0.0;
        if (double_h == 0)
        {
            double_h = 1;
        }
        if (double_w == 0)
        {
            double_w = 1;
        }
        if (double_h > double_w)
        {
            double_hw = 1.0 * double_h / double_w;
            double_diagonal = double_h;
            double_min = double_w;
        }
        else
        {
            double_hw = 1.0 * double_w / double_h;
            double_diagonal = double_w;
            double_min = double_h;
        }
    }
    //cout<<"double_hw =  "<< double_hw<<endl;
    //cout<<"double_min =  "<< double_min<<endl;
    //3.对于细长窄的误识别进行保留
    if (double_hw >= 3.5 && double_min < 6.5){
        memset(mat_tmp_img.data, 0, int_row * int_col);
        int_dst_area = 0;
    }

    //! 6.结果数据处理
    //1.判断第三角度是否为其它角度复制而来
    bool bThirdLabel = false;
    if (mat_ori_img.at<Vec3b>(1, 1)[0] == 255 && mat_ori_img.at<Vec3b>(1, 1)[1] == 255 && mat_ori_img.at<Vec3b>(1, 1)[2] == 255)
    {
        bThirdLabel = true;
    }

    //2.判定是否为白米
    int_dst_area = sum(mat_tmp_img)[0] / 255;
    if (int_dst_area > 0 && !bThirdLabel) //&& fAveGray < 185.0)
    {
        flag = true;              //是白米
        memcpy(sAlgRetRice.mat_white_dst_img.data, mat_tmp_img.data, int_row * int_col);
        double_rate = 1.0 * int_dst_area / int_bw_area;

        int int_area = int_dst_area;
        if (double_rate > 0.95 )
        {
            int_area = sAlgRetRice.nEveryRiceBestArea;
        }
        //sAlgRetRice.nWhiteDegreeArea = int_area; // (int)(double_area);          //计算垩白度的面积
        sAlgRetRice.nWhiteArea = int_area;                      //白米的识别区域面积
        sAlgRetRice.fWhiteRate = double_rate;                       //白区域面积占比 */
        sAlgRetRice.nWhiteGray = (int)(int_gray / int_gray_area);    //白的颜色深浅

        //test
        /*if (double_rate > 0.005){
        cout<<"whitegray = "<< sAlgRetRice.nWhiteGray<<endl;
        //cout<<"whitdstearea = "<< int_dst_area<<endl;
        cout<<"whitearea = "<< int_area<<endl;
        cout<<"w_rate = "<< double_rate<<endl;}
        imwrite("dst_white.png", mat_tmp_img);*/
    }
    else{
        sAlgRetRice.nWhiteArea = 0;
    }

    return flag;
}

/*******************************************************
*Function:   识别边白米(true:是边白米)
*Input:
*            mat_ori_img         输入RGB图像
*            mat_bw_img          输入物料二值图
*            mat_dst_img         输入深度识别图像
*            vecMasks,vecBoxes   输入实例分割的结果
*            int_row，int_col    输入图像的行列值
*            int_best_angle      输入最佳角度位置标签
*Output:
*            mat_white_dst_img     输出的结果图像
*Modify:[ADD] BY ZSC 2026/07/21
*******************************************************/
Mat ScreenCustom::MyfvA2::_MyPredictRegBellyWhite(Mat &mat_ori_img, Mat &mat_bw_img, Mat &mat_dst_img, const std::vector<cv::Mat>& vecMasks,
                                                  const std::vector<BBox>& vecBoxes, int nrow, int ncol, int int_best_angle)
{
    //! 初始化
    int nscol = ncol / 3;
    int int_dst_area = 0;     //白米识别区域面积

    //! 1.选取识别角度
    int int_col1 = 0;
    int int_col2 = 0;
    if (int_best_angle == 1){
        int_col1 = 0;
        int_col2 = 128;
    }else{
        if (int_best_angle == 2){
            int_col1 = 128;
            int_col2 = 256;
        }else{
            int_col1 = 256;
            int_col2 = ncol;
        }
    }

    //! 2.合并实例分割的结果
    // 创建与输入图像相同大小的全图掩码（8位单通道）
    Mat mat_belly_img = Mat::zeros(nrow, ncol, CV_8UC1);

    // 遍历每个实例掩码，将其绘制到全图上
    for (size_t i = 0; i < vecMasks.size(); ++i) {
        const cv::Mat& instMask = vecMasks[i];
        const BBox& box = vecBoxes[i];

        if (instMask.empty()) continue;

        // 根据box的坐标将实例掩码绘制到全图上
        int x1 = std::max(0, static_cast<int>(box.cx - box.bw / 2));
        int y1 = std::max(0, static_cast<int>(box.cy - box.bh / 2));
        int x2 = std::min(mat_ori_img.cols - 1, static_cast<int>(box.cx + box.bw / 2));
        int y2 = std::min(mat_ori_img.rows - 1, static_cast<int>(box.cy + box.bh / 2));
        cv::Rect roi(x1, y1, x2 - x1, y2 - y1);

        // 确保ROI有效
        if (roi.width <= 0 || roi.height <= 0) continue;

        // 调整实例掩码大小以匹配ROI
        cv::Mat resizedMask;
        cv::resize(instMask, resizedMask, roi.size(), 0, 0, cv::INTER_NEAREST);

        // 将实例掩码的非零像素复制到全图
        uchar *uchar_bw_data;
        for (int y = 0; y < resizedMask.rows; ++y) {
            uchar_bw_data = mat_bw_img.ptr<uchar>(y1 + y);
            for (int x = 0; x < resizedMask.cols; ++x) {
                if (x1 + x >= int_col1 && x1 + x < int_col2){
                    continue;
                }else{
                    if (uchar_bw_data[x1 + x] == 255 && resizedMask.at<uchar>(y, x) > 0) {
                        mat_belly_img.at<uchar>(y1 + y, x1 + x) = 255;
                    }
                }
            }
        }
    }

    //! 2.灰度识别
    /*vector <Mat> vec_channels;
    Mat mat_nimg;
    split(mat_ori_img, vec_channels);
    mat_nimg = vec_channels[0];

    Mat element = getStructuringElement(MORPH_RECT, Size(5, 5));
    Mat bw_img = Mat::zeros(nrow, ncol, CV_8UC1);
    morphologyEx(mat_bw_img, bw_img, MORPH_ERODE, element);

    Mat mat_belly_img = Mat::zeros(nrow, ncol, CV_8UC1);
    uchar *uchar_n_data;
    uchar *uchar_belly_data;
    uchar *uchar_bw_data;
    for (int int_i = 0; int_i < nrow; int_i++)
    {
        uchar_n_data = mat_nimg.ptr<uchar>(int_i);
        uchar_bw_data = bw_img.ptr<uchar>(int_i);
        uchar_belly_data = mat_belly_img.ptr<uchar>(int_i);
        for (int int_j = 0; int_j < ncol; int_j++)
        {
            if (int_j >= int_col1 && int_j < int_col2){
                continue;
            }else{
                if (uchar_bw_data[int_j] == 255 && uchar_n_data[int_j] < nBellyWhiteThr)
                {
                    uchar_belly_data[int_j] = 255;
                    int_dst_area = int_dst_area + 1;
                }
            }
        }
    }*/

    //! 3.合并最佳角度白的识别结果
    Mat result;
    bitwise_or(mat_dst_img, mat_belly_img, result);
    //imwrite("bianbai.png", mat_belly_img);

    //! 4.分角度保留最大连通域
    Mat whiteImg1 = result(Rect(0, 0, nscol, nrow));
    Mat whiteImg2 = result(Rect(nscol, 0, nscol, nrow));
    Mat whiteImg3 = result(Rect(2 * nscol, 0, nscol, nrow));
    //imwrite("whiteImg1.png", whiteImg1);
    //imwrite("whiteImg2.png", whiteImg2);

    // 定义输出 Mat，预先分配内存，避免 memcpy 到空指针
    Mat mat_tmp_img1(nrow, nscol, CV_8UC1, Scalar(0));
    Mat mat_tmp_img2(nrow, nscol, CV_8UC1, Scalar(0));
    Mat mat_tmp_img3(nrow, nscol, CV_8UC1, Scalar(0));

    // 3. 处理每个子图像 - 使用 [=] 捕获外部变量 nrow 和 nscol
    auto processAndRetainMax = [=](const Mat& img) -> Mat {
        int whiteArea = sum(img)[0] / 255;
        cout << "whiteArea: " << whiteArea << endl;
        if (whiteArea == 0) {
            return Mat::zeros(nrow, nscol, CV_8UC1); // 返回全黑
        }
        // 使用 OpenCV 内置函数保留最大连通域
        return RetainMaxConnectOpenCV(img);
    };

    //cout << "Img1 size: " << whiteImg1.size() << endl;
    //cout << "Img2 size: " << whiteImg2.size() << endl;
    //cout << "Img3 size: " << whiteImg3.size() << endl;
    mat_tmp_img1 = processAndRetainMax(whiteImg1);
    mat_tmp_img2 = processAndRetainMax(whiteImg2);
    mat_tmp_img3 = processAndRetainMax(whiteImg3);
    //cout << "mat_tmp_img1 size: " << mat_tmp_img1.size() << endl;
    //cout << "mat_tmp_img2 size: " << mat_tmp_img2.size() << endl;
    //cout << "mat_tmp_img3 size: " << mat_tmp_img3.size() << endl;

    //imwrite("tmpimg1.png", mat_tmp_img1);
    //imwrite("tmpimg2.png", mat_tmp_img2);

    // 合并
    Mat mergedResult;
    hconcat(mat_tmp_img1, mat_tmp_img2, mergedResult);
    hconcat(mergedResult, mat_tmp_img3, mergedResult);
    //imwrite("result.png", mergedResult);

    return mergedResult;
}

/*******************************************************
*Function:   识别深黄米(true:是深黄米)
*Input:
*            mat_ori_img         输入的G分量图像
*            mat_bwimg           输入的二值图像
*            int_row，int_col    输入图像的行列值
*            double_thr          输入的色选阈值
*Output:
*            mat_yellow_dst_img     输出的结果图像
*Modify:[ADD] BY ZSC 2022/10/31
*******************************************************/
bool ScreenCustom::MyfvA2::_MyPredictRegYellow(Mat &mat_ori_img, Mat &mat_bwimg, int int_row, int int_col, double double_thr, double double_thr2, structAlgRetRice &sAlgRetRice, Mat &mat_rb_dst_img2, float &fLYellowRate)
{
    //初始化
    bool flag = false;           //是否为深黄米标签
    int int_bw_area = 0;         //二值图像面积
    int int_dst_area = 0;        //深黄识别区域面积
    double double_rate = 0.0;    //深黄识别区域面积占比
    double fYellowRate = 0.0;    //深黄识别区域色差值
    fLYellowRate = 0.0;    //深黄识别区域色差值
    sAlgRetRice.mat_yellow_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);    //深黄米二值结果图像

    //分离三通道
    vector <Mat> vec_channels;
    Mat mat_rimg, mat_gimg, mat_bimg;
    split(mat_ori_img, vec_channels);
    mat_bimg = vec_channels[2];
    mat_gimg = vec_channels[1];
    mat_rimg = vec_channels[0];

    //红蓝色差
    Mat mat_rb_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);    //色差结果图像
    mat_rb_dst_img2 = Mat::zeros(int_row, int_col, CV_8UC1);    //色差结果图像
    //RBColorSel(mat_rimg, mat_bimg, mat_bwimg, mat_rb_dst_img, int_row, int_col, double_thr, fYellowRate);
    //imwrite("rb.png", mat_bwimg);
    RBColorSelNew(mat_rimg, mat_bimg, mat_bwimg, mat_rb_dst_img, mat_rb_dst_img2, int_row, int_col, double_thr, double_thr2, fYellowRate, fLYellowRate);
    //imwrite("h.png", mat_rb_dst_img);
    //imwrite("h2.png", mat_rb_dst_img2);

    //过纯度
    Mat mat_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);
    RegPure(mat_rb_dst_img, mat_bwimg, mat_dst_img, 4, 4, 8, int_row, int_col);

    uchar *uchar_dst_data;
    for (int int_i = 0; int_i < int_row; int_i++)
    {
        uchar_dst_data = mat_dst_img.ptr<uchar>(int_i);
        for (int int_j = 0; int_j < int_col; int_j++)
        {
            if (uchar_dst_data[int_j] == 255)
            {
                //strPixel pixel;
                //pixel.nX = int_j;
                //pixel.nY = int_i;
                //sAlgRetRice.pixInfo.yellow_pix.push_back(pixel);
            }
        }
    }

    //删除小连通域
    //uchar *uchar_dst_img = new uchar[int_row * int_col];
    //memset(uchar_dst_img, 0, int_row * int_col);
    //memcpy(uchar_dst_img, mat_des_img.data, int_row * int_col);
    ////DeleteSmallConnect(uchar_dst_img, 150, 510, int_row, int_col, 1);
    //Mat mat_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);
    //memcpy(mat_dst_img.data, uchar_dst_img, int_row * int_col);
    //delete[]uchar_dst_img;

    //计算面积占比
    int_dst_area = sum(mat_dst_img)[0] / 255;
    int_bw_area = sum(mat_bwimg)[0] / 255;
    if (int_bw_area > 0)
    {
        double_rate = 100.0 * int_dst_area / int_bw_area;
    }
    //判定是否满足深黄阈值
    if (double_rate > 30.0)
    {
        flag = true;
        sAlgRetRice.fYellowDegree = fYellowRate;
        memcpy(sAlgRetRice.mat_yellow_dst_img.data, mat_dst_img.data, int_row * int_col);

    }

    return flag;
}

/*******************************************************
*Function:   识别浅黄米(true:是浅黄米)
*Input:
*            mat_ori_img         输入的G分量图像
*            mat_bwimg           输入的二值图像
*            int_row，int_col    输入图像的行列值
*            double_thr          输入的色选阈值
*Output:
*            mat_ligthyellow_dst_img      输出的结果图像
*Modify:[ADD] BY ZSC 2022/10/31
*******************************************************/
bool ScreenCustom::MyfvA2::_MyPredictRegLightYellow(Mat &mat_ori_img, Mat &mat_bw_img, Mat &mat_rb_dst_img, int int_row, int int_col, float fYellowRate, structAlgRetRice &sAlgRetRice)
{
    //初始化
    bool flag = false;        //是否为浅黄米标签
    int int_bw_area = 0;      //二值图像面积
    int int_dst_area = 0;     //浅黄识别区域面积
    double double_rate = 0.0; //浅黄识别区域面积占比
    //double fYellowRate = 0.0;    //深黄识别区域色差值
    sAlgRetRice.mat_ligthyellow_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);    //浅黄识别结果二值图

    //分离三通道
    vector <Mat> vec_channels;
    Mat mat_rimg, mat_gimg, mat_bimg;
    split(mat_ori_img, vec_channels);
    mat_bimg = vec_channels[2];
    mat_gimg = vec_channels[1];
    mat_rimg = vec_channels[0];

    //腐蚀
    Mat mat_bwimg = Mat::zeros(int_row, int_col, CV_8UC1);
    Mat mat_element = getStructuringElement(MORPH_RECT, Size(3, 3));
    morphologyEx(mat_bw_img, mat_bwimg, MORPH_ERODE, mat_element);

    //识别浅黄
    //Mat mat_rb_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);
    //RBColorSel(mat_rimg, mat_bimg, mat_bwimg, mat_rb_dst_img, int_row, int_col, double_thr, fYellowRate);

    //过纯度
    Mat mat_des_img = Mat::zeros(int_row, int_col, CV_8UC1);
    RegPure(mat_rb_dst_img, mat_bwimg, mat_des_img, 4, 8, 8, int_row, int_col);

    uchar *uchar_dst_data;
    for (int int_i = 0; int_i < int_row; int_i++)
    {
        uchar_dst_data = mat_des_img.ptr<uchar>(int_i);
        for (int int_j = 0; int_j < int_col; int_j++)
        {
            if (uchar_dst_data[int_j] == 255)
            {
                //strPixel pixel;
                //pixel.nX = int_j;
                //pixel.nY = int_i;
                //sAlgRetRice.pixInfo.ligthyellow_pix.push_back(pixel);
            }
        }
    }

    //判断面积比
    int_bw_area = sum(mat_bwimg)[0] / 255;
    int_dst_area = sum(mat_des_img)[0] / 255;
    if (int_bw_area > 0)
    {
        double_rate = 100.0 * int_dst_area / int_bw_area;
    }

    //判断是否满足阈值要求
    if (double_rate >= 25.0)
    {
        flag = true;
        sAlgRetRice.fYellowDegree = fYellowRate;
        memcpy(sAlgRetRice.mat_ligthyellow_dst_img.data, mat_des_img.data, int_row * int_col);
    }

    return flag;
}


/*******************************************************
*Function:   二值化图像区域标识（基于区域生长的方法）
*Input:
*            uchar_imgdata        待标识的二值图像(0, 255两个值)
*            int_row,int_col      输入图像的行列
*Output:
*            int_label_map        标识后图像
*            int_connect_num      连通域个数
*Modify:[ADD] BY ZSC 2019/08/31
*******************************************************/
void ScreenCustom::MyfvA2::RegionLabel(const uchar *imgData, unsigned int *labelMap, int &connectNum, int nImgRow, int nImgCol)
{
    //定义变量
    int i, j, i1, j1, labelIndex = 0;
    struct qNode
    {
        int x;
        int y;
    };
    qNode p, p1;
    queue <qNode> P;

    //初始化
    for (i = 0; i < nImgRow; i++)
    {
        for (j = 0; j < nImgCol; j++)
        {
            labelMap[i * nImgCol + j] = 0;
        }
    }

    //区域标识
    for (i = 0; i < nImgRow; i++)
    {
        for (j = 0; j < nImgCol; j++)
        {
            //未被标记的前景图像点
            if (imgData[i * nImgCol + j] != 0 && labelMap[i * nImgCol + j] == 0)
            {
                labelIndex++;
                labelMap[i * nImgCol + j] = labelIndex;

                //判断8领域是否有未被标识的前景点
                for (i1 = -1; i1 <= 1; i1++)
                {
                    for (j1 = -1; j1 <= 1; j1++)
                    {
                        if (i + i1 >= 0 && i + i1 < nImgRow && j + j1 >= 0 && j + j1 < nImgCol)
                        {
                            if (imgData[(i + i1) * nImgCol + (j + j1)] != 0 && labelMap[(i + i1) * nImgCol + (j + j1)] == 0)
                            {
                                labelMap[(i + i1) * nImgCol + (j + j1)] = labelIndex;
                                p.x = j + j1;
                                p.y = i + i1;
                                P.push(p);
                            }
                        }
                    }
                }

                //区域生长
                while (!P.empty())
                {
                    p = P.front();              //读取第一个元素
                    P.pop();                      //删除读取的元素

                    //判断8领域是否有未被标识的前景点
                    for (i1 = -1; i1 <= 1; i1++)
                    {
                        for (j1 = -1; j1 <= 1; j1++)
                        {
                            if (p.y + i1 >= 0 && p.y + i1 < nImgRow && p.x + j1 >= 0 && p.x + j1 < nImgCol)
                            {
                                if (imgData[(p.y + i1) * nImgCol + (p.x + j1)] != 0 && labelMap[(p.y + i1) * nImgCol + (p.x + j1)] == 0)
                                {
                                    labelMap[(p.y + i1) * nImgCol + (p.x + j1)] = labelIndex;
                                    p1.x = p.x + j1;
                                    p1.y = p.y + i1;
                                    P.push(p1);
                                }
                            }
                        }
                    }

                }
            }
        }
    }
    connectNum = labelIndex;
}

/*******************************************************
*Function:   找最大缺口
*Input:
*            bImg               输入的二值图像(0, 255两个值)
*            box
*Output:
*            int_notch_x          删除连通域后的图像
*            int_notch_y
*Modify:[ADD] BY ZSC 2023/01/05
*******************************************************/
void ScreenCustom::MyfvA2::FindMaxNotch(Mat bImg, RotatedRect box, int int_row, int int_col, int &int_notch_x, int &int_notch_y, int &int_max_area)
{
    //初始化
    int_notch_x = 0;
    int_notch_y = 0;
    int_max_area = 0;
    Mat mat_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);
    Mat mat_temp_img = Mat::zeros(int_row, int_col, CV_8UC1);
    memcpy(mat_temp_img.data, bImg.data, int_row * int_col);

    Point2f vertex[4];
    box.points(vertex);
    for (int int_i = 0; int_i < 4; int_i++)
    {
        line(mat_temp_img, vertex[int_i], vertex[(int_i + 1) % 4], Scalar(255, 255, 255), 1);
    }

    //填充矩形区域，得到四个缺口
    imfillholes(mat_temp_img);
    mat_temp_img = mat_temp_img - bImg;

    //保留最大缺口
    uchar *uchar_pure_img = new uchar[int_row * int_col];
    memset(uchar_pure_img, 0, int_row * int_col);
    memcpy(uchar_pure_img, mat_temp_img.data, int_row * int_col);
    //DeleteSmallConnect(uchar_pure_img, 21, 510, int_row, int_col, 1);
    RetainMaxConnect2(uchar_pure_img, mat_dst_img, int_max_area, int_row, int_col);    //保留最大连通域
    delete[]uchar_pure_img;

    bool bool_perlabel1 = false;
    uchar *uchar_bwimg_data;
    //求最上行
    for (int int_i = 0; int_i < int_row; int_i++)
    {
        if (!bool_perlabel1)
        {
            uchar_bwimg_data = mat_dst_img.ptr<uchar>(int_i);
            for (int int_j = 0; int_j < int_col; int_j++)
            {
                if (uchar_bwimg_data[int_j] == 255)
                {
                    int_notch_x = int_i;
                    bool_perlabel1 = true;
                    break;
                }
            }
        }
        else
        {
            break;
        }
    }
    //求最下行
    bool bool_perlabel2 = false;
    for (int int_i = int_row - 1; int_i >= 0; int_i--)
    {
        if (!bool_perlabel2)
        {
            uchar_bwimg_data = mat_dst_img.ptr<uchar>(int_i);
            for (int int_j = 0; int_j < int_col; int_j++)
            {
                if (uchar_bwimg_data[int_j] == 255)
                {
                    int_notch_y = int_i;
                    bool_perlabel2 = true;
                    break;
                }
            }
        }
        else
        {
            break;
        }
    }

}

/*******************************************************
*Function:   孔洞填充
*Input:      mat_ori_img         输入的二值图像
*Output:     mat_ori_img         输出的二值图像
*Modify:[ADD] BY ZSC 2019/08/31
*******************************************************/
void ScreenCustom::MyfvA2::imfillholes(Mat &oriImg)
{
    vector<vector<Point>> contours;
    vector<Vec4i> hierarchy;
    findContours(oriImg, contours, hierarchy, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

    if (!contours.empty() && !hierarchy.empty())
    {
        for (int idx = 0; idx < contours.size(); idx++)
        {
            drawContours(oriImg, contours, idx, Scalar::all(255), FILLED, 8);
        }
    }
}

/*******************************************************
*Function:   保留最大连通域2
*Input:
*            uchar_ori_img        输入的二值图像(0, 255两个值)
*            int_row,int_col      输入图像的行列
*Output:
*            mat_dst_img      删除连通域后的图像
*            int_area         输出最大连通域面积
*Modify:[ADD] BY ZSC 2020/04/21
*******************************************************/
void ScreenCustom::MyfvA2::RetainMaxConnect2(uchar *uchar_ori_img, Mat &mat_dst_img, int &int_area, int int_row, int int_col)
{
    //定义变量
    int int_connect_num = 0;
    unsigned int *int_label_map = new unsigned int[int_row * int_col];
    int_area = 0;

    //求连通域
    RegionLabel(uchar_ori_img, int_label_map, int_connect_num, int_row, int_col);

    uchar *uchar_temp_img = new uchar[int_row * int_col];
    memset(uchar_temp_img, 0, int_row * int_col);
    for (int int_n = 1; int_n < int_connect_num + 1; int_n++)
    {
        int int_temp_area = 0;
        memset(uchar_temp_img, 0, int_row * int_col);
        for (int int_i = 0; int_i < int_row; int_i++)
        {
            for (int int_j = 0; int_j < int_col; int_j++)
            {
                if (int_label_map[int_i * int_col + int_j] == int_n)
                {
                    uchar_temp_img[int_i * int_col + int_j] = 255;
                    int_temp_area = int_temp_area + 1;
                }
            }
        }

        if (int_area < int_temp_area)
        {
            int_area = int_temp_area;
            memset(mat_dst_img.data, 0, int_row * int_col);
            memcpy(mat_dst_img.data, uchar_temp_img, int_row * int_col);
        }

    }

    //释放内存
    delete[]int_label_map;
    delete[]uchar_temp_img;
}

/*******************************************************
*Function:   保留最大连通域
*Input:
*            uchar_ori_img        输入的二值图像(0, 255两个值)
*            int_row,int_col      输入图像的行列
*Output:
*            uchar_dst_img        删除连通域后的图像
*Modify:[ADD] BY ZSC 2020/04/14
*******************************************************/
void ScreenCustom::MyfvA2::RetainMaxConnect(uchar *uchar_ori_img, uchar *uchar_dst_img, int int_imgrow, int int_imgcol)
{
    //定义变量
    int int_i, int_j, int_index;
    int int_connect_num = 0;
    int int_max_area = 0;

    unsigned int *int_label_map = new unsigned int[int_imgrow * int_imgcol];
    unsigned int *int_histLabel_map;

    memcpy(uchar_dst_img, uchar_ori_img, int_imgrow * int_imgcol);

    //求连通域
    RegionLabel(uchar_ori_img, int_label_map, int_connect_num, int_imgrow, int_imgcol);

    //分配内存
    int_histLabel_map = new unsigned int[int_connect_num];
    memset(int_histLabel_map, 0, sizeof(unsigned int) * int_connect_num);

    //统计直方图
    for (int_i = 0; int_i < int_imgrow; int_i++)
    {
        for (int_j = 0; int_j < int_imgcol; int_j++)
        {
            int_index = int_i * int_imgcol + int_j;
            if (int_label_map[int_index] != 0)
            {
                int_histLabel_map[int_label_map[int_index] - 1]++;
            }
        }
    }

    //求最大连通域面积
    for (int_i = 0; int_i < int_connect_num; int_i++)
    {
        if (int_histLabel_map[int_i] >= int_max_area)
        {
            int_max_area = int_histLabel_map[int_i];
        }
    }

    //删除小的连通域
    for (int_i = 0; int_i < int_connect_num; int_i++)
    {
        if (int_histLabel_map[int_i] < int_max_area)
        {
            int_histLabel_map[int_i] = 0;
        }
    }

    for (int_i = 0; int_i < int_imgrow; int_i++)
    {
        for (int_j = 0; int_j < int_imgcol; int_j++)
        {
            int_index = int_i * int_imgcol + int_j;
            if (int_label_map[int_index] != 0)
            {
                if (int_histLabel_map[int_label_map[int_index] - 1] == 0)
                {
                    uchar_dst_img[int_index] = 0;
                }
            }
        }
    }

    //释放内存
    delete[]int_label_map;
    int_label_map = NULL;
    delete[]int_histLabel_map;
    int_histLabel_map = NULL;
}

//红蓝色差
void ScreenCustom::MyfvA2::RBColorSel(Mat &RImg, Mat &BImg, Mat &bImg, Mat &dstImg, int nrow, int ncol, double fThr, double &fYellowRate)
{
    //分配内存
    int int_num = 0;
    double frb = 0.0;
    double fval = 0.0;
    memset(dstImg.data, 0, nrow * ncol);
    fThr = 100.0 - fThr;

    uchar *RImgdata;
    uchar *BImgdata;
    uchar *bImgdata;
    uchar *dstData;
    for (int i = 0; i < nrow; i++)
    {
        RImgdata = RImg.ptr<uchar>(i);
        BImgdata = BImg.ptr<uchar>(i);
        bImgdata = bImg.ptr<uchar>(i);
        dstData = dstImg.ptr<uchar>(i);
        for (int j = 0; j < ncol; j++)
        {
            if (bImgdata[j] == 255)
            {
                frb = 100.0 * RImgdata[j] / (RImgdata[j] + BImgdata[j]);
                if (frb > fThr)
                {
                    int_num++;
                    fval = fval + frb;
                    dstData[j] = 255;              //标记像素
                }
            }
        }
    }

    //输出样本黄度
    fYellowRate = 1.0 * fval / int_num;
}

//红蓝色差
void ScreenCustom::MyfvA2::RBColorSelNew(Mat &RImg, Mat &BImg, Mat &bImg, Mat &dstImg, Mat &dstImg2, int nrow, int ncol, double fThr, double fThr2, double &fYellowRate, float &fLYellowRate)
{
    //分配内存
    int int_num = 0, int_num2 = 0;
    double frb = 0.0;
    double fval = 0.0;
    float fval2 = 0.0;
    memset(dstImg.data, 0, nrow * ncol);
    memset(dstImg2.data, 0, nrow * ncol);
    fThr = 100.0 - fThr;
    fThr2 = 100.0 - fThr2;

    uchar *RImgdata;
    uchar *BImgdata;
    uchar *bImgdata;
    uchar *dstData;
    uchar *dstData2;
    for (int i = 0; i < nrow; i++)
    {
        RImgdata = RImg.ptr<uchar>(i);
        BImgdata = BImg.ptr<uchar>(i);
        bImgdata = bImg.ptr<uchar>(i);
        dstData = dstImg.ptr<uchar>(i);
        dstData2 = dstImg2.ptr<uchar>(i);
        for (int j = 0; j < ncol; j++)
        {
            if (bImgdata[j] == 255)
            {
                frb = 100.0 * RImgdata[j] / (RImgdata[j] + BImgdata[j]);
                if (frb > fThr)
                {
                    int_num++;
                    fval = fval + frb;
                    dstData[j] = 255;              //标记像素
                }
                if (frb > fThr2)
                {
                    int_num2++;
                    fval2 = fval2 + frb;
                    dstData2[j] = 255;              //标记像素
                }
            }
        }
    }

    //输出样本黄度
    fYellowRate = 1.0 * fval / int_num;
    fLYellowRate = 1.0 * fval2 / int_num2;
}

/*******************************************************
*Function:   过纯度（以坏点为中心过纯度）
*Input:
*            mat_ori_img          输入需要过纯度的原图像(0, 255两个值)
*            mat_bwimg            输入二值图像
*            int_h，int_w         int_h为纯度窗口高度，int_w为纯度窗口宽度
*            int_thr              纯度阈值
*            int_row,int_col      输入图像的行列
*Output:
*            mat_dst_img      过纯度后的图像
*Modify:[ADD] BY ZSC 2019/08/31
*******************************************************/
void ScreenCustom::MyfvA2::RegPure(Mat &mat_ori_img, Mat &mat_bwimg, Mat &mat_dst_img, int int_h, int int_w, int int_thr, int int_row, int int_col)
{
    //初始化
    int int_mid_w = 0;
    int int_mid_h = 0;
    int int_rem_h = 0;
    int int_rem_w = 0;
    uchar *uchar_bwimg_data;
    uchar *uchar_ori_data;
    uchar *uchar_ori_img_data;
    uchar *uchar_dstdata;

    int_mid_h = floor(int_h / 2.0);    //向下取整
    int_mid_w = floor(int_w / 2.0);
    int_rem_h = int_h % 2;    //取余数
    int_rem_w = int_w % 2;

    //纯度
    for (int int_i = int_mid_h; int_i < int_row - int_mid_h + 1 - int_rem_h; int_i++)
    {
        uchar_ori_img_data = mat_ori_img.ptr<uchar>(int_i);
        uchar_dstdata = mat_dst_img.ptr<uchar>(int_i);
        for (int int_j = int_mid_w; int_j < int_col - int_mid_w + 1 - int_rem_w; int_j++)
        {
            if (uchar_ori_img_data[int_j] == 255)
            {
                int int_area = 0;
                for (int int_a = int_i - int_mid_h; int_a < int_i + int_mid_h + int_rem_h; int_a++)
                {
                    uchar_ori_data = mat_ori_img.ptr<uchar>(int_a);
                    for (int int_b = int_j - int_mid_w; int_b < int_j + int_mid_w + int_rem_w; int_b++)
                    {
                        if (uchar_ori_img_data[int_b] == 255)
                        {
                            int_area = int_area + 1;
                        }
                    }
                }
                //判断阈值
                if (int_area > int_thr)
                {
                    uchar_dstdata[int_j] = 255;
                }
            }
        }
    }
}

//计算像素差值calGrad
void ScreenCustom::MyfvA2::CalGradientMap(Mat &rgb_img, Mat &bw_img, Mat &dst_img, int int_row, int int_col, int nChr, int int_thr, int int_step)
{
    //分离通道
    Mat b_img;
    vector<Mat> channels;
    split(rgb_img, channels);
    b_img = channels[2];
    //imwrite("b_img.png", b_img);

    //分配内存
    uchar *uchar_bwimg = new uchar[int_row * int_col];
    uchar *uchar_desimg = new uchar[int_row * int_col];
    uchar *uchar_tempimg = new uchar[int_row * int_col];

    //初始化
    memset(uchar_desimg, 0 ,int_row * int_col);
    memcpy(uchar_tempimg, b_img.data, int_row * int_col);
    memcpy(uchar_bwimg, bw_img.data, int_row * int_col);

    //求差值
    for (int int_i = int_step; int_i < int_row - int_step; int_i++)
    {

        for (int int_j = int_step; int_j < int_col - int_step; int_j++)
        {

            if (uchar_tempimg[int_i * int_col + int_j] <= nChr && uchar_bwimg[int_i * int_col + int_j] == 255)    //只处理像素灰度小于nChr的像素
            {

                int int_val = 0;

                //向上
                if (uchar_bwimg[(int_i - int_step) * int_col + int_j] == 255 && uchar_tempimg[(int_i - int_step) * int_col + int_j] - uchar_tempimg[int_i * int_col + int_j] > int_thr)
                {
                    int_val = int_val + 1;
                }

                //向下
                if (uchar_bwimg[(int_i + int_step) * int_col + int_j] == 255 && uchar_tempimg[(int_i + int_step) * int_col + int_j] - uchar_tempimg[int_i * int_col + int_j] > int_thr)
                {
                    int_val = int_val + 1;
                }

                //向左
                if (uchar_bwimg[int_i * int_col + int_j - int_step] == 255 && uchar_tempimg[int_i * int_col + int_j - int_step] - uchar_tempimg[int_i * int_col + int_j] > int_thr)
                {
                    int_val = int_val + 1;
                }

                //向右
                if (uchar_bwimg[int_i * int_col + int_j + int_step] == 255 && uchar_tempimg[int_i * int_col + int_j + int_step] - uchar_tempimg[int_i * int_col + int_j] > int_thr)
                {
                    int_val = int_val + 1;
                }

                //左上
                if (uchar_bwimg[(int_i - int_step) * int_col + int_j - int_step] == 255 && uchar_tempimg[(int_i - int_step) * int_col + int_j - int_step] - uchar_tempimg[int_i * int_col + int_j] > int_thr)
                {
                    int_val = int_val + 1;
                }

                //右上
                if (uchar_bwimg[(int_i - int_step) * int_col + int_j + int_step] == 255 && uchar_tempimg[(int_i - int_step) * int_col + int_j + int_step] - uchar_tempimg[int_i * int_col + int_j] > int_thr)
                {
                    int_val = int_val + 1;
                }

                //左下
                if (uchar_bwimg[(int_i + int_step) * int_col + int_j - int_step] == 255 && uchar_tempimg[(int_i + int_step) * int_col + int_j - int_step] - uchar_tempimg[int_i * int_col + int_j] > int_thr)
                {
                    int_val = int_val + 1;
                }

                //右下
                if (uchar_bwimg[(int_i + int_step) * int_col + int_j + int_step] == 255 && uchar_tempimg[(int_i + int_step) * int_col + int_j + int_step] - uchar_tempimg[int_i * int_col + int_j] > int_thr)
                {
                    int_val = int_val + 1;
                }

                if (int_val >= 3)
                {
                    uchar_desimg[int_i * int_col + int_j] = 255;
                }
            }
        }
    }

    memcpy(dst_img.data, uchar_desimg, int_row * int_col);

    //释放内存
    delete []uchar_bwimg;
    uchar_bwimg = NULL;
    delete []uchar_tempimg;
    uchar_tempimg = NULL;
    delete []uchar_desimg;
    uchar_desimg = NULL;
}

/*******************************************************
*Function:   A2分析仪化验室亨特白度计算
*Input:
*            inputMat            输入的rgb图
*            sAlgRice            输入参数
*            angle               输入计算角度
*Output:
*            fHTGray             白度
*Modify:[ADD] BY 02622(zsc) 2025/06/17
*******************************************************/
float ScreenCustom::MyfvA2::getHTGray(Mat RGB_img, structAlgRetRice sAlgRetRice, int angle) {
    // 参数初始化
    int nrow = RGB_img.rows;
    int ncol = RGB_img.cols;
    Mat mat_bw_img = sAlgRetRice.bwMat.clone();
    int int_col1 = 0;
    int int_col2 = 0;
    if (angle == 1)
    {
        int_col1 = 0;
        int_col2 = 128;
    }
    else
    {
        if (angle == 2)
        {
            int_col1 = 128;
            int_col2 = 256;
        }
        else
        {
            int_col1 = 256;
            int_col2 = ncol;
        }
    }


    double f_L = 0.0, f_b = 0.0;
    uchar *uchar_bw;
    int num = 0;
    for (int i = 0; i < nrow; i++ )
    {
        uchar_bw = mat_bw_img.ptr<uchar>(i);
        for (int j = int_col1; j < int_col2; j++)
        {
            if (uchar_bw[j] == 255){
                num++;

                //转Lab
                double r = RGB_img.at<Vec3b>(i, j)[0];
                double g = RGB_img.at<Vec3b>(i, j)[1];
                double b = RGB_img.at<Vec3b>(i, j)[2];
                r = r / 255.0;
                g = g / 255.0;
                b = b / 255.0;

                r = (r > 0.04045) ? pow((r + 0.055) / 1.055, 2.4) : (r / 12.92);
                g = (g > 0.04045) ? pow((g + 0.055) / 1.055, 2.4) : (g / 12.92);
                b = (b > 0.04045) ? pow((b + 0.055) / 1.055, 2.4) : (b / 12.92);

                r = r * 0.412453 + g * 0.357580 + b * 0.180423;
                g = r * 0.212671 + g * 0.715160 + b * 0.072169;
                b = r * 0.019334 + g * 0.119193 + b * 0.950227;

                r *= 100.0;
                g *= 100.0;
                b *= 100.0;

                float X = r / 95.047;
                float Y = g / 100.000;
                float Z = b / 108.883;

                X = X > 0.008856 ? pow(X, 1 / 3.0) : (7.787 * X + 16 / 116);
                Y = Y > 0.008856 ? pow(Y, 1 / 3.0) : (7.787 * Y + 16 / 116);
                Z = Z > 0.008856 ? pow(Z, 1 / 3.0) : (7.787 * Z + 16 / 116);

                float L = 116 * Y -16;
                float B = 200 * (Y - Z);

                f_L = f_L + L;
                f_b = f_b + B;
            }

        }
    }

    double l_avg = 0.0, b_avg = 0.0;
    l_avg = f_L / num;
    b_avg = f_b / num;
    double fhunterWhiteness = 0.0;
    fhunterWhiteness = l_avg - 3 * b_avg / sAlgRetRice.fEveryRiceWidth;

    return fhunterWhiteness;
}

/*******************************************************
*Function:   A2分析仪化验室亨特白度计算
*Input:
*            inputMat            输入的rgb图
*            sAlgRice            输入参数
*            angle               输入计算角度
*Output:
*            fHTGray             白度
*Modify:[ADD] BY 02622(zsc) 2025/06/17
*******************************************************/
float ScreenCustom::MyfvA2::getHTGrayFast(Mat RGB_img, structAlgRetRice &sAlgRetRice, double &fNGray, int angle)
{
    // 参数初始化
    int nrow = RGB_img.rows;
    int ncol = RGB_img.cols;
    fNGray = 0.0;
    Mat mat_bw_img = sAlgRetRice.bwMat.clone();
    Mat N_img = sAlgRetRice.InfraMat.clone();
    int int_col1 = 0;
    int int_col2 = 0;
    if (angle == 1){
        int_col1 = 0;
        int_col2 = 128;
    }else{
        if (angle == 2){
            int_col1 = 128;
            int_col2 = 256;
        }else{
            int_col1 = 256;
            int_col2 = ncol;
        }
    }

    // 预计算常量
    const double INV_12_92 = 1.0 / 12.92;
    const double INV_1_055 = 1.0 / 1.055;
    const double POW_2_4 = 2.4;
    const double GAMMA_THRESHOLD = 0.04045;

    // 转换矩阵（XYZ from RGB）
    const double rgb_to_xyz[3][3] = {
            {0.412453, 0.357580, 0.180423},
            {0.212671, 0.715160, 0.072169},
            {0.019334, 0.119193, 0.950227}
    };

    // 白点坐标
    const double Xn = 95.047;
    const double Yn = 100.000;
    const double Zn = 108.883;

    // 预计算转换常量
    const double ONE_THIRD = 1.0 / 3.0;
    const double C1 = 7.787;
    const double C2 = 16.0 / 116.0;
    const double C3 = 116.0;
    const double C4 = 200.0;

    double f_L = 0.0, f_b = 0.0;
    int num = 0;
    int n_val = 0;

    // 预分配指针
    const uchar* bw_ptr = mat_bw_img.ptr<uchar>();
    const Vec3b* rgb_row_ptr = RGB_img.ptr<Vec3b>();
    const Vec3b* n_row_ptr = N_img.ptr<Vec3b>();

    for (int i = 0; i < nrow; i++)
    {
        const uchar* bw_row = bw_ptr + i * ncol;
        const Vec3b* rgb_row = rgb_row_ptr + i * ncol;
        const Vec3b* n_row = n_row_ptr + i * ncol;

        for (int j = int_col1; j < int_col2; j++)
        {
            if (bw_row[j] == 255)
            {
                num++;

                // 计算N的均值
                const Vec3b& pixelN = n_row[j];
                n_val = n_val + pixelN[0];

                // 直接访问RGB值
                const Vec3b& pixel = rgb_row[j];
                double r = pixel[0] / 255.0;
                double g = pixel[1] / 255.0;
                double b = pixel[2] / 255.0;

                // Gamma校正
                if (r > GAMMA_THRESHOLD)
                    r = pow((r + 0.055) * INV_1_055, POW_2_4);
                else
                    r *= INV_12_92;

                if (g > GAMMA_THRESHOLD)
                    g = pow((g + 0.055) * INV_1_055, POW_2_4);
                else
                    g *= INV_12_92;

                if (b > GAMMA_THRESHOLD)
                    b = pow((b + 0.055) * INV_1_055, POW_2_4);
                else
                    b *= INV_12_92;

                // RGB to XYZ转换
//                double X = r * rgb_to_xyz[0][0] + g * rgb_to_xyz[0][1] + b * rgb_to_xyz[0][2];
                double Y = r * rgb_to_xyz[1][0] + g * rgb_to_xyz[1][1] + b * rgb_to_xyz[1][2];
                double Z = r * rgb_to_xyz[2][0] + g * rgb_to_xyz[2][1] + b * rgb_to_xyz[2][2];

//                X *= 100.0;
                Y *= 100.0;
                Z *= 100.0;

                // XYZ to Lab转换
//                X /= Xn;
                Y /= Yn;
                Z /= Zn;

                // 3次方根转换
//                double X_root = (X > 0.008856) ? pow(X, ONE_THIRD) : (C1 * X + C2);
                double Y_root = (Y > 0.008856) ? pow(Y, ONE_THIRD) : (C1 * Y + C2);
                double Z_root = (Z > 0.008856) ? pow(Z, ONE_THIRD) : (C1 * Z + C2);

                // 计算L和B
                float L = C3 * Y_root - 16;
                float B = C4 * (Y_root - Z_root);

                f_L += L;
                f_b += B;
            }
        }
    }

    if (num == 0) return 0.0f;

    double l_avg = f_L / num;
    double b_avg = f_b / num;
    double fhunterWhiteness = l_avg - 3 * b_avg;
    if(angle == 1) {
        sAlgRetRice.fl = l_avg;
        sAlgRetRice.fb = b_avg;
    }

    fNGray = 1.0 * n_val / num;

    return static_cast<float>(fhunterWhiteness);
}

/*******************************************************
*Function:   计算Lab空间下大米区域的红色度（仅计算二值掩码内的有效区域）
*Input:
*            src_img             原始RGB图像
*            mat_bwimg           输入的二值图像
*Output:
*            normal_whiteness        输出的结果图像
*Modify:[ADD] BY ZSC 2025/12/30
*******************************************************/
float ScreenCustom::MyfvA2::_CalculateRiceRednessLab(const cv::Mat& src_img, const cv::Mat& mask_img) {
    // 1. 输入参数校验
    if (src_img.empty() || mask_img.empty()) {
        std::cerr << "错误：输入图像为空！" << std::endl;
        return false;
    }
    if (src_img.size() != mask_img.size()) {
        std::cerr << "错误：原始图像与掩码图像尺寸不一致！" << std::endl;
        return false;
    }
    if (mask_img.type() != CV_8UC1) {
        std::cerr << "错误：掩码图像必须为单通道二值图！" << std::endl;
        return false;
    }

    // 2. 转换为Lab色彩空间
    cv::Mat lab_img;
    cv::cvtColor(src_img, lab_img, cv::COLOR_RGB2Lab);

    // 3. 拆分Lab通道（L:0, a:1, b:2）
    std::vector<cv::Mat> lab_channels;
    cv::split(lab_img, lab_channels);
    cv::Mat L_channel = lab_channels[0];
    cv::Mat a_channel = lab_channels[1];
    cv::Mat b_channel = lab_channels[2];  // OpenCV中a通道范围[0,255]（对应原始[-128,127]）

    // 4. 仅计算掩码内大米区域的a通道均值
    cv::Scalar avg_L = cv::mean(L_channel, mask_img);
    cv::Scalar avg_a = cv::mean(a_channel, mask_img);
    cv::Scalar avg_b = cv::mean(b_channel, mask_img);

    // 计算白度值
    double whiteness = avg_L[0] - 3 * avg_a[0];

    cout<<"avg_L = "<<avg_L[0]<<endl;
    cout<<"avg_b = "<<avg_b[0]<<endl;

    // 归一化处理
    const double min_whiteness = -450.0;
    const double max_whiteness = -250.0;

    double normal_whiteness = (whiteness - min_whiteness) / (max_whiteness - min_whiteness);

    // 限制在[0, 1]范围内
    normal_whiteness = std::max(0.0, std::min(1.0, normal_whiteness));
    normal_whiteness = 1.0 -  normal_whiteness;

    return normal_whiteness;
}


/*******************************************************
*Function:   识别暗米(true:是暗米)
*Input:
*            g_img,b_img         输入的GB图像
*            mat_bwimg           输入的二值图像
*            int_row，int_col    输入图像的行列值
*Output:
*            mat_dark_img        输出的结果图像
*Modify:[ADD] BY ZSC 2025/06/17
*******************************************************/
double ScreenCustom::MyfvA2::_MyDarkImgReg(Mat ori_img, Mat mat_bw_img, int int_row, int int_col, structAlgRetRice &sAlgRetRice)
{
    //初始化
    int nArea1 = 0, nArea2 = 0, nArea3 = 0;
    double fHTThr = 0.65;
    bool bool_anmi = false;
    //sAlgRetRice.fDarkImgGray = 0.0;
    sAlgRetRice.fBlackHeadRiceAreaRate = 0.0;
    //分离通道
    Mat r_img, g_img, b_img;
    vector<Mat> channels;
    split(ori_img, channels);
    r_img = channels[0];
    g_img = channels[1];
    b_img = channels[2];
    uchar *uchar_line_data;
    uchar *uchar_embroy_data;
    uchar *uchar_lesion_data;
    sAlgRetRice.mat_dark_img = Mat::zeros(int_row, int_col, CV_8UC1);    //暗米识别结果二值图像

    //定义三个区域
    int nthirdWidth = int_col /3;
    Rect leftROI(0, 0, nthirdWidth, int_row);
    Rect centROI(nthirdWidth, 0, nthirdWidth, int_row);
    Rect rightROI(2 * nthirdWidth, 0, int_col - 2 * nthirdWidth, int_row);

    //处理三个区域
    vector<Rect> regions = {leftROI, centROI, rightROI};
    vector<string>regionNames={};

    vector<double> fmeanB = {0.0, 0.0, 0.0};
    for (int i = 0; i < regions.size(); i++){
        //提取当前区域
        Mat reginBin = mat_bw_img(regions[i]);
        Mat reginB = b_img(regions[i]);

        //计算三个区域B通道的均值
        Scalar meanVal = mean(reginB, reginBin);
        fmeanB[i] = meanVal[0];
    }

    //智能svm计算坏点
    uchar *uchar_data_line;
    uchar *uchar_data_r;
    uchar *uchar_data_g;
    uchar *uchar_data_b;
    uchar *bwdata;
    uchar *test_data;
    double fgb = 0.0;
    double fg = 0.0;
    int  total_pixels1 = 0;
    int  total_pixels2 = 0;
    int  total_pixels3 = 0;
    //int  nrgray1 = 0;
    //int  nrgray2 = 0;
    //int  nrgray3 = 0;
    int  nhtarea1 = 0;
    int  nhtarea2 = 0;
    int  nhtarea3 = 0;
    for (int i = 0; i < int_row; i++)
    {
        uchar_data_line = sAlgRetRice.mat_line_dst_img.ptr<uchar>(i);
        uchar_data_r = r_img.ptr<uchar>(i);
        uchar_data_g = g_img.ptr<uchar>(i);
        uchar_data_b = b_img.ptr<uchar>(i);
        bwdata = mat_bw_img.ptr<uchar>(i);
        uchar_line_data = sAlgRetRice.mat_line_dst_img.ptr<uchar>(i);
        uchar_embroy_data = sAlgRetRice.mat_embroy_dst_img.ptr<uchar>(i);
        uchar_lesion_data = sAlgRetRice.mat_lesion_dst_img.ptr<uchar>(i);
        test_data = sAlgRetRice.mat_dark_img.ptr<uchar>(i);
        for (int j = 0; j < int_col; j++)
        {
            if (bwdata[j] == 255){
                if(j < int_col / 3){
                    nArea1++;
                }else if (j < 2 * int_col / 3){
                    nArea2++;
                }else{
                    nArea3++;
                }
            }
            if (bwdata[j] == 255 && uchar_embroy_data[j] != 255){
                float fval = uchar_data_r[j] * uchar_data_r[j] * (-37) + uchar_data_g[j] * uchar_data_g[j] * (-3) + uchar_data_b[j] * uchar_data_b[j] * (-53) +
                             uchar_data_r[j] * uchar_data_g[j] * (-18) + uchar_data_r[j] * uchar_data_b[j] * (55) + uchar_data_g[j] * uchar_data_b[j] * (31) +
                             uchar_data_r[j] * 2848 + uchar_data_g[j] * 4502 + uchar_data_b[j] * 8296 +
                             (-1725160);
                if(fval < 0){
                    if(j < int_col / 3){
                        total_pixels1++;
                        //nrgray1 = nrgray1 + uchar_data_r[j];
                        test_data[j] = 255;
                        if((uchar_data_b[j] < fmeanB[0] * fHTThr) && uchar_data_line[j] == 0){
                            nhtarea1++;
                        }
                    }else if(j < 2 * int_col / 3){
                        total_pixels2++;
                        //nrgray2 = nrgray2 + uchar_data_r[j];
                        test_data[j] = 255;
                        if((uchar_data_b[j] < fmeanB[1] * fHTThr) && uchar_data_line[j] == 0){
                            nhtarea2++;
                        }
                    }else{
                        total_pixels3++;
                        //nrgray3 = nrgray3 + uchar_data_r[j];
                        test_data[j] = 255;
                        if((uchar_data_b[j] < fmeanB[2] * fHTThr) && uchar_data_line[j] == 0){
                            nhtarea3++;
                        }
                    }

                }
            }
        }
    }
    double frate1 = 100.0 * total_pixels1 / nArea1;
    double frate2 = 100.0 * total_pixels2 / nArea2;
    double frate3 = 100.0 * total_pixels3 / nArea3;
    double frate = 0.0;
    frate = max(frate1, max(frate2, frate3));

    //double fgrayrate1 = 1.0 * nrgray1 / total_pixels1;
    //double fgrayrate2 = 1.0 * nrgray2 / total_pixels2;
    //double fgrayrate3 = 1.0 * nrgray3 / total_pixels3;
    //sAlgRetRice.fDarkImgGray =  = min(fgrayrate1, max(fgrayrate2, fgrayrate3));

    double fhtrate1 = 100.0 * nhtarea1 / nArea1;
    double fhtrate2 = 100.0 * nhtarea2 / nArea2;
    double fhtrate3 = 100.0 * nhtarea3 / nArea3;
    sAlgRetRice.fBlackHeadRiceAreaRate = min(fhtrate1, min(fhtrate2, fhtrate3));
    //if (fhtrate1 > 0.0 && fhtrate2 > 0.0 && fhtrate3 > 0.0){
    //sAlgRetRice.bBlackHeadRice = true;    //是黑头米
    //}
    //cout<<"frate1 ="<<frate1<<endl;
    //cout<<"frate2 ="<<frate2<<endl;
    //cout<<"frate3 ="<<frate3<<endl;
    //imwrite("dark_img.png", sAlgRetRice.mat_dark_img);

    return frate;
}

/*******************************************************
*Function:   检测结果按角度处理
*Input:
*            detect_inputs      输入检测结果
*Output:
*            detect_outputs     输出的结果
*Modify:[ADD] BY ZSC 2025/04/15
*******************************************************/
int ScreenCustom::MyfvA2::_MyZGMLabelPriority(std::vector<BBox> detect_inputs, int ncol, std::vector<BBox>& detect_outputs, bool *outputlabels, double *mylabelsprob)
{
    //初始化
    BBox bbox1, bbox2, bbox3;
    bbox1.prob = 0.0;
    bbox2.prob = 0.0;
    bbox3.prob = 0.0;
    int nBX = 0, nHB = 0, nHL = 0, nSS = 0, nH = 0, nTM = 0;
    int mylabelsnum[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
    //mylabelsprob[8] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
    int nlabel = -1;

    //每个角度标签优先级判断
    for (int int_i = 0; int_i < detect_inputs.size(); int_i++)
    {
        if (detect_inputs[int_i].cx >= 0 && detect_inputs[int_i].cx < ncol / 3)    //第一角度
        {
            if (detect_inputs[int_i].prob > bbox1.prob) {
                bbox1.cx = detect_inputs[int_i].cx;
                bbox1.cy = detect_inputs[int_i].cy;
                bbox1.bw = detect_inputs[int_i].bw;
                bbox1.bh = detect_inputs[int_i].bh;
                bbox1.label = detect_inputs[int_i].label;
                bbox1.prob = detect_inputs[int_i].prob;
            }
        }
        else if (detect_inputs[int_i].cx >= ncol / 3 && detect_inputs[int_i].cx < 2 * ncol / 3)    //第二角度
        {
            if (detect_inputs[int_i].prob > bbox2.prob) {
                bbox2.cx = detect_inputs[int_i].cx;
                bbox2.cy = detect_inputs[int_i].cy;
                bbox2.bw = detect_inputs[int_i].bw;
                bbox2.bh = detect_inputs[int_i].bh;
                bbox2.label = detect_inputs[int_i].label;
                bbox2.prob = detect_inputs[int_i].prob;
            }
        }
        else if (detect_inputs[int_i].cx >= 2 * ncol / 3 && detect_inputs[int_i].cx < 3 * ncol / 3)    //第三角度
        {
            if (detect_inputs[int_i].prob > bbox3.prob) {
                bbox3.cx = detect_inputs[int_i].cx;
                bbox3.cy = detect_inputs[int_i].cy;
                bbox3.bw = detect_inputs[int_i].bw;
                bbox3.bh = detect_inputs[int_i].bh;
                bbox3.label = detect_inputs[int_i].label;
                bbox3.prob = detect_inputs[int_i].prob;
            }
        }
    }

    //合并识别框
    if (bbox1.prob > 0.0) {
        detect_outputs.push_back(bbox1);
        mylabelsnum[bbox1.label]++;
        if (bbox1.prob > mylabelsprob[bbox1.label]) {
            mylabelsprob[bbox1.label] = bbox1.prob;
        }
    }
    if (bbox2.prob > 0.0) {
        detect_outputs.push_back(bbox2);
        mylabelsnum[bbox2.label]++;
        if (bbox2.prob > mylabelsprob[bbox2.label]) {
            mylabelsprob[bbox2.label] = bbox2.prob;
        }
    }
    if (bbox3.prob > 0.0) {
        detect_outputs.push_back(bbox3);
        mylabelsnum[bbox3.label]++;
        if (bbox3.prob > mylabelsprob[bbox3.label]) {
            mylabelsprob[bbox3.label] = bbox3.prob;
        }
    }

    //! heibx(0), hb(1), hl(2), sunshang(3), huang(4), tm(5), huangbx(6), hr(7)
    //标签优先级设定(heilimi > heibanmi > sunshang > huang > bx > tm)
    if (mylabelsnum[2] == 3) {
        nlabel = 2;
        outputlabels[2] = true;
    }else if (mylabelsnum[2] > 0) {
        nlabel = 1;
        outputlabels[1] = true;
    }else if ((mylabelsnum[0] > 0 || mylabelsnum[6] > 0) && mylabelsnum[1] > 0) {
        if (mylabelsprob[1] >= mylabelsprob[0] && mylabelsprob[1] >= mylabelsprob[6]) {
            nlabel = 1;
            outputlabels[1] = true;
        } else if (mylabelsprob[1] < mylabelsprob[0] && mylabelsprob[6] <= mylabelsprob[0]) {
            nlabel = 0;
            outputlabels[0] = true;
        } else if (mylabelsprob[1] < mylabelsprob[6] && mylabelsprob[0] < mylabelsprob[6]) {
            nlabel = 6;
            outputlabels[6] = true;
        }
    }else if (mylabelsnum[1] > 0) {
        nlabel = 1;
        outputlabels[1] = true;
    }else if ((mylabelsnum[0] > 0 || mylabelsnum[6] > 0) && mylabelsnum[3] > 0) {
        if (mylabelsprob[3] >= mylabelsprob[0] && mylabelsprob[3] >= mylabelsprob[6]) {
            nlabel = 3;
            outputlabels[3] = true;
        }else if (mylabelsprob[3] < mylabelsprob[0] && mylabelsprob[6] <= mylabelsprob[0]) {
            nlabel = 0;
            outputlabels[0] = true;
        }else if (mylabelsprob[3] < mylabelsprob[6] && mylabelsprob[0] < mylabelsprob[6]) {
            nlabel = 6;
            outputlabels[6] = true;
        }
    }else if (mylabelsnum[3] > 0) {
        nlabel = 3;
        outputlabels[3] = true;
    }else if (mylabelsnum[4] > 0) {
        nlabel = 4;
        outputlabels[4] = true;
        if (mylabelsnum[0] > 0 || mylabelsnum[6] > 0) {
            if (mylabelsprob[6] <= mylabelsprob[0]) {
                nlabel = 0;
                outputlabels[0] = true;
            }
            else {
                nlabel = 6;
                outputlabels[6] = true;
            }
        }
    }else if (mylabelsnum[7] > 0) {
        nlabel = 7;
        outputlabels[7] = true;
        if (mylabelsnum[0] > 0 || mylabelsnum[6] > 0) {
            if (mylabelsprob[6] <= mylabelsprob[0]) {
                nlabel = 0;
                outputlabels[0] = true;
            }
            else {
                nlabel = 6;
                outputlabels[6] = true;
            }
        }
    }else if (mylabelsnum[0] > 0 || mylabelsnum[6] > 0) {
        if (mylabelsprob[6] <= mylabelsprob[0]) {
            nlabel = 0;
            outputlabels[0] = true;
        }
        else {
            nlabel = 6;
            outputlabels[6] = true;
        }
    }else {
        nlabel = 5;
        outputlabels[5] = true;
    }

    return nlabel;

}

//获取不完善特征
double ScreenCustom::MyfvA2::_GetLesionFeature(Mat &mat_ori_img, Mat &mat_bw_img, int int_thr, int int_row, int int_col, int &nBwsArea)
{
    double double_rate = 0.0;
    nBwsArea = 0;
    int int_bw_area = 0;
    int int_dst_area1 = 0, int_dst_area2 = 0, int_dst_area3 = 0;
    int int_bw_area1 = 0, int_bw_area2 = 0,int_bw_area3 = 0;

//    //! 腐蚀
//    Mat element = getStructuringElement(MORPH_RECT, Size(5, 5));
//    Mat bw_img = Mat::zeros(int_row, int_col, CV_8UC1);
//    memcpy(bw_img.data, mat_bw_img.data, int_row * int_col);
//    morphologyEx(bw_img, bw_img, MORPH_ERODE, element);

    Mat dest_img = Mat::zeros(int_row, int_col, CV_8UC1);
    vector <Mat> vec_channels;
    Mat mat_rimg, mat_gimg, mat_bimg;
    split(mat_ori_img, vec_channels);
    mat_rimg = vec_channels[0];
//    mat_gimg = vec_channels[1];
//    mat_bimg = vec_channels[2];

    uchar *uchar_bw_data;
    uchar *uchar_data;
    uchar *dest_data;
    for (int int_i = 0; int_i < int_row; int_i++)
    {
        dest_data = dest_img.ptr<uchar>(int_i);
        uchar_bw_data = mat_bw_img.ptr<uchar>(int_i);
        uchar_data = mat_rimg.ptr<uchar>(int_i);
        for (int int_j = 0; int_j < int_col; int_j++)
        {
            if (uchar_bw_data[int_j] == 255)
            {
                int_bw_area++;
                if (int_j < int_col / 3) {
                    int_bw_area1++;
                    if (uchar_data[int_j] < int_thr){
                        int_dst_area1++;
                        dest_data[int_j] = 255;
                    }
                } else if(int_j < 2 * int_col / 3){
                    int_bw_area2++;
                    if (uchar_data[int_j] < int_thr){
                        int_dst_area2++;
                        dest_data[int_j] = 255;
                    }
                } else{
                    int_bw_area3++;
                    if (uchar_data[int_j] < int_thr){
                        int_dst_area3++;
                        dest_data[int_j] = 255;
                    }
                }

            }
        }
    }

    //计算占比
    nBwsArea = max(int_dst_area1, max(int_dst_area2, int_dst_area3));
    double double_rate1 = 0.0, double_rate2 = 0.0, double_rate3 = 0.0;
    if (int_bw_area1 > 0){
        double_rate1 = 100.0 * int_dst_area1 / int_bw_area1;
    }
    if (int_bw_area2 > 0) {
        double_rate2 = 100.0 * int_dst_area2 / int_bw_area2;
    }
    if (int_bw_area3 > 0) {
        double_rate3 = 100.0 * int_dst_area3 / int_bw_area3;
    }

    double_rate = max(double_rate1, max(double_rate2, double_rate3));
    return double_rate;
}

/*******************************************************
*Function:   识别蒸谷米方案下深黄米(true:是深黄米)
*Input:
*            mat_ori_img         输入的G分量图像
*            mat_bwimg           输入的二值图像
*            int_row，int_col    输入图像的行列值
*            double_thr          输入的色选阈值
*Output:
*            mat_yellow_dst_img     输出的结果图像
*Modify:[ADD] BY ZSC 2025/02/14
*******************************************************/
float ScreenCustom::MyfvA2::_MyZGMRegYellow(Mat &mat_ori_img, Mat &mat_bwimg, int int_row, int int_col, double double_thr, structAlgRetRice &sAlgRetRice)
{
    //初始化
    bool flag = false;           //是否为深黄米标签
    int int_bw_area = 0;         //二值图像面积
    int int_dst_area = 0;        //深黄识别区域面积
    double double_rate = 0.0;    //深黄识别区域面积占比
    double fYellowRate = 0.0;    //深黄识别区域色差值
    sAlgRetRice.mat_yellow_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);    //深黄米二值结果图像

    //分离三通道
    vector <Mat> vec_channels;
    Mat mat_rimg, mat_gimg, mat_bimg;
    split(mat_ori_img, vec_channels);
    mat_bimg = vec_channels[2];
    mat_gimg = vec_channels[1];
    mat_rimg = vec_channels[0];

    //红蓝色差
    Mat mat_rb_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);    //色差结果图像
    RBColorSel(mat_rimg, mat_bimg, mat_bwimg, mat_rb_dst_img, int_row, int_col, double_thr, fYellowRate);
    //imwrite("h.png", mat_rb_dst_img);

    //过纯度
    Mat mat_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);
    RegPure(mat_rb_dst_img, mat_bwimg, mat_dst_img, 4, 4, 8, int_row, int_col);

    //计算面积占比
    int_dst_area = sum(mat_dst_img)[0] / 255;
    int_bw_area = sum(mat_bwimg)[0] / 255;
    if (int_bw_area > 0)
    {
        double_rate = 100.0 * int_dst_area / int_bw_area;
    }

    //cout<<"double_rate1 = "<<double_rate<<endl;
    //判定是否满足深黄阈值
    if (double_rate > 0.0)
    {
        flag = true;
        memcpy(sAlgRetRice.mat_yellow_dst_img.data, mat_dst_img.data, int_row * int_col);
    }

    return double_rate;
}

//获取850红外特征
double ScreenCustom::MyfvA2::_Get850Feature(Mat &mat_ori_img, Mat &mat_bw_img, int int_thr, int int_row, int int_col, int int_white_angle)
{
    int int_small_col = int_col / 3;
    double double_rate = 0.0;
    int int_c = 0;
    int int_bw_area = 0, int_850_area = 0;

    //选取识别角度
    int int_col1 = 0;
    int int_col2 = 0;
    if (int_white_angle == 1)
    {
        int_col1 = 0;
        int_col2 = int_small_col;
    }
    else
    {
        if (int_white_angle == 2)
        {
            int_col1 = int_small_col;
            int_col2 = int_small_col * 2;
        }
        else
        {
            int_col1 = int_small_col * 2;
            int_col2 = int_col;
        }
    }

    //! 腐蚀
    Mat element = getStructuringElement(MORPH_RECT, Size(5, 5));
    Mat bw_img = Mat::zeros(int_row, int_col, CV_8UC1);
    memcpy(bw_img.data, mat_bw_img.data, int_row * int_col);
    morphologyEx(bw_img, bw_img, MORPH_ERODE, element);

    Mat dest_img = Mat::zeros(int_row, int_col, CV_8UC1);
    //int int_channels = mat_ori_img.channels();
    vector <Mat> vec_channels;
    Mat mat_rimg, mat_gimg, mat_bimg;
    split(mat_ori_img, vec_channels);
    mat_rimg = vec_channels[0];
//    mat_gimg = vec_channels[1];
//    mat_bimg = vec_channels[2];
    //imwrite("mat_rimg.png", mat_rimg);

    uchar *uchar_bw_data;
    uchar *uchar_data;
    uchar *dest_data;

    for (int int_i = 0; int_i < int_row; int_i++)
    {
        dest_data = dest_img.ptr<uchar>(int_i);
        uchar_bw_data = bw_img.ptr<uchar>(int_i);
        uchar_data = mat_rimg.ptr<uchar>(int_i);
        for (int int_j = int_col1; int_j < int_col2; int_j++)
        {
            int_c = uchar_data[int_j];
            if (uchar_bw_data[int_j] == 255)
            {
                int_bw_area++;
                if (uchar_data[int_j] < int_thr)
                {
                    dest_data[int_j] = 255;
                }
            }
        }
    }

    Mat mat_pure_img = Mat::zeros(int_row, int_col, CV_8UC1);
    RegPure(dest_img, bw_img, mat_pure_img, 4, 8, 2, int_row, int_col);
    uchar *pure_data;
    for (int int_i = 0; int_i < int_row; int_i++) {
        pure_data = mat_pure_img.ptr<uchar>(int_i);
        uchar_bw_data = bw_img.ptr<uchar>(int_i);
        for (int int_j = int_col1; int_j < int_col2; int_j++) {
            if (uchar_bw_data[int_j] == 255 && pure_data[int_j] == 255) {
                int_850_area++;
            }
        }

    }
    //计算占比
    double_rate = 100.0 * int_850_area / int_bw_area;

    return double_rate;
}

/*******************************************************
*Function:   识别蒸谷米方案下红线米
*Input:
*            mat_ori_img         输入的G分量图像
*            mat_bwimg           输入的二值图像
*            int_row，int_col    输入图像的行列值
*Output:
*            mat_yellow_dst_img     输出的结果图像
*Modify:[ADD] BY ZSC 2025/02/28
*******************************************************/
float ScreenCustom::MyfvA2::_MyZGMRegLine(Mat rgb_img, Mat mat_bwimg, int int_row, int int_col){
    float fmaxlength = 0.0;      //红线长度

    //1.梯度计算
    Mat dst_img = Mat::zeros(int_row, int_col, CV_8UC1);
    CalGradientMap(rgb_img, mat_bwimg, dst_img, int_row, int_col, 110, 35, 3);
    //imwrite("dst_img.png", dst_img);

    //2.保留最大连通域
    Mat mat_tmp_img = Mat::zeros(int_row, int_col, CV_8UC1);
    uchar *uchar_pure_img = new uchar[int_row * int_col];
    memset(uchar_pure_img, 0, int_row * int_col);
    memcpy(uchar_pure_img, dst_img.data, int_row * int_col);
    uchar *uchar_pure_img1 = new uchar[int_row * int_col];
    memset(uchar_pure_img1, 0, int_row * int_col);
    RetainMaxConnect(uchar_pure_img, uchar_pure_img1, int_row, int_col);
    memcpy(mat_tmp_img.data, uchar_pure_img1, int_row *int_col);
    delete[]uchar_pure_img;
    delete[]uchar_pure_img1;

    //3.拟合直线判断背线
    vector<Vec4i> lines;
    HoughLinesP(mat_tmp_img, lines, 1, CV_PI / 180, 6, 3, 9);
    for (size_t i = 0; i < lines.size(); i++)
    {
        Vec4i I = lines[i];
        line(mat_tmp_img, Point(I[0], I[1]), Point(I[2], I[3]), Scalar(255, 255, 255), 1);

    }

    //4.求连通域长度
    int int_connect_num = 0;      //连通域个数
    uchar *uchar_dst_img = new uchar[int_row * int_col];
    memset(uchar_dst_img, 0, int_row * int_col);
    memcpy(uchar_dst_img, mat_tmp_img.data, int_row * int_col);
    unsigned int *int_label_map = new unsigned int[int_row * int_col];
    RegionLabel(uchar_dst_img, int_label_map, int_connect_num, int_row, int_col);
    uchar *uchar_temp_img = new uchar[int_row * int_col];
    //memset(uchar_temp_img, 0, int_row * int_col);
    for (int int_n = 1; int_n <= int_connect_num; int_n++)
    {
        vector<Point> contours;
        float double_diagonal = 0.0;
        memset(uchar_temp_img, 0, int_row * int_col);
        for (int int_i = 0; int_i < int_row; int_i++)
        {
            for (int int_j = 0; int_j < int_col; int_j++)
            {
                if (int_label_map[int_i * int_col + int_j] == int_n)
                {
                    uchar_temp_img[int_i * int_col + int_j] = 255;    //单个连通域

                    Point point;
                    point.x = int_j;
                    point.y = int_i;
                    contours.push_back(point);
                }
            }
        }

        RotatedRect box = minAreaRect(Mat(contours));
        double double_h = box.size.height;
        double double_w = box.size.width;
        double double_rate = 0.0;
        if (double_w == 0)
        {
            double_w = 1;
        }
        if (double_h == 0)
        {
            double_h = 1;
        }

        if (double_h > 0 && double_w > 0)
        {
            if (double_h > double_w)
            {
                double_rate = 1.0 * double_h / double_w;
                double_diagonal = double_h;
            }
            else
            {
                double_rate = 1.0 * double_w / double_h;
                double_diagonal = double_w;
            }
        }

        if (double_diagonal > 0.0) {
            if (double_diagonal > fmaxlength)    //找红线的最大长度
            {
                fmaxlength = double_diagonal;
            }
        }
    }

    //释放内存
    delete[]uchar_temp_img;
    uchar_temp_img = NULL;
    delete[]uchar_dst_img;
    uchar_dst_img = NULL;
    delete[]int_label_map;
    int_label_map = NULL;

    return fmaxlength;

}

/*******************************************************
*Function:   识别糙米方案下深黄米(true:是深黄米)
*Input:
*            mat_ori_img         输入的G分量图像
*            mat_bwimg           输入的二值图像
*            int_row，int_col    输入图像的行列值
*            double_thr          输入的色选阈值
*Output:
*            mat_yellow_dst_img     输出的结果图像
*Modify:[ADD] BY ZSC 2025/02/14
*******************************************************/
float ScreenCustom::MyfvA2::_MyBrownRegYellow(Mat &mat_ori_img, Mat &mat_bwimg, int int_row, int int_col, double double_thr)
{
    //初始化
    bool flag = false;           //是否为深黄米标签
    int int_bw_area = 0;         //二值图像面积
    int int_dst_area = 0;        //深黄识别区域面积
    double double_rate = 0.0;    //深黄识别区域面积占比
    double fYellowRate = 0.0;    //深黄识别区域色差值
    //Mat mat_yellow_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);    //深黄米二值结果图像

    //分离三通道
    vector <Mat> vec_channels;
    Mat mat_rimg, mat_gimg, mat_bimg;
    split(mat_ori_img, vec_channels);
    mat_bimg = vec_channels[2];
    mat_gimg = vec_channels[1];
    mat_rimg = vec_channels[0];

    //红蓝色差
    Mat mat_rb_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);    //色差结果图像
    RBColorSel(mat_rimg, mat_bimg, mat_bwimg, mat_rb_dst_img, int_row, int_col, double_thr, fYellowRate);
    //imwrite("h.png", mat_rb_dst_img);

    //过纯度
    Mat mat_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);
    RegPure(mat_rb_dst_img, mat_bwimg, mat_dst_img, 4, 4, 8, int_row, int_col);

    //计算面积占比
    int_dst_area = sum(mat_dst_img)[0] / 255;
    int_bw_area = sum(mat_bwimg)[0] / 255;
    if (int_bw_area > 0)
    {
        double_rate = 1.0 * int_dst_area / int_bw_area;
    }

    //cout<<"double_rate1 = "<<double_rate<<endl;
    //判定是否满足深黄阈值
    if (double_rate > 0.0)
    {
        flag = true;
        //memcpy(sAlgRetRice.mat_yellow_dst_img.data, mat_dst_img.data, int_row * int_col);
    }

    return double_rate;
}

/*******************************************************
*Function:   碾米段留皮留胚和白米的识别
*Input:
*            ori_img              输入RGB图像
*            infra_img            输入850图像
*            mat_bwimg            输入二值图像
*            mat_seg_out_img      输入分割结果图像
*Output:
*            line_label           是留皮米
*            embroy_label         是留胚米
*            white_label          是白米
*Modify:[ADD] BY ZSC(02622) 2025/08/11
*******************************************************/
void ScreenCustom::MyfvA2::_MyRollingLineEmbroyWhite(Mat ori_img, Mat infra_img, Mat mat_bwimg, Mat mat_seg_out_img,
                                                     int int_best_angle, double fYellowThr, double fDeepYellowThr,
                                                     structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet) {
    //初始化
    sAlgRet.line_gray = 0.0;
    sAlgRet.embroy_gray = 0.0;
    sAlgRet.lesion_gray = 0.0;
    sAlgRet.white_gray = 0.0;
    sAlgRet.lesion_area = 0;
    sAlgRet.embroy_area = 0;
    sAlgRet.line_area = 0;
    sAlgRet.white_area = 0;
    sAlgRet.fwhite_rate = 0.0;
    sAlgRet.nembroy_num = 0;
    sAlgRet.fline_length = 0.0;

    // 预计算常量
    const int int_best_angle_offset = (4 - int_best_angle) * 128;
    int int_row = ori_img.rows;
    int int_col = ori_img.cols;
    int int_newcol = mat_seg_out_img.cols;
    uchar *uchar_data;
    uchar *uchar_bw_data;
    uchar *uchar_embroy_data;
    uchar *uchar_line_data;
    uchar *uchar_lesion_data;
    uchar *uchar_white_data;

    Mat embroy_img = Mat::zeros(int_row, int_col, CV_8UC1);
    Mat line_img = Mat::zeros(int_row, int_col, CV_8UC1);
    Mat lesion_img = Mat::zeros(int_row, int_col, CV_8UC1);
    Mat white_img = Mat::zeros(int_row, int_col, CV_8UC1);
    for (int int_i = 0; int_i < int_row; int_i++) {
        uchar_data = mat_seg_out_img.ptr<uchar>(int_i);
        uchar_bw_data = mat_bwimg.ptr<uchar>(int_i);
        uchar_embroy_data = embroy_img.ptr<uchar>(int_i);
        uchar_line_data = line_img.ptr<uchar>(int_i);
        uchar_lesion_data = lesion_img.ptr<uchar>(int_i);
        uchar_white_data = white_img.ptr<uchar>(int_i);
        for (int int_j = 0; int_j < int_newcol; int_j++) {
            if(int_j < 384){
                int int_val_b = 0;
                int_val_b = ori_img.at<Vec3b>(int_i, int_j)[2];
                int int_val_r = 0;
                int_val_r = ori_img.at<Vec3b>(int_i, int_j)[0];
                if (uchar_data[int_j] == SG_Lesion && uchar_bw_data[int_j] == 255) {
                    sAlgRet.lesion_gray += int_val_b;
                    sAlgRet.lesion_area++;
                    uchar_lesion_data[int_j] = 255;
                }
                if (uchar_data[int_j] == SG_Embroy && uchar_bw_data[int_j] == 255 && int_val_r > 70) {
                    sAlgRet.embroy_gray += int_val_b;
                    sAlgRet.embroy_area++;
                    uchar_embroy_data[int_j] = 255;
                }
                if (uchar_data[int_j] == SG_Line && uchar_bw_data[int_j] == 255) {
                    sAlgRet.line_gray += int_val_b;
                    sAlgRet.line_area++;
                    uchar_line_data[int_j] = 255;
                }
            }else{
                int int_val_n = 0;
                int_val_n = infra_img.at<Vec3b>(int_i, int_j - int_best_angle_offset)[0];
                if (int_j > 384 && uchar_data[int_j] == SG_White && uchar_bw_data[int_j - int_best_angle_offset] == 255)
                {
                    uchar_white_data[int_j - int_best_angle_offset] = 255;
                    sAlgRet.white_gray += int_val_n;
                    sAlgRet.white_area++;
                }
            }

        }
    }

    //开运算
    if (sAlgRet.lesion_area > 0) {
        Mat element = getStructuringElement(MORPH_RECT, Size(3, 3));
        morphologyEx(embroy_img, embroy_img, MORPH_OPEN, element);
        sAlgRet.embroy_area = sum(embroy_img)[0] / 255;
        sAlgRet.embroy_gray = 0;
        for (int int_i = 0; int_i < int_row; int_i++) {
            uchar_embroy_data = embroy_img.ptr<uchar>(int_i);
            for (int int_j = 0; int_j < int_col; int_j++) {
                int int_val_b = 0;
                int_val_b = ori_img.at<Vec3b>(int_i, int_j)[2];
                if (uchar_embroy_data[int_j] == 255) {
                    sAlgRet.embroy_gray += int_val_b;
                }
            }
        }
    }

    //! 预测为留皮米
    if (sAlgRet.line_area > 0)
    {
        printf("BXReg\n");
        sAlgRet.line_label = _MyMillingPredictRegBackLine(ori_img, line_img, int_row, int_col, sAlgRet);
    }
    //! 预测为留胚米
    if (sAlgRet.embroy_area > 0)
    {
        printf("LPReg\n");
        sAlgRet.embroy_label = _MyMillingPredictRegEmbroy(ori_img, embroy_img, int_row, int_col, sAlgRet);
    }
    //! 预测为病斑米
    if (sAlgRet.lesion_area > 0)
    {
        printf("BBReg\n");
        sAlgRet.lesion_label = _MyMillingPredictRegLesion(ori_img, lesion_img, sAlgRet.mat_line_dst_img, int_row, int_col, sAlgRet);
    }

    cout<<"whitereae1 = "<<sAlgRet.white_area<<endl;

    //! 预测为白米(姿态异常不识别白)
    if (sAlgRet.white_area > 0)
    {
        printf("BReg\n");
        sAlgRet.white_label = _MyMillingPredictRegWhite(sAlgRetRice.InfraMat, sAlgRetRice.bwMat, white_img, int_row, int_col, sAlgRetRice.best_angle, sAlgRetRice, sAlgRet);
        if (sAlgRet.white_label && sAlgRetRice.bPosture && !sAlgRet.bBrokenRice)
        {
            sAlgRet.bPstWhit = true;
            sAlgRet.white_label = false;
            return;
        }
    }

    //! 识别深黄米
    Mat mat_ly_img;
    float fLYellowRate = 0.0;    //深黄识别区域色差值
    if (_MyMillingPredictRegYellow(ori_img, sAlgRetRice.bwMat, int_row, int_col, fDeepYellowThr, fYellowThr, sAlgRet, mat_ly_img, fLYellowRate))
    {
        sAlgRet.bYellowRice = true;    //是深黄米
    }
    else
    {
        //cout <<"huang = "<< fLYellowRate <<endl;
        //imwrite("huang.png", mat_LY_IMG);
        //! 识别浅黄米
        sAlgRet.bLightYellowRice = _MyMillingPredictRegLightYellow(ori_img, sAlgRetRice.bwMat, mat_ly_img, int_row, int_col, fLYellowRate, sAlgRet);
    }

    //imwrite("embroy.png", embroy_img);
    //imwrite("line.png", line_img);
}

/*******************************************************
*Function:   颜色分级处理（计算留皮度）
*Input:
*            ori_img              输入rgb图像
*            bw_img               输入二值图像
*            int_row,int_col      输入图像的行列
*Output:
*            nLPDArea             输出留皮度分子
*Modify:[ADD] BY ZSC 2024/05/09
*******************************************************/
void ScreenCustom::MyfvA2::_MyPosterizeImg(Mat ori_img, Mat bw_img, int nrow, int ncol, double flpd_thr, structAlgRet &sAlgRet)
{
    int nLPDArea = 0;
    sAlgRet.nLPDRegArea = 0;

    //分离通道
    Mat Rimg, Gimg, Bimg;
    vector<Mat> channels;
    Mat pImg = ori_img;
    split(pImg, channels);
    Rimg = channels[0];
    Gimg = channels[1];
    Bimg = channels[2];

    //计算
    uchar *RImgdata;
    uchar *BImgdata;
    uchar *bwdata;
    uchar *test_data;
    Mat test_img = Mat::zeros(nrow, ncol, CV_8UC1);
    for (int i = 0; i < nrow; i++)
    {
        RImgdata = Rimg.ptr<uchar>(i);
        BImgdata = Bimg.ptr<uchar>(i);
        bwdata = bw_img.ptr<uchar>(i);
        test_data = test_img.ptr<uchar>(i);
        for (int j = 0; j < ncol; j++)
        {
            if (bwdata[j] == 255 && (100.0 * RImgdata[j] / (RImgdata[j] + BImgdata[j]) > flpd_thr)){

                nLPDArea++;
                test_data[j] = 255;
            }
        }
    }
    //腐蚀
    if (nLPDArea > 0){
        Mat mat_element = getStructuringElement(MORPH_RECT, Size(3, 3));
        morphologyEx(test_img, test_img, MORPH_OPEN, mat_element);

        sAlgRet.mat_lpd_dst_img = test_img;
        sAlgRet.nLPDRegArea = sum(test_img)[0] / 255;
    }

}

//! 红背线和其他背线区分
string ScreenCustom::MyfvA2::_MyRedlineReg(Mat mat_ori_img, Mat mat_line_dst_img, double fRedLineThr)
{
    // 根据权重调整判断逻辑
    if (fabs(fRedLineThr) < 1e-8) {
        // 阈值为0时，总是返回other_line
        return "other_line";
    }
    else if (fabs(fRedLineThr-100) < 1e-8) {
        // 阈值为100时，总是返回red_line
        return "red_line";
    }
    else {// 1. 转换颜色空间
        Mat lab_img;
        cvtColor(mat_ori_img, lab_img, COLOR_RGB2Lab);
        int int_row = mat_ori_img.rows;
        int int_col = mat_ori_img.cols;

        // 2.保留最大连通域
        uchar *uchar_pure_img = new uchar[int_row * int_col];
        memset(uchar_pure_img, 0, int_row * int_col);
        uchar *uchar_pure_img1 = new uchar[int_row * int_col];
        memset(uchar_pure_img1, 0, int_row * int_col);
        memcpy(uchar_pure_img, mat_line_dst_img.data, int_row * int_col);
        RetainMaxConnect(uchar_pure_img, uchar_pure_img1, int_row, int_col);
        Mat mat_tmp_img = Mat::zeros(int_row, int_col, CV_8UC1);
        memcpy(mat_tmp_img.data, uchar_pure_img1, int_row *int_col);
        delete[]uchar_pure_img;
        delete[]uchar_pure_img1;

        // 3.计算前景区域平均LAB值（限定缺陷像素 G<165，滤除掩码边缘非缺陷像素）
        Mat mat_g_channel;
        extractChannel(mat_ori_img, mat_g_channel, 1);   // 原图为RGB顺序，通道1为G
        Mat mat_valid_mask = (mat_tmp_img > 0) & (mat_g_channel < 165);
        if (countNonZero(mat_valid_mask) == 0) {
            mat_valid_mask = mat_tmp_img > 0;            // 保护：全部被滤除时回退原掩码
        }
        Scalar avg_lab = mean(lab_img, mat_valid_mask);
        Vec3d target_lab(avg_lab[1], avg_lab[2]);

        // 4.定义颜色
        map<string, Vec3d> ref_colors = {
                {"red_line", {140.15, 140.52}},
                {"other_line", {136.13, 140.10}}
        };

        // 5.计算色差
        map<string, double> result;
        for(map<string, Vec3d>::const_iterator it = ref_colors.begin(); it != ref_colors.end(); ++it){
            const string& name = it->first;
            const Vec3d& ref = it->second;
            double de76 = norm(target_lab - ref, NORM_L2);
            result[name] = de76;
        }

        /*// 6.找到最小值输出
    map<string, double>::const_iterator min_it = min_element(result.begin(), result.end(),
                              [](const pair<string, double>& a, const pair<string, double>& b) {return a.second < b.second;});
    return min_it->first;*/

        // 6.根据阈值调整分类结果：fRedLineThr 越大越偏向 red_line
        double red_line_de76 = result["red_line"];
        double other_line_de76 = result["other_line"];

        // 偏移量取两参考色距离的1.2倍（由 ref_colors 现算，换设备/产线只改参考色即可，无需重新标定）：
        //   由三角不等式 |de_red - de_other| <= |ref_red - ref_other| 恒成立，
        //   thr=100 时偏移 >= 任意样本的 de_red-de_other，保证全部判 red_line；
        //   thr=50 时无偏，等价最近邻；thr 增大时逐步偏向 red_line
        double ref_dist = norm(Vec3d(ref_colors["red_line"]) - Vec3d(ref_colors["other_line"]), NORM_L2);
        double red_score = red_line_de76 - (fRedLineThr - 50.0) / 50.0 * 1.2 * ref_dist;
        double other_score = other_line_de76;
   
        cout << "red_score = "<<red_score<<endl;
        cout << "other_score = "<<other_score<<endl;


        // 中间值时，根据加权得分判断
        if (red_score < other_score) {
            return "red_line";
        } else {
            return "other_line";
        }
    }
}

/*******************************************************
*Function:   稻谷检测结果按角度处理
*Input:
*            detect_inputs      输入检测结果
*Output:
*            detect_outputs     输出的结果
*Modify:[ADD] BY ZSC 2025/11/15
*******************************************************/
int ScreenCustom::MyfvA2::_MyPaddyLabelPriority(std::vector<BBox> detect_inputs, int ncol, double (fPaddyThr)[14], std::vector<BBox>& detect_outputs, double *mylabelsprob) {
    //初始化
    BBox bbox1, bbox2, bbox3;
    const int nnumlabels = 14;
    bbox1.prob = 0.0;
    bbox2.prob = 0.0;
    bbox3.prob = 0.0;
    int mylabelsnum[nnumlabels] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    int nlabel = -1;

    //每个角度标签优先级判断
    for (int int_i = 0; int_i < detect_inputs.size(); int_i++) {
        if (detect_inputs[int_i].cx >= 0 && detect_inputs[int_i].cx < ncol / 3)    //第一角度
        {
            if (detect_inputs[int_i].prob > bbox1.prob) {
                bbox1.cx = detect_inputs[int_i].cx;
                bbox1.cy = detect_inputs[int_i].cy;
                bbox1.bw = detect_inputs[int_i].bw;
                bbox1.bh = detect_inputs[int_i].bh;
                bbox1.label = detect_inputs[int_i].label;
                bbox1.prob = detect_inputs[int_i].prob;

                cout<<"label1 = "<<bbox1.label<<"; prob1 = "<<bbox1.prob<<endl;

                //黑稻谷或者浅绿稻谷不满足阈值置为purevariety
                if(bbox1.label == 0 && bbox1.prob < fPaddyThr[0]){
                    bbox1.label = 8;
                }else if(bbox1.label == 1 && bbox1.prob < fPaddyThr[1]){
                    bbox1.label = 8;
                }else if(bbox1.label == 6 && bbox1.prob < fPaddyThr[6]){
                    bbox1.label = 8;
                }else if(bbox1.label == 13 && bbox1.prob < fPaddyThr[13]){
                    bbox1.label = 8;
                }else if(bbox1.label == 9 && bbox1.prob < fPaddyThr[9]){
                    bbox1.label = 8;
                }
            }
        } else if (detect_inputs[int_i].cx >= ncol / 3 && detect_inputs[int_i].cx < 2 * ncol / 3)    //第二角度
        {
            if (detect_inputs[int_i].prob > bbox2.prob) {
                bbox2.cx = detect_inputs[int_i].cx;
                bbox2.cy = detect_inputs[int_i].cy;
                bbox2.bw = detect_inputs[int_i].bw;
                bbox2.bh = detect_inputs[int_i].bh;
                bbox2.label = detect_inputs[int_i].label;
                bbox2.prob = detect_inputs[int_i].prob;

                cout<<"label2 = "<<bbox2.label<<"; prob2 = "<<bbox2.prob<<endl;

                //黑稻谷或者浅绿稻谷不满足阈值置为purevariety
                if(bbox2.label == 0 && bbox2.prob < fPaddyThr[0]){
                    bbox2.label = 8;
                }else if(bbox2.label == 1 && bbox2.prob < fPaddyThr[1]){
                    bbox2.label = 8;
                }else if(bbox2.label == 6 && bbox2.prob < fPaddyThr[6]){
                    bbox2.label = 8;
                }else if(bbox2.label == 13 && bbox2.prob < fPaddyThr[13]){
                    bbox2.label = 8;
                }else if(bbox2.label == 9 && bbox2.prob < fPaddyThr[9]){
                    bbox2.label = 8;
                }
            }
        } else if (detect_inputs[int_i].cx >= 2 * ncol / 3 && detect_inputs[int_i].cx < 3 * ncol / 3)    //第三角度
        {
            if (detect_inputs[int_i].prob > bbox3.prob) {
                bbox3.cx = detect_inputs[int_i].cx;
                bbox3.cy = detect_inputs[int_i].cy;
                bbox3.bw = detect_inputs[int_i].bw;
                bbox3.bh = detect_inputs[int_i].bh;
                bbox3.label = detect_inputs[int_i].label;
                bbox3.prob = detect_inputs[int_i].prob;

                cout<<"label3 = "<<bbox3.label<<"; prob3 = "<<bbox3.prob<<endl;

                //黑稻谷或者浅绿稻谷不满足阈值置为purevariety
                if(bbox3.label == 0 && bbox3.prob < fPaddyThr[0]){
                    bbox3.label = 8;
                }else if(bbox3.label == 1 && bbox3.prob < fPaddyThr[1]){
                    bbox3.label = 8;
                }else if(bbox3.label == 6 && bbox3.prob < fPaddyThr[6]){
                    bbox3.label = 8;
                }else if(bbox3.label == 13 && bbox3.prob < fPaddyThr[13]){
                    bbox3.label = 8;
                }else if(bbox3.label == 9 && bbox3.prob < fPaddyThr[9]){
                    bbox3.label = 8;
                }
            }
        }
    }

    //合并识别框
    if (bbox1.prob > 0.0) {
        detect_outputs.push_back(bbox1);
        mylabelsnum[bbox1.label]++;
        if (bbox1.prob > mylabelsprob[bbox1.label]) {
            mylabelsprob[bbox1.label] = bbox1.prob;
        }
    }
    if (bbox2.prob > 0.0) {
        detect_outputs.push_back(bbox2);
        mylabelsnum[bbox2.label]++;
        if (bbox2.prob > mylabelsprob[bbox2.label]) {
            mylabelsprob[bbox2.label] = bbox2.prob;
        }
    }
    if (bbox3.prob > 0.0) {
        detect_outputs.push_back(bbox3);
        mylabelsnum[bbox3.label]++;
        if (bbox3.prob > mylabelsprob[bbox3.label]) {
            mylabelsprob[bbox3.label] = bbox3.prob;
        }
    }

    //标签逻辑判定(blackkernel,blackspot,contaminant,deepgreen,erroimg,failedkernel,immature
    //lightgreen,purevarity,spiral,brownrice,greenrice,redrice, mutantcontant)
    int nTotalLabelsNum = 0;
    for(int i = 0; i< nnumlabels; i++){
        nTotalLabelsNum += mylabelsnum[i];
    }
    if(nTotalLabelsNum > 3 || mylabelsnum[4] > 1){
        nlabel = 4;  //erroimg
    }else if(mylabelsnum[0] > 2){  //三个角度都是黑稻谷才算黑稻谷
        nlabel = 0;  //blackkernel
    }else if(mylabelsnum[1] > 0 || mylabelsnum[0] > 0){
        nlabel = 1;  //blackspot
    }else if(mylabelsnum[10] > 0 || mylabelsnum[11] > 0 || mylabelsnum[12] > 0){
        nlabel = 10;  //brownrice
    }else if(mylabelsnum[9] > 0){
        nlabel = 9;  //spiral
    }else if(mylabelsnum[2] > 0){  //contaminant
        nlabel = 2;
    }else if(mylabelsnum[6] > 0){  // immature
        nlabel = 6;
    }else if(mylabelsnum[5] > 0){  //failedkernel
        nlabel = 5;
    }else if(mylabelsnum[3] > 0){  //deepgreen
        nlabel = 3;
    }else if(mylabelsnum[7] > 0){  //lightgreen
        nlabel = 7;
    }else if(mylabelsnum[13] > 0){  //mutantcontant
        nlabel = 11;
    }else if(mylabelsnum[8] > 0){  //purevarity
        nlabel = 8;
    }

    return nlabel;
}

/*
 * 固定颜色评分参数。与 deepgreen_color_threshold.py 顶部的常量保持一致，
 * 不再从 JSON 文件加载，也不需要在接口间传递模型对象。
 * 所需头文件：opencv2/opencv.hpp、algorithm、array、cmath、vector。
 */
struct DeepGreenColorParams {
    std::array<double, 6> weights{{-2.3922740665223188,
                                   -85.12645030351788,
                                   82.73417071928992,
                                   9.102689552037406,
                                   -0.10682983048559258,
                                   96.19149786024403
                                  }};
    double raw_score_lower_anchor = -3.0;
    double raw_score_upper_anchor = 12.5;
    double green_score_lower_bound = 0.02;
    double green_score_upper_bound = 0.98;
    double mean_value_max = 90.0;
    double normalized_exg_min_exclusive = -0.03;
    double green_blue_contrast_min_exclusive = 0.01;
    double green_hue_fraction_min_exclusive = 0.3;
    double dark_green_fraction_min_exclusive = 0.55;
    double floor_base = 0.82;
    double darkness_weight = 0.1;
    double channel_evidence_weight = 0.08;
    double darkness_reference_value = 95.0;
    double darkness_range = 40.0;
    double channel_reference = 0.01;
    double channel_range = 0.06;
};

const DeepGreenColorParams kDeepGreenColorParams = {};

double DeepGreenClip(double value, double low, double high) {
    return std::max(low, std::min(value, high));
}

bool DeepGreenScoreOneView(
        const cv::Mat& view_bgr,
        const cv::Mat& view_bw,
        double& green_score) {
    const DeepGreenColorParams& params = kDeepGreenColorParams;
    if (view_bgr.cols != 128 || view_bgr.rows != 128 ||
        view_bgr.type() != CV_8UC3 ||
        view_bw.cols != 128 || view_bw.rows != 128 ||
        view_bw.type() != CV_8UC1) {
        return false;
    }

    // bwMat 中非零像素作为稻谷前景。保留最大连通域，过滤分割噪点；
    // 与原来自动生成掩码的路径一样，最大前景面积至少为 100。
    cv::Mat binary_mask;
    cv::compare(view_bw, cv::Scalar::all(0), binary_mask, cv::CMP_GT);
    cv::Mat component_labels, stats, centroids;
    const int component_count = cv::connectedComponentsWithStats(
            binary_mask, component_labels, stats, centroids, 8, CV_32S);
    if (component_count <= 1) {
        return false;
    }
    int largest_label = 1;
    int largest_area = stats.at<int>(1, cv::CC_STAT_AREA);
    for (int label = 2; label < component_count; ++label) {
        const int area = stats.at<int>(label, cv::CC_STAT_AREA);
        if (area > largest_area) {
            largest_area = area;
            largest_label = label;
        }
    }
    if (largest_area < 100) {
        return false;
    }
    cv::Mat foreground;
    cv::compare(component_labels, largest_label, foreground, cv::CMP_EQ);

    cv::Mat float_view, bgr;
    cvtColor(view_bgr, bgr,COLOR_RGB2BGR);
    bgr.convertTo(float_view, CV_32FC3);

    cv::Mat hsv;
    cv::cvtColor(bgr, hsv, cv::COLOR_BGR2HSV);

    double sum_exg = 0.0;
    double sum_gb = 0.0;
    double sum_gr = 0.0;
    double sum_low_brightness_gb = 0.0;
    int foreground_count = 0;
    int green_hue_count = 0;
    int dark_green_count = 0;
    int low_brightness_count = 0;
    double sum_value = 0.0;

    for (int y = 0; y < 128; ++y) {
        const uchar* mask_row = foreground.ptr<uchar>(y);
        const cv::Vec3f* bgr_row = float_view.ptr<cv::Vec3f>(y);
        const cv::Vec3b* hsv_row = hsv.ptr<cv::Vec3b>(y);
        for (int x = 0; x < 128; ++x) {
            if (mask_row[x] == 0) {
                continue;
            }
            const float blue = bgr_row[x][0];
            const float green = bgr_row[x][1];
            const float red = bgr_row[x][2];
            const float rgb_sum = red + green + blue + 1e-6f;
            const float exg = (2.0f * green - red - blue) / rgb_sum;
            const float gb = (green - blue) / rgb_sum;
            const float gr = (green - red) / rgb_sum;
            const int hue_degrees_twice = static_cast<int>(hsv_row[x][0]) * 2;
            const int saturation = static_cast<int>(hsv_row[x][1]);
            const int value = static_cast<int>(hsv_row[x][2]);
            const bool green_hue = hue_degrees_twice >= 25 &&
                                   hue_degrees_twice <= 100 && saturation >= 25;
            const bool dark_green = value < 155 && gb > 0.012f &&
                                    (green_hue || gb > 0.035f || exg > 0.025f);

            sum_exg += exg;
            sum_gb += gb;
            sum_gr += gr;
            sum_value += value;
            ++foreground_count;
            green_hue_count += green_hue ? 1 : 0;
            dark_green_count += dark_green ? 1 : 0;
            if (value < 155) {
                sum_low_brightness_gb += gb;
                ++low_brightness_count;
            }
        }
    }
    if (foreground_count == 0) {
        return false;
    }

    const double inv_count = 1.0 / foreground_count;
    const double features[7] = {
            sum_exg * inv_count,
            sum_gb * inv_count,
            sum_gr * inv_count,
            static_cast<double>(green_hue_count) * inv_count,
            static_cast<double>(dark_green_count) * inv_count,
            low_brightness_count > 0
            ? sum_low_brightness_gb / low_brightness_count
            : sum_gb * inv_count,
            (sum_value * inv_count) / 255.0
    };

    double raw_score = 0.0;
    for (int i = 0; i < 6; ++i) {
        raw_score += features[i] * params.weights[i];
    }
    const double base_score = DeepGreenClip(
            (raw_score - params.raw_score_lower_anchor) /
            (params.raw_score_upper_anchor - params.raw_score_lower_anchor),
            params.green_score_lower_bound, params.green_score_upper_bound);

    const double mean_value = features[6] * 255.0;
    double low_brightness_floor = 0.0;
    const bool is_dark_green =
            mean_value <= params.mean_value_max &&
            features[0] > params.normalized_exg_min_exclusive &&
            features[1] > params.green_blue_contrast_min_exclusive &&
            features[3] > params.green_hue_fraction_min_exclusive &&
            features[4] > params.dark_green_fraction_min_exclusive;
    if (is_dark_green) {
        const double darkness = DeepGreenClip(
                (params.darkness_reference_value - mean_value) /
                params.darkness_range,
                0.0, 1.0);
        const double channel_evidence = DeepGreenClip(
                (features[1] - params.channel_reference) / params.channel_range,
                0.0, 1.0);
        low_brightness_floor = std::min(
                1.0, params.floor_base +
                     params.darkness_weight * darkness +
                     params.channel_evidence_weight * channel_evidence);
    }
    green_score = DeepGreenClip(std::max(base_score, low_brightness_floor),
            params.green_score_lower_bound,
            params.green_score_upper_bound);
    return true;
}

// 绿度分数直接由原图像素计算
void ScreenCustom::MyfvA2::_AdjustDeepGreenAndPureVarityByColorThreshold(
        const cv::Mat& paddy_image,
        const cv::Mat& bw_image,
        double deepGreenColorThrershed,
        std::vector<int>& output_labels,
        double* mylabelsprob) {
    const int kDeepGreen = static_cast<int>(DeepGreen_Paddy);
    const int kPureVarity = static_cast<int>(PureVarity_Paddy);
    if (deepGreenColorThrershed < 0.0) {
        deepGreenColorThrershed = 0.0;
    } else if (deepGreenColorThrershed > 100.0) {
        deepGreenColorThrershed = 100.0;
    }

    // 用户阈值越大，所需最低绿度越低，因此输出绿稻谷越多。
    const double min_green_score =
            (100.0 - deepGreenColorThrershed) / 100.0;

    if (paddy_image.cols != 384 || paddy_image.rows != 128 ||
        paddy_image.type() != CV_8UC3 ||
        bw_image.cols != 384 || bw_image.rows != 128 ||
        bw_image.type() != CV_8UC1) {
        return;
    }

    // 原图和二值图使用相同的 128 列边界切分；颜色特征来自 BGR，
    // 每个视角的前景掩码直接来自 bwMat。最终取三视角最高分。
    double view_green_score[3] = {0.0, 0.0, 0.0};
    for (int view_index = 0; view_index < 3; ++view_index) {
        const cv::Rect roi(view_index * 128, 0, 128, 128);
        if (!DeepGreenScoreOneView(paddy_image(roi), bw_image(roi),
                                   view_green_score[view_index])) {
            // 与 Python 一样：任一视角缺少有效前景时不进行整图分类。
            return;
        }
    }
    const double merged_green_score = std::max(
            view_green_score[0],
            std::max(view_green_score[1], view_green_score[2]));

    if (!std::isfinite(merged_green_score)) {
        return;
    }

    bool has_exclusive_group = false;
    bool has_other_defect = false;
    for (std::size_t i = 0; i < output_labels.size(); ++i) {
        const int label = output_labels[i];
        if (label == static_cast<int>(Erro_Img) ||
            label == static_cast<int>(Contaminant_Label) ||
            label == static_cast<int>(Brown_Rice) ||
            label == static_cast<int>(RedBrown_Rice) ||
            label == static_cast<int>(BrokenBrown_Rice) ||
            label == static_cast<int>(BrokenRedBrown_Rice)) {
            has_exclusive_group = true;
        } else if (label != kDeepGreen && label != kPureVarity) {
            has_other_defect = true;
        }
    }

    // 异常图、杂质、糙米类沿用优先级接口的互斥输出，不参与绿度重判定。
    if (has_exclusive_group) {
        return;
    }

    const bool classify_as_deep_green =
            merged_green_score >= min_green_score;
    std::vector<int> adjusted_labels;
    adjusted_labels.reserve(output_labels.size() + 1);

    for (std::size_t i = 0; i < output_labels.size(); ++i) {
        const int label = output_labels[i];
        if (label != kDeepGreen && label != kPureVarity) {
            adjusted_labels.push_back(label);
        }
    }

    if (classify_as_deep_green) {
        adjusted_labels.push_back(kDeepGreen);
    } else if (!has_other_defect) {
        // 只有绿稻谷/好稻谷候选时，未达到绿度要求则输出好稻谷。
        adjusted_labels.push_back(kPureVarity);
    }

    output_labels.swap(adjusted_labels);

    if (mylabelsprob != nullptr) {
        mylabelsprob[kDeepGreen] =
                classify_as_deep_green ? merged_green_score : 0.0;
        mylabelsprob[kPureVarity] =
                (!classify_as_deep_green && !has_other_defect)
                ? (1.0 - merged_green_score) : 0.0;
    }
}

// 绿度分数直接由原图像素计算
void ScreenCustom::MyfvA2::_AdjustGreenAndPureVarityByColorThreshold(const cv::Mat& paddy_image,const cv::Mat& bw_image,
                                                                     double GreenColorThrershed,
                                                                     double deepGreenColorThrershed,
                                                                     bool &bGreenPaddy, bool &bDeepGreenPaddy,
                                                                     double &fGreenNess) {
    bGreenPaddy = false;
    bDeepGreenPaddy = false;

    if (GreenColorThrershed < 0.0) {
        GreenColorThrershed = 0.0;
    } else if (GreenColorThrershed > 100.0) {
        GreenColorThrershed = 100.0;
    }

    // 用户阈值越大，所需最低绿度越低，因此输出绿稻谷越多。
    const double min_green_score = (100.0 - GreenColorThrershed) / 100.0;
    const double deep_green_score = (100.0 - deepGreenColorThrershed) / 100.0;

    if (paddy_image.cols != 384 || paddy_image.rows != 128 ||
        paddy_image.type() != CV_8UC3 ||
        bw_image.cols != 384 || bw_image.rows != 128 ||
        bw_image.type() != CV_8UC1) {
        return;
    }

    // 原图和二值图使用相同的 128 列边界切分；颜色特征来自 BGR，
    // 每个视角的前景掩码直接来自 bwMat。最终取三视角最高分。
    double view_green_score[3] = {0.0, 0.0, 0.0};
    for (int view_index = 0; view_index < 3; ++view_index) {
        const cv::Rect roi(view_index * 128, 0, 128, 128);
        if (!DeepGreenScoreOneView(paddy_image(roi), bw_image(roi),
                                   view_green_score[view_index])) {
            // 与 Python 一样：任一视角缺少有效前景时不进行整图分类。
            return;
        }
    }
    const double merged_green_score = std::max(
            view_green_score[0],
            std::max(view_green_score[1], view_green_score[2]));

    if (!std::isfinite(merged_green_score)) {
        return;
    }

    fGreenNess = 1.0 - merged_green_score;

    const bool classify_as_deep_green = merged_green_score >= min_green_score;

    if (classify_as_deep_green) {
        bGreenPaddy = true;
        if (merged_green_score > deep_green_score){
            bDeepGreenPaddy = true;
        }
    }

}

/*******************************************************
*Function:   稻谷检测结果按角度处理
*Input:
*            detect_inputs      输入检测结果
*Output:
*            detect_outputs     输出的结果
*Modify:[ADD] BY ZSC 2025/11/15
*******************************************************/
int ScreenCustom::MyfvA2::_MyDomesticPaddyLabelPriority(std::vector<BBox> detect_inputs, int ncol, double (fPaddyThr)[16], std::vector<BBox>& detect_outputs, double *mylabelsprob) {
    //初始化
    BBox bbox1, bbox2, bbox3;
    const int nnumlabels = 16;
    bbox1.prob = 0.0;
    bbox2.prob = 0.0;
    bbox3.prob = 0.0;
    int mylabelsnum[nnumlabels] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    int nlabel = -1;

    //每个角度标签优先级判断(lackkernel,blackspot,moldy,by,zy,cy,deepgreen,brownrice,redrice,immature,contaminant,erroimg,\
    // purevarity,spiral)
    for (int int_i = 0; int_i < detect_inputs.size(); int_i++) {
        if (detect_inputs[int_i].cx >= 0 && detect_inputs[int_i].cx < ncol / 3)    //第一角度
        {
            if (detect_inputs[int_i].prob > bbox1.prob) {
                bbox1.cx = detect_inputs[int_i].cx;
                bbox1.cy = detect_inputs[int_i].cy;
                bbox1.bw = detect_inputs[int_i].bw;
                bbox1.bh = detect_inputs[int_i].bh;
                bbox1.label = detect_inputs[int_i].label;
                bbox1.prob = detect_inputs[int_i].prob;

                cout<<"label1 = "<<bbox1.label<<"; prob1 = "<<bbox1.prob<<",thr = "<<fPaddyThr[bbox1.label]<<endl;

                //不满足阈值置为purevariety
                if(bbox1.prob < fPaddyThr[bbox1.label]){
                    bbox1.label = 12;
                    cout<<"Change label1 = "<<bbox1.label<<"; prob1 = "<<bbox1.prob<<endl;
                }
            }
        } else if (detect_inputs[int_i].cx >= ncol / 3 && detect_inputs[int_i].cx < 2 * ncol / 3)    //第二角度
        {
            if (detect_inputs[int_i].prob > bbox2.prob) {
                bbox2.cx = detect_inputs[int_i].cx;
                bbox2.cy = detect_inputs[int_i].cy;
                bbox2.bw = detect_inputs[int_i].bw;
                bbox2.bh = detect_inputs[int_i].bh;
                bbox2.label = detect_inputs[int_i].label;
                bbox2.prob = detect_inputs[int_i].prob;

                cout<<"label2 = "<<bbox2.label<<"; prob2 = "<<bbox2.prob<<",thr = "<<fPaddyThr[bbox2.label]<<endl;

                //不满足阈值置为purevariety
                if(bbox2.prob < fPaddyThr[bbox2.label]){
                    bbox2.label = 12;
                    cout<<"Change label2 = "<<bbox2.label<<"; prob1 = "<<bbox2.prob<<endl;
                }
            }
        } else if (detect_inputs[int_i].cx >= 2 * ncol / 3 && detect_inputs[int_i].cx < 3 * ncol / 3)    //第三角度
        {
            if (detect_inputs[int_i].prob > bbox3.prob) {
                bbox3.cx = detect_inputs[int_i].cx;
                bbox3.cy = detect_inputs[int_i].cy;
                bbox3.bw = detect_inputs[int_i].bw;
                bbox3.bh = detect_inputs[int_i].bh;
                bbox3.label = detect_inputs[int_i].label;
                bbox3.prob = detect_inputs[int_i].prob;

                cout<<"label3 = "<<bbox3.label<<"; prob3 = "<<bbox3.prob<<",thr = "<<fPaddyThr[bbox3.label]<<endl;

                //不满足阈值置为purevariety
                if(bbox3.prob < fPaddyThr[bbox3.label]){
                    bbox3.label = 12;
                    cout<<"Change label3 = "<<bbox3.label<<"; prob1 = "<<bbox3.prob<<endl;
                }
            }
        }
    }

    //合并识别框
    if (bbox1.prob > 0.0) {
        detect_outputs.push_back(bbox1);
        mylabelsnum[bbox1.label]++;
        if (bbox1.prob > mylabelsprob[bbox1.label]) {
            mylabelsprob[bbox1.label] = bbox1.prob;
        }
    }
    if (bbox2.prob > 0.0) {
        detect_outputs.push_back(bbox2);
        mylabelsnum[bbox2.label]++;
        if (bbox2.prob > mylabelsprob[bbox2.label]) {
            mylabelsprob[bbox2.label] = bbox2.prob;
        }
    }
    if (bbox3.prob > 0.0) {
        detect_outputs.push_back(bbox3);
        mylabelsnum[bbox3.label]++;
        if (bbox3.prob > mylabelsprob[bbox3.label]) {
            mylabelsprob[bbox3.label] = bbox3.prob;
        }
    }

    //标签逻辑判定(blackkernel,blackspot,moldy,by,zy,cy,deepgreen,brownrice,redrice,immature,contaminant,erroimg,purevarity,spiral,brokenrice,brokenredrice)
    int nTotalLabelsNum = 0;
    for(int i = 0; i< nnumlabels; i++){
        nTotalLabelsNum += mylabelsnum[i];
    }
    if(nTotalLabelsNum > 3 || mylabelsnum[11] > 1){
        nlabel = 10;  //erroimg
    }else if(mylabelsnum[0] > 2){  //三个角度都是黑稻谷才算黑稻谷
        nlabel = 0;  //blackkernel
    }else if(mylabelsnum[1] > 0 || mylabelsnum[0] > 0){
        nlabel = 1;  //blackspot
    }else if(mylabelsnum[13] > 0){  //Spiral
        nlabel = 12;
    }else if(mylabelsnum[10] > 0){  //contaminant
        nlabel = 9;
    }else if(mylabelsnum[9] > 0){  // immature
        nlabel = 8;
    }else if(mylabelsnum[2] > 0){  //MoldyPaddy
        nlabel = 2;
    }else if(mylabelsnum[6] > 0){  //deepgreen
        nlabel = 6;
    }else if(mylabelsnum[5] > 0){  //ChangYa
        nlabel = 5;
    }else if(mylabelsnum[4] > 0){  //ZhongYa
        nlabel = 4;
    }else if(mylabelsnum[3] > 0){  //BaoYa
        nlabel = 3;
    }else if(mylabelsnum[7] > 0 || mylabelsnum[8] > 0){
        nlabel = 7;  //brownrice
    }else if(mylabelsnum[12] > 0){  //purevarity
        nlabel = 11;
    }

    return nlabel;
}

/*******************************************************
 * 函数：_MyDomesticPaddyLabelPriority
 *
 * 标签索引（启用 14/15 标签时，阈值和概率数组必须包含 16 个元素）：
 *   0 blackkernel, 1 blackspot, 2 moldy, 3 by, 4 zy, 5 cy,
 *   6 deepgreen, 7 brownrice, 8 redrice, 9 immature,
 *   10 contaminant, 11 erroimg, 12 purevarity, 13 spiral,
 *   14 brokenrice, 15 brokenredrice.
 *
 * 通过 output_labels 返回全部输出标签。
 *******************************************************/
int ScreenCustom::MyfvA2::_MyDomesticPaddyLabelPriority(
        std::vector<BBox> detect_inputs,
        int ncol,
        double fPaddyThr[16],
        std::vector<BBox>& detect_outputs,
        double* mylabelsprob,
        std::vector<int>& output_labels) {
    const int kLabelCount = 16;
    const int kContaminant = 10;
    const int kErroImg = 11;
    const int kPureVarity = 12;
    const double kSameObjectIouThreshold = 0.5;

    // a、b 组整图级互斥且优先级 a > b；c、d、e 组按 cd > e 的优先级只输出一个组的标签。
    const int kGroupA = 0;  // erroimg 组
    const int kGroupB = 1;  // contaminant 组
    const int kGroupC = 2;  // brownrice/redrice/brokenrice/brokenredrice 组
    const int kGroupD = 3;  // 缺陷标签组
    const int kGroupE = 4;  // purevarity 组

    const int kGroupByLabel[kLabelCount] = {
            kGroupD, kGroupD, kGroupD, kGroupD, kGroupD, kGroupD,
            kGroupD, kGroupC, kGroupC, kGroupD, kGroupB, kGroupA,
            kGroupE, kGroupD, kGroupC, kGroupC
    };

    const int kDSubgroup1[] = {0, 1};
    const int kDSubgroup2[] = {2, 6, 9, 13};
    const int kDSubgroup3[] = {3, 4, 5};
    const int kCLabels[] = {7, 8, 14, 15};

    output_labels.clear();
    detect_outputs.clear();
    if (mylabelsprob != nullptr) {
        for (int i = 0; i < kLabelCount; ++i) {
            mylabelsprob[i] = 0.0;
        }
    }

    // 第一步：逐个检测框执行阈值判断，不满足阈值的标签转为 purevarity。
    // 随后根据框中心横坐标将检测框划分到三个角度。
    std::vector<BBox> angle_boxes[3];
    if (ncol > 0) {
        for (std::size_t i = 0; i < detect_inputs.size(); ++i) {
            BBox box = detect_inputs[i];
            if (box.cx < 0 || box.cx >= ncol || box.prob <= 0.0) {
                continue;
            }

            if (box.label < 0 || box.label >= kLabelCount) {
                box.label = kErroImg;
            } else if (fPaddyThr != nullptr &&
                       box.prob < fPaddyThr[box.label]) {
                box.label = kPureVarity;
            }

            int section = static_cast<int>(
                    (static_cast<long long>(box.cx) * 3) / ncol);
            if (section > 2) {
                section = 2;
            }
            angle_boxes[section].push_back(box);
        }
    }

    // BBox 中没有独立的物体编号，因此用同一角度内检测框的 IoU 关联物体。
    // IoU 不小于 0.5 的框（包含传递关联）视为同一个物体。
    const auto is_same_object = [kSameObjectIouThreshold](
            const BBox& lhs, const BBox& rhs) {
        if (lhs.bw <= 0 || lhs.bh <= 0 || rhs.bw <= 0 || rhs.bh <= 0) {
            return false;
        }

        const double lhs_left = lhs.cx - lhs.bw * 0.5;
        const double lhs_top = lhs.cy - lhs.bh * 0.5;
        const double lhs_right = lhs.cx + lhs.bw * 0.5;
        const double lhs_bottom = lhs.cy + lhs.bh * 0.5;
        const double rhs_left = rhs.cx - rhs.bw * 0.5;
        const double rhs_top = rhs.cy - rhs.bh * 0.5;
        const double rhs_right = rhs.cx + rhs.bw * 0.5;
        const double rhs_bottom = rhs.cy + rhs.bh * 0.5;

        const double intersection_width =
                std::min(lhs_right, rhs_right) - std::max(lhs_left, rhs_left);
        const double intersection_height =
                std::min(lhs_bottom, rhs_bottom) - std::max(lhs_top, rhs_top);
        if (intersection_width <= 0.0 || intersection_height <= 0.0) {
            return false;
        }

        const double intersection_area =
                intersection_width * intersection_height;
        const double union_area =
                static_cast<double>(lhs.bw) * lhs.bh +
                static_cast<double>(rhs.bw) * rhs.bh - intersection_area;
        return union_area > 0.0 &&
               intersection_area / union_area >= kSameObjectIouThreshold;
    };

    int object_count = 0;

    // 第二步：每个角度内先区分物体，再对每个物体独立执行组内、组间判断。
    for (int section = 0; section < 3; ++section) {
        const std::vector<BBox>& boxes = angle_boxes[section];
        std::vector<bool> assigned(boxes.size(), false);

        for (std::size_t start = 0; start < boxes.size(); ++start) {
            if (assigned[start]) {
                continue;
            }

            std::vector<std::size_t> pending;
            std::vector<BBox> object_boxes;
            pending.push_back(start);
            assigned[start] = true;

            // 广度遍历重叠框，保证传递重叠的检测框归入同一物体。
            for (std::size_t cursor = 0; cursor < pending.size(); ++cursor) {
                const std::size_t current = pending[cursor];
                object_boxes.push_back(boxes[current]);

                for (std::size_t i = 0; i < boxes.size(); ++i) {
                    if (!assigned[i] && is_same_object(boxes[current], boxes[i])) {
                        assigned[i] = true;
                        pending.push_back(i);
                    }
                }
            }

            ++object_count;

            // 以每个组内的最高得分作为该组得分，选择得分最高的组。
            int group_best_index[kGroupE + 1] = {-1, -1, -1, -1, -1};
            double group_best_score[kGroupE + 1] =
                    {-1.0, -1.0, -1.0, -1.0, -1.0};

            for (std::size_t i = 0; i < object_boxes.size(); ++i) {
                const int group = kGroupByLabel[object_boxes[i].label];
                if (object_boxes[i].prob > group_best_score[group]) {
                    group_best_score[group] = object_boxes[i].prob;
                    group_best_index[group] = static_cast<int>(i);
                }
            }

            int selected_group = kGroupA;
            for (int group = kGroupB; group <= kGroupE; ++group) {
                if (group_best_score[group] > group_best_score[selected_group]) {
                    selected_group = group;
                }
            }

            if (selected_group != kGroupD) {
                // a、b、c、e 组均只保留组内最高得分对应的完整 BBox 信息。
                if (group_best_index[selected_group] >= 0) {
                    detect_outputs.push_back(
                            object_boxes[group_best_index[selected_group]]);
                }
                continue;
            }

            // d1 内部互斥，保留得分最高的一个 BBox。
            int selected_d1 = -1;
            for (std::size_t i = 0; i < object_boxes.size(); ++i) {
                const int label = object_boxes[i].label;
                if (label != kDSubgroup1[0] && label != kDSubgroup1[1]) {
                    continue;
                }
                if (selected_d1 < 0 ||
                    object_boxes[i].prob > object_boxes[selected_d1].prob) {
                    selected_d1 = static_cast<int>(i);
                }
            }
            if (selected_d1 >= 0) {
                detect_outputs.push_back(object_boxes[selected_d1]);
            }

            // d2 内部不互斥，每个已出现标签保留得分最高的一个 BBox。
            for (std::size_t label_index = 0;
                 label_index < sizeof(kDSubgroup2) / sizeof(kDSubgroup2[0]);
                 ++label_index) {
                const int target_label = kDSubgroup2[label_index];
                int selected = -1;
                for (std::size_t i = 0; i < object_boxes.size(); ++i) {
                    if (object_boxes[i].label != target_label) {
                        continue;
                    }
                    if (selected < 0 ||
                        object_boxes[i].prob > object_boxes[selected].prob) {
                        selected = static_cast<int>(i);
                    }
                }
                if (selected >= 0) {
                    detect_outputs.push_back(object_boxes[selected]);
                }
            }

            // d3 内部互斥，保留得分最高的一个 BBox。
            int selected_d3 = -1;
            for (std::size_t i = 0; i < object_boxes.size(); ++i) {
                const int label = object_boxes[i].label;
                if (label != kDSubgroup3[0] &&
                    label != kDSubgroup3[1] &&
                    label != kDSubgroup3[2]) {
                    continue;
                }
                if (selected_d3 < 0 ||
                    object_boxes[i].prob > object_boxes[selected_d3].prob) {
                    selected_d3 = static_cast<int>(i);
                }
            }
            if (selected_d3 >= 0) {
                detect_outputs.push_back(object_boxes[selected_d3]);
            }
        }
    }

    // 汇总第二步保留下来的标签数量、标签最高得分和各组最高得分。
    int label_count[kLabelCount] = {0};
    double label_probability[kLabelCount] = {0.0};
    bool group_present[kGroupE + 1] = {false, false, false, false, false};
    double group_probability[kGroupE + 1] =
            {-1.0, -1.0, -1.0, -1.0, -1.0};

    for (std::size_t i = 0; i < detect_outputs.size(); ++i) {
        const BBox& box = detect_outputs[i];
        ++label_count[box.label];
        if (box.prob > label_probability[box.label]) {
            label_probability[box.label] = box.prob;
        }

        const int group = kGroupByLabel[box.label];
        group_present[group] = true;
        if (box.prob > group_probability[group]) {
            group_probability[group] = box.prob;
        }
    }

    if (mylabelsprob != nullptr) {
        for (int i = 0; i < kLabelCount; ++i) {
            mylabelsprob[i] = label_probability[i];
        }
    }

    // 第三步：三个角度合计必须恰好有三个物体，否则直接输出 erroimg。
    if (object_count != 3) {
        output_labels.push_back(kErroImg);
        return kErroImg;
    }

    // 跨角度合并时，a、b 组使用固定优先级 a > b。
    if (group_present[kGroupA]) {
        output_labels.push_back(kErroImg);
        return kErroImg;
    }
    if (group_present[kGroupB]) {
        output_labels.push_back(kContaminant);
        return kContaminant;
    }

    // 没有 a、b 组类别时，按 cd > e 的优先级输出一个组的标签：
    // c、d 组存在时按两组最高得分比较（得分相同取 c 组），e 组被压制；
    // 仅当 c、d 组都不存在时才输出 purevarity。
    int selected_group = -1;
    if (group_present[kGroupC] && group_present[kGroupD]) {
        if (group_probability[kGroupD] > group_probability[kGroupC]) {
            selected_group = kGroupD;
        } else {
            selected_group = kGroupC;
        }
    } else if (group_present[kGroupC]) {
        selected_group = kGroupC;
    } else if (group_present[kGroupD]) {
        selected_group = kGroupD;
    } else if (group_present[kGroupE]) {
        selected_group = kGroupE;
    }

    if (selected_group == kGroupC) {
        // c 组内部互斥，输出得分最高的一个标签。
        int selected = -1;
        for (std::size_t i = 0;
             i < sizeof(kCLabels) / sizeof(kCLabels[0]); ++i) {
            const int label = kCLabels[i];
            if (label_count[label] == 0) {
                continue;
            }
            if (selected < 0 ||
                label_probability[label] > label_probability[selected]) {
                selected = label;
            }
        }
        if (selected >= 0) {
            output_labels.push_back(selected);
        }
    } else if (selected_group == kGroupD) {
        // d1、d3 内部互斥，分别输出最高得分标签；d2 内部不互斥，
        // 输出所有已出现的标签。d1、d2、d3 之间可以同时输出。
        int selected_d1 = -1;
        for (std::size_t i = 0;
             i < sizeof(kDSubgroup1) / sizeof(kDSubgroup1[0]); ++i) {
            const int label = kDSubgroup1[i];
            if (label_count[label] == 0) {
                continue;
            }
            if (selected_d1 < 0 ||
                label_probability[label] > label_probability[selected_d1]) {
                selected_d1 = label;
            }
        }
        if (selected_d1 >= 0) {
            output_labels.push_back(selected_d1);
        }

        for (std::size_t i = 0;
             i < sizeof(kDSubgroup2) / sizeof(kDSubgroup2[0]); ++i) {
            const int label = kDSubgroup2[i];
            if (label_count[label] > 0) {
                output_labels.push_back(label);
            }
        }

        int selected_d3 = -1;
        for (std::size_t i = 0;
             i < sizeof(kDSubgroup3) / sizeof(kDSubgroup3[0]); ++i) {
            const int label = kDSubgroup3[i];
            if (label_count[label] == 0) {
                continue;
            }
            if (selected_d3 < 0 ||
                label_probability[label] > label_probability[selected_d3]) {
                selected_d3 = label;
            }
        }
        if (selected_d3 >= 0) {
            output_labels.push_back(selected_d3);
        }
    } else if (selected_group == kGroupE) {
        output_labels.push_back(kPureVarity);
    }

    if (output_labels.empty()) {
        output_labels.push_back(kErroImg);
        return kErroImg;
    }
    return output_labels[0];
}


/*******************************************************
*Function:   碾米段检测结果按角度处理
*Input:
*            detect_inputs      输入检测结果
*Output:
*            detect_outputs     输出的结果
*Modify:[ADD] BY ZSC 2025/11/25
*******************************************************/
int ScreenCustom::MyfvA2::_MyMillingLabelPriority(std::vector<BBox> detect_inputs, int ncol, std::vector<BBox>& detect_outputs, double *mylabelsprob) {
    //初始化
    BBox bbox1, bbox2, bbox3;
    bbox1.prob = 0.0;
    bbox2.prob = 0.0;
    bbox3.prob = 0.0;
    int mylabelsnum[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    //int nlabel = -1;

    //每个角度标签优先级判断
    for (int int_i = 0; int_i < detect_inputs.size(); int_i++) {
        if (detect_inputs[int_i].cx >= 0 && detect_inputs[int_i].cx < ncol / 3)    //第一角度
        {
            if (detect_inputs[int_i].prob > bbox1.prob) {
                bbox1.cx = detect_inputs[int_i].cx;
                bbox1.cy = detect_inputs[int_i].cy;
                bbox1.bw = detect_inputs[int_i].bw;
                bbox1.bh = detect_inputs[int_i].bh;
                bbox1.label = detect_inputs[int_i].label;
                bbox1.prob = detect_inputs[int_i].prob;
            }
        } else if (detect_inputs[int_i].cx >= ncol / 3 && detect_inputs[int_i].cx < 2 * ncol / 3)    //第二角度
        {
            if (detect_inputs[int_i].prob > bbox2.prob) {
                bbox2.cx = detect_inputs[int_i].cx;
                bbox2.cy = detect_inputs[int_i].cy;
                bbox2.bw = detect_inputs[int_i].bw;
                bbox2.bh = detect_inputs[int_i].bh;
                bbox2.label = detect_inputs[int_i].label;
                bbox2.prob = detect_inputs[int_i].prob;
            }
        } else if (detect_inputs[int_i].cx >= 2 * ncol / 3 && detect_inputs[int_i].cx < 3 * ncol / 3)    //第三角度
        {
            if (detect_inputs[int_i].prob > bbox3.prob) {
                bbox3.cx = detect_inputs[int_i].cx;
                bbox3.cy = detect_inputs[int_i].cy;
                bbox3.bw = detect_inputs[int_i].bw;
                bbox3.bh = detect_inputs[int_i].bh;
                bbox3.label = detect_inputs[int_i].label;
                bbox3.prob = detect_inputs[int_i].prob;
            }
        }
    }

    //合并识别框
    if (bbox1.prob > 0.0) {
        detect_outputs.push_back(bbox1);
        mylabelsnum[bbox1.label]++;
        if (bbox1.prob > mylabelsprob[bbox1.label]) {
            mylabelsprob[bbox1.label] = bbox1.prob;
        }
    }
    if (bbox2.prob > 0.0) {
        detect_outputs.push_back(bbox2);
        mylabelsnum[bbox2.label]++;
        if (bbox2.prob > mylabelsprob[bbox2.label]) {
            mylabelsprob[bbox2.label] = bbox2.prob;
        }
    }
    if (bbox3.prob > 0.0) {
        detect_outputs.push_back(bbox3);
        mylabelsnum[bbox3.label]++;
        if (bbox3.prob > mylabelsprob[bbox3.label]) {
            mylabelsprob[bbox3.label] = bbox3.prob;
        }
    }


    int max_value = mylabelsnum[0];  // 假设第一个元素是最大值
    int max_index = 0;
    // 遍历数组找出最大值和对应序号
    for (int i = 1; i < 16; i++) {
        if (mylabelsnum[i] > max_value) {
            max_value = mylabelsnum[i];
            max_index = i;
        }
    }

    //标签逻辑判定(dg = 0, fydg, sc, ssh, sqh, sl, zl, zsh, zh, zqh, zc, yc, zz, dp, suiheimi, zhenheimi)
    return max_index;
}

/*******************************************************
*Function:   红色度计算
*Input:
*            ori_img      输入检测结果
*            bwMat        输入二值图
*Output:
*            fRedNess     输出的结果
*Modify:[ADD] BY ZSC 2025/12/24
*******************************************************/
double ScreenCustom::MyfvA2::_GetRedNess(Mat src_img, Mat mask_img, int nrow, int ncol){
    double redness = 0.0;

    // 1. 输入参数校验
    if (src_img.empty() || mask_img.empty()) {
        std::cerr << "错误：输入图像为空！" << std::endl;
        return false;
    }
    if (src_img.size() != mask_img.size()) {
        std::cerr << "错误：原始图像与掩码图像尺寸不一致！" << std::endl;
        return false;
    }
    if (mask_img.type() != CV_8UC1) {
        std::cerr << "错误：掩码图像必须为单通道二值图！" << std::endl;
        return false;
    }

    // 2. 转换为Lab色彩空间
    cv::Mat lab_img;
    cv::cvtColor(src_img, lab_img, cv::COLOR_RGB2Lab);

    // 3. 拆分Lab通道（L:0, a:1, b:2）
    std::vector<cv::Mat> lab_channels;
    cv::split(lab_img, lab_channels);
    cv::Mat L_channel = lab_channels[0];
    cv::Mat a_channel = lab_channels[1];  // OpenCV中a通道范围[0,255]（对应原始[-128,127]）

    // 4. 仅计算掩码内大米区域的a通道均值
    // 掩码非零区域的像素索引
    std::vector<cv::Point> rice_pixels;
    cv::findNonZero(mask_img, rice_pixels);
    if (rice_pixels.empty()) {
        std::cerr << "错误：掩码图像中无有效大米区域（无白色像素）！" << std::endl;
        return false;
    }

    // 累加a通道值并计算均值
    double sum_a = 0.0;
    for (const auto& p : rice_pixels) {
        sum_a += static_cast<double>(a_channel.at<uchar>(p));
    }
    float avg_a_opencv = static_cast<float>(sum_a / rice_pixels.size());  // OpenCV格式a值（0~255）
    float avg_a_original = avg_a_opencv - 128.0f;  // 还原为原始Lab的a值（-128~127）

    // 5. 计算红色度（归一化到0~1）
    redness = (avg_a_original + 128.0f) / 255.0f;

    // 可选：过滤过亮/过暗区域（优化版，如需启用可取消注释）
    /*
    double sum_L = 0.0;
    for (const auto& p : rice_pixels) {
        sum_L += static_cast<double>(L_channel.at<uchar>(p));
    }
    float avg_L = static_cast<float>(sum_L / rice_pixels.size());
    // 仅保留L在[50,255]的有效区域（过滤过暗区域）
    if (avg_L >= 50.0f) {
        redness = redness * (avg_L / 255.0f);
    } else {
        redness = 0.0f;
    }
    */

    return redness;

}

/*******************************************************
*Function:   碾米段识别背线米(true:是背线米)
*Input:
*            mat_ori_img         输入RGB图像
*            mat_des_img         输入深度识别图像
*            int_row，int_col    输入图像的行列值
*            double_thr          输入背线长度阈值
*Output:
*            sAlgRetRice.mat_line_dst_img    输出的结果图像
*Modify:[ADD] BY ZSC 2025/06/06
*******************************************************/
bool ScreenCustom::MyfvA2::_MyMillingPredictRegBackLine(Mat &mat_ori_img, Mat &mat_des_img, int int_row, int int_col, structAlgRet &sAlgRet)
{
    //! 1、初始化
    bool flag = false;            //是否为背线米标签
    int int_connect_num = 0;      //连通域个数
    int int_line_dst_area = 0;    //背线识别区域面积
    double fmaxlength = 0.0;      //背线长度
    int int_gray = 0;             //背线识别区域灰度
    double fLineRBGray = 0.0;     //背线识别区域色差值
    int rbSum = 0;
    sAlgRet.mat_line_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);    //背线识别结果二值图像
    uchar *uchar_des_data;
    uchar *uchar_new_test_img = new uchar[int_row * int_col];
    unsigned int *int_label_map_tmp = new unsigned int[int_row * int_col];
    uchar *uchar_temp_img1 = new uchar[int_row * int_col];

    //! 2、拟合直线判断背线
    Mat mat_des_img1 = Mat::zeros(int_row, int_col, CV_8UC1);
    memcpy(mat_des_img1.data, mat_des_img.data, int_row * int_col);
    vector<Vec4i> lines;
    HoughLinesP(mat_des_img1, lines, 1, CV_PI / 180, 6, 3, 15);
    for (size_t i = 0; i < lines.size(); i++)
    {
        Vec4i I = lines[i];
        line(mat_des_img1, Point(I[0], I[1]), Point(I[2], I[3]), Scalar(255, 255, 255), 1);

    }

    //! 3、求连通域
    uchar *uchar_dst_line_data;
    uchar *uchar_dst_img = new uchar[int_row * int_col];
    memset(uchar_dst_img, 0, int_row * int_col);
    memcpy(uchar_dst_img, mat_des_img1.data, int_row * int_col);
    unsigned int *int_label_map = new unsigned int[int_row * int_col];
    RegionLabel(uchar_dst_img, int_label_map, int_connect_num, int_row, int_col);
    uchar *uchar_temp_img = new uchar[int_row * int_col];
    //memset(uchar_temp_img, 0, int_row * int_col);
    for (int int_n = 1; int_n <= int_connect_num; int_n++)
    {
        vector<Point> contours;
        double double_diagonal = 0.0;
        memset(uchar_temp_img, 0, int_row * int_col);
        for (int int_i = 0; int_i < int_row; int_i++)
        {
            for (int int_j = 0; int_j < int_col; int_j++)
            {
                if (int_label_map[int_i * int_col + int_j] == int_n)
                {
                    uchar_temp_img[int_i * int_col + int_j] = 255;    //单个连通域

                    Point point;
                    point.x = int_j;
                    point.y = int_i;
                    contours.push_back(point);
                }
            }
        }
        //求连通域最小外接矩形
        RotatedRect box = minAreaRect(Mat(contours));
        double double_h = box.size.height;
        double double_w = box.size.width;
        double double_rate = 0.0;
        if (double_w == 0)
        {
            double_w = 1;
        }
        if (double_h == 0)
        {
            double_h = 1;
        }

        if (double_h > 0 && double_w > 0)
        {
            if (double_h > double_w)
            {
                double_rate = 1.0 * double_h / double_w;
                double_diagonal = double_h;
            }
            else
            {
                double_rate = 1.0 * double_w / double_h;
                double_diagonal = double_w;
            }
        }

        //计算最小外接圆
        /*Point2f center;
        float radius = 0;
        minEnclosingCircle(Mat(contours), center, radius);
        float fCircleRate = contours.size() / (3.14* radius * radius);
        //cout<< "lwrate = " <<double_rate<<endl;
        //cout<< "fCirlceRate = "<< fCircleRate<<endl;
        if (double_rate < 1.6 && fCircleRate > 0.75)
        {
            double_diagonal = 0.0;    //删除背线的误识别
        }*/
        if (double_diagonal > 0.0)
        {
            flag = true;    //是背线米

            //求真实连通域的长度
            Mat test_img = Mat::zeros(int_row, int_col, CV_8UC1);
            memcpy(test_img.data, uchar_temp_img, int_row * int_col);
            Mat new_test_img = Mat::zeros(int_row, int_col, CV_8UC1);
            bitwise_and(test_img, mat_des_img, new_test_img);
            memcpy(uchar_new_test_img, new_test_img.data, int_row * int_col);

            double_diagonal = 0.0;
            int int_tmp_connect_num = 0;      //连通域个数
            RegionLabel(uchar_new_test_img, int_label_map_tmp, int_tmp_connect_num, int_row, int_col);
            for(int int_k = 1; int_k <= int_tmp_connect_num; int_k++){

                double double_diagonal_tmp = 0.0;
                vector<Point> contours_tmp;
                memset(uchar_temp_img1, 0, int_row * int_col);
                for (int int_x = 0; int_x < int_row; int_x++)
                {
                    for (int int_y = 0; int_y < int_col; int_y++)
                    {
                        if (int_label_map_tmp[int_x * int_col + int_y] == int_k)
                        {
                            uchar_temp_img1[int_x * int_col + int_y] = 255;    //单个连通域

                            Point point_tmp;
                            point_tmp.x = int_y;
                            point_tmp.y = int_x;
                            contours_tmp.push_back(point_tmp);
                        }
                    }
                }
                //求该连通域最小外接矩形
                RotatedRect box_tmp = minAreaRect(Mat(contours_tmp));
                double double_h_tmp = 0.0;
                double_h_tmp = box_tmp.size.height;
                double double_w_tmp = 0.0;
                double_w_tmp = box_tmp.size.width;
                if (double_w_tmp == 0)
                {
                    double_w_tmp = 1;
                }
                if (double_h_tmp == 0)
                {
                    double_h_tmp = 1;
                }

                if (double_h_tmp > 0 && double_w_tmp > 0)
                {
                    if (double_h_tmp > double_w_tmp)
                    {
                        double_diagonal_tmp = double_h_tmp;
                    }
                    else
                    {
                        double_diagonal_tmp = double_w_tmp;
                    }
                }

                //累加不同背线连通域的长度
                double_diagonal = double_diagonal + double_diagonal_tmp;
            }

            if (double_diagonal > fmaxlength)    //找背线的最大长度
            {
                fmaxlength = double_diagonal;
            }
            for (int int_x = 0; int_x < int_row; int_x++)
            {
                uchar_dst_line_data = sAlgRet.mat_line_dst_img.ptr<uchar>(int_x);
                for (int int_y = 0; int_y < int_col; int_y++)
                {
                    if (uchar_temp_img[int_x * int_col + int_y] == 255)
                    {
                        int_line_dst_area++;
                        uchar_dst_line_data[int_y] = 255;
                        int_gray = int_gray + mat_ori_img.at<Vec3b>(int_x, int_y)[0];

                        rbSum = mat_ori_img.at<Vec3b>(int_x, int_y)[0] + mat_ori_img.at<Vec3b>(int_x, int_y)[2];
                        double frbval = rbSum > 0 ? (100.0 * mat_ori_img.at<Vec3b>(int_x, int_y)[0] / rbSum) : 0.0;
                        fLineRBGray = fLineRBGray + frbval;
                    }
                }
            }

        }
    }

    //输出背线米识别区域面积
    if (flag)
    {
        sAlgRet.line_area = int_line_dst_area;                      //背线识别区域面积
        sAlgRet.fline_length = fmaxlength;                           //背线长度
        if(int_line_dst_area > 0){
            sAlgRet.line_gray = (int)(int_gray / int_line_dst_area);    //背线的灰度值
            //sAlgRet.fLineRBGray = 1.0 * fLineRBGray/ int_line_dst_area;    //背线的色差值
        }else{
            sAlgRet.line_gray = 0;
            //sAlgRet.fLineRBGray = 0.0;
        }
        //cout<< "linelength =  "<< fmaxlength<<endl;
        //cout<<"linrGray = "<< sAlgRetRice.nLineGray<<endl;
    }else{
        sAlgRet.line_area = 0;
        sAlgRet.fline_length = 0;
        sAlgRet.line_gray = 0;
        //sAlgRet.fLineRBGray = 0.0;
    }

    //释放内存
    delete[]uchar_temp_img;
    uchar_temp_img = NULL;
    delete[]uchar_dst_img;
    uchar_dst_img = NULL;
    delete[]int_label_map;
    int_label_map = NULL;

    delete[]uchar_new_test_img;
    uchar_new_test_img = NULL;
    delete[]int_label_map_tmp;
    int_label_map_tmp = NULL;
    delete[]uchar_temp_img1;
    uchar_temp_img1 = NULL;

    return flag;
}

/*******************************************************
*Function:   碾米段识别留胚米（true:是留胚米）
*Input:
*            mat_rgb_img         输入原RGB图像
*            mat_dst_img         输入深度识别图像
*            int_row，int_col    输入图像的行列值
*Output:
*            sAlgRet.mat_embroy_dst_img  输出留胚米二值图像
*Modify:[ADD] BY ZSC 2026/03/05
*******************************************************/
bool ScreenCustom::MyfvA2::_MyMillingPredictRegEmbroy(Mat &mat_rgb_img, Mat &mat_dst_img, int int_row, int int_col, structAlgRet &sAlgRet)
{
    //初始化
    bool flag = false;                      //是否为留胚标志
    int int_embroy_area = 0;                //当前米粒留胚识别面积
    int int_embroy_area1 = 0;               //留胚相机1的米粒面积
    int int_embroy_area2 = 0;               //留胚相机2的米粒面积
    int int_embroy_area3 = 0;               //留胚相机3的米粒面积
    sAlgRet.mat_embroy_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);    //留胚识别结果二值图
    memcpy(sAlgRet.mat_embroy_dst_img.data, mat_dst_img.data, int_row * int_col);

    uchar *uchar_tmp_data;
    float int_gray_total = 0.0;
    for (int int_i = 0; int_i < int_row; int_i++)
    {
        uchar_tmp_data = sAlgRet.mat_embroy_dst_img.ptr<uchar>(int_i);
        for (int int_j = 0; int_j < int_col; int_j++)
        {
            if (uchar_tmp_data[int_j] == 255)
            {
                int_embroy_area++;
                int int_val = 0;
                int int_val_b = 0;
                int_val = mat_rgb_img.at<Vec3b>(int_i, int_j)[0];
                int_val_b = mat_rgb_img.at<Vec3b>(int_i, int_j)[2];
                //计算每个角度留胚识别面积
                if (int_j < 128)
                {
                    int_embroy_area1++;
                }
                else
                {
                    if (int_j < 256)
                    {
                        int_embroy_area2++;
                    }
                    else
                    {
                        int_embroy_area3++;
                    }
                }
                int_gray_total += int_val_b;
            }
        }
    }

    //留皮度计算分母处理
    if (int_embroy_area1 != 0)
    {
        flag = true;
        sAlgRet.nembroy_num += 1;
    }
    if (int_embroy_area2 != 0)
    {
        flag = true;
        sAlgRet.nembroy_num += 1;
    }
    if (int_embroy_area3 != 0)
    {
        flag = true;
        sAlgRet.nembroy_num += 1;
    }

    //cout<< "embroy1 = "<< int_embroy_area1<<endl;
    //cout<< "embroy2 = "<< int_embroy_area2<<endl;
    //cout<< "embroy3 = "<< int_embroy_area3<<endl;
    //输出留胚部分的面积
    if (flag)
    {
        sAlgRet.embroy_area = max(int_embroy_area1, max(int_embroy_area2, int_embroy_area3));
        sAlgRet.embroy_gray = (int_gray_total / (int_embroy_area1 + int_embroy_area2 + int_embroy_area3));
        //cout<<"EmbroyGray = "<< sAlgRet.nEmbroyGray<<endl;
    }
    else
    {
        sAlgRet.embroy_area = 0;
        sAlgRet.embroy_gray = 0;
    }

    return flag;
}

/*******************************************************
*Function:   识别病斑米（true:是病斑米）
*Input:
*            mat_rgb_img         输入原RGB图像
*            mat_bwimg           输入的二值图像
*            mat_dst_img         输入深度识别图像
*            int_lesion_area_thr 输入病斑面积阈值
*            int_row，int_col    输入图像的行列值
*Output:
*            mat_lesion_dst_img  输出病斑米结果二值图像
*Modify:[ADD] BY ZSC 2026/03/05
*******************************************************/
bool ScreenCustom::MyfvA2::_MyMillingPredictRegLesion(Mat &mat_rgb_img, Mat &mat_dst_img, Mat mat_dst_line_img, int int_row, int int_col, structAlgRet &sAlgRet)
{
    //初始化
    bool flag = false;      //是否为病斑米标志
    int int_dst_area = 0;   //病斑米识别区域面积
    int int_gray = 0;       //病斑识别区灰度
    int int_gray1 = 0;
    int int_gray2 = 0;
    int int_gray3 = 0;
    int int_small_col = int_col / 3;
    uchar *uchar_tmp_data;
    sAlgRet.mat_lesion_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);
    memcpy(sAlgRet.mat_lesion_dst_img.data, mat_dst_img.data, int_row * int_col);
    Mat element = getStructuringElement(MORPH_RECT, Size(3, 3));

    //删除小连通域,删除小于输入参数int_area_thr面积的识别区域，默认值设为5
    uchar *uchar_pure_img = new uchar[int_row * int_col];
    memset(uchar_pure_img, 0, int_row * int_col);
    memcpy(uchar_pure_img, sAlgRet.mat_lesion_dst_img.data, int_row * int_col);
    //DeleteSmallConnect(uchar_pure_img, int_lesion_area_thr, 510, int_row, int_col, 1);

    //imwrite("recg_bb.png",sAlgRetRice.mat_lesion_dst_img);

    //求连通域，判断长宽比
    int int_connect_num = 0;
    unsigned int *int_label_map = new unsigned int[int_row * int_col];
    RegionLabel(uchar_pure_img, int_label_map, int_connect_num, int_row, int_col);
    uchar *uchar_temp_img = new uchar[int_row * int_col];
    memset(uchar_temp_img, 0, int_row * int_col);
    Mat mat_dst_erode_img = Mat::zeros(int_row, int_col, CV_8UC1);
    uchar* uchar_dst_erode_data;
    //uchar *uchar_b_data;
    if (int_connect_num > 0)
    {
        for (int int_n = 1; int_n <= int_connect_num; int_n++)
        {
            vector<Point> contours;
            double double_diagonal = 0.0;
            int int_connect_area = 0;
            memset(uchar_temp_img, 0, int_row * int_col);
            for (int int_i = 0; int_i < int_row; int_i++)
            {
                for (int int_j = 0; int_j < int_col; int_j++)
                {
                    if (int_label_map[int_i * int_col + int_j] == int_n)
                    {
                        uchar_temp_img[int_i * int_col + int_j] = 255;
                        int_connect_area++;

                        Point point;
                        point.x = int_j;
                        point.y = int_i;

                        contours.push_back(point);
                    }
                }
            }

            //计算长宽比
            RotatedRect box = minAreaRect(Mat(contours));
            double double_h = box.size.height;
            double double_w = box.size.width;
            double double_min = 0.0;
            double double_rate = 0.0;
            if (double_h == 0)
            {
                double_h = 1;
            }
            if (double_w == 0)
            {
                double_w = 1;
            }
            if (double_h > double_w)
            {
                double_rate = 1.0 * double_h / double_w;
                double_diagonal = double_h;
                double_min = double_w;
            }
            else
            {
                double_rate = 1.0 * double_w / double_h;
                double_diagonal = double_w;
                double_min = double_h;
            }
            if (double_rate > 3.8 && double_min < 4.0 && double_diagonal >= 4.0)
            {
                for (int int_i = 0; int_i < int_row; int_i++)
                {
                    uchar_tmp_data = sAlgRet.mat_lesion_dst_img.ptr<uchar>(int_i);
                    for (int int_j = 0; int_j < int_col; int_j++)
                    {
                        if (uchar_temp_img[int_i * int_col + int_j] == 255)
                        {
                            //uchar_pure_img[int_i * int_col + int_j] = 0;
                            uchar_tmp_data[int_j] = 0;
                        }
                    }
                }
            } else{
                Mat mat_tmp_img = Mat::zeros(int_row, int_col, CV_8UC1);
                memcpy(mat_tmp_img.data, uchar_temp_img, int_row * int_col);
                Mat mat_erode_img = Mat::zeros(int_row, int_col, CV_8UC1);
                if (int_connect_area > 50){
                    morphologyEx(mat_tmp_img, mat_erode_img, MORPH_ERODE, element);
                } else{
                    mat_erode_img = mat_tmp_img;
                }
                uchar* uchar_erode_data;
                for (int int_i = 0; int_i < int_row; int_i++)
                {
                    uchar_erode_data = mat_erode_img.ptr<uchar>(int_i);
                    uchar_dst_erode_data = mat_dst_erode_img.ptr<uchar>(int_i);
                    for (int int_j = 0; int_j < int_col; int_j++)
                    {
                        if (uchar_temp_img[int_i * int_col + int_j] == 255 && uchar_erode_data[int_j] == 255)
                        {
                            //uchar_pure_img[int_i * int_col + int_j] = 0;
                            uchar_dst_erode_data[int_j] = 255;
                        }
                    }
                }
            }
        }
    }
    delete[] uchar_pure_img;
    delete[] int_label_map;
    delete[] uchar_temp_img;


    //计算病斑识别区域灰度
    int int_area1 = 0;
    int int_area2 = 0;
    int int_area3 = 0;
    int int_area11= 0;
    int int_area22 = 0;
    int int_area33 = 0;
    int int_gray_r1= 0;
    int int_gray_r2 = 0;
    int int_gray_r3 = 0;

    float fgray_1 = 0.0;
    float fgray_2 = 0.0;
    float fgray_3 = 0.0;
    int int_gray11 = 0;
    int int_gray22 = 0;
    int int_gray33 = 0;

    for (int int_i = 0; int_i < int_row; int_i++)
    {
        uchar_tmp_data = sAlgRet.mat_lesion_dst_img.ptr<uchar>(int_i);
        uchar_dst_erode_data = mat_dst_erode_img.ptr<uchar>(int_i);
        for (int int_j = 0; int_j < int_col; int_j++)
        {
            int int_val = 0;
            int_val = mat_rgb_img.at<Vec3b>(int_i, int_j)[2];
            int int_val_r = 0;
            int_val_r = mat_rgb_img.at<Vec3b>(int_i, int_j)[0];
            if (uchar_tmp_data[int_j] == 255 && int_val > 145)
            {
                uchar_tmp_data[int_j] = 0;
            }
            else if (uchar_tmp_data[int_j] == 255 && int_val <= 145)
            {
                int_gray = int_gray + int_val;

                if (int_j < int_small_col)
                {
                    int_gray1 += int_val;
                    //fgray_1 += int_val;
                    //int_gray_r1 += int_val_r;
                    int_area1++;
                }
                else if (int_j < int_small_col * 2)
                {
                    int_gray2 += int_val;
                    //fgray_2 += int_val;
                    //int_gray_r2 += int_val_r;
                    int_area2++;
                }
                else if (int_j < int_small_col * 3)
                {
                    int_gray3 += int_val;
                    //fgray_3 += int_val;
                    //int_gray_r3 += int_val_r;
                    int_area3++;
                }
            }

            if (uchar_dst_erode_data[int_j] == 255 && int_val > 145){
                uchar_dst_erode_data[int_j] = 0;
            } else if (uchar_dst_erode_data[int_j] ==255 && int_val <= 145){
                if (int_j < int_small_col) {
                    int_gray11 += int_val;
                    fgray_1 += int_val;
                    int_gray_r1 += int_val_r;
                    int_area11++;
                } else if (int_j < int_small_col * 2) {
                    int_gray22 += int_val;
                    fgray_2 += int_val;
                    int_gray_r2 += int_val_r;
                    int_area22++;
                } else if (int_j < int_small_col * 3) {
                    int_gray33 += int_val;
                    fgray_3 += int_val;
                    int_gray_r3 += int_val_r;
                    int_area33++;
                }
            }
        }
    }

    int narea = int_area1 + int_area2 + int_area3;
    int ngray = (int)(int_gray / narea);
    if (int_area1 > 0){
        if (int_area11 > 0){
            int_gray1 = (int)(int_gray11 / int_area11);
        }
        else{
            int_gray1 = (int)(int_gray1 / int_area1);
        }
    }
    else{
        int_gray1 = 256;
    }
    if (int_area2 > 0){
        if (int_area22 > 0){
            int_gray2 = (int)(int_gray22 / int_area22);
        }
        else{
            int_gray2 = (int)(int_gray2 / int_area2);
        }
    }
    else{
        int_gray2 = 256;
    }
    if (int_area3 > 0){
        if (int_area33 > 0){
            int_gray3 = (int)(int_gray33 / int_area33);
        }
        else{
            int_gray3 = (int)(int_gray3 / int_area3);
        }
    }
    else{
        int_gray3 = 256;
    }

    int_dst_area = int_area1 + int_area2 + int_area3;
    //cout<<"area = "<<int_dst_area<<"gray = "<<ngray<<endl;

    if (int_dst_area > 0)
    {
        sAlgRet.lesion_gray = ngray;               //识别的病斑灰度值
        sAlgRet.lesion_area = max(int_area1, max(int_area2, int_area3));    //识别的病斑最大面积
        flag = true;    //是病斑米
        //cout<<"lesionarea = "<< sAlgRetRice.nLesionArea<<endl;
        //cout<<"lesionFray = "<< sAlgRetRice.nLesionGray <<endl;
    }else{
        sAlgRet.lesion_gray = 0;
        sAlgRet.lesion_area = 0;
    }

    return flag;
}

/*******************************************************
*Function:   识别白米(true:是白米)
*Input:
*            mat_ori_img         输入RGB图像
*            mat_bw_img          输入物料二值图
*            mat_dst_img         输入深度识别图像
*            int_row，int_col    输入图像的行列值
*            int_best_angle      输入最佳角度位置标签
*Output:
*            mat_white_dst_img     输出的结果图像
*Modify:[ADD] BY ZSC 2026/03/05
*******************************************************/
bool ScreenCustom::MyfvA2::_MyMillingPredictRegWhite(Mat &mat_ori_img, Mat &mat_bw_img, Mat &mat_dst_img, int int_row, int int_col, int int_best_angle, structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet)
{
    //初始化
    bool flag = false;        //判定是否为整白米标签
    int int_dst_area = 0;     //白米识别区域面积
    int int_bw_area = 0;      //白米识别角度物料面积
    int int_gray = 0;
    double double_rate = 0.0;

    //! 1.选取识别角度
    int int_col1 = 0;
    int int_col2 = 0;
    int int_notch_x = 0;
    int int_notch_y = 0;
    int int_notch_area = 0;
    if (int_best_angle == 1)
    {
        int_col1 = 0;
        int_col2 = 128;
        int_bw_area = sum(sAlgRetRice.bImg1)[0] / 255;
    }
    else
    {
        if (int_best_angle == 2)
        {
            int_col1 = 128;
            int_col2 = 256;
            int_bw_area = sum(sAlgRetRice.bImg2)[0] / 255;
        }
        else
        {
            int_col1 = 256;
            int_col2 = int_col;
            int_bw_area = sum(sAlgRetRice.bImg3)[0] / 255;
        }
    }
    Mat element = getStructuringElement(MORPH_RECT, Size(3, 3));
    vector<Point> contours1;
    //! 2.过纯度
    //Mat mat_pure_img = Mat::zeros(int_row, int_col, CV_8UC1);
    //RegPure(mat_dst_img, mat_bw_img, mat_pure_img, 4, 4, 6, int_row, int_col);
    Mat mat_pure_img = mat_dst_img;
    //imwrite("white1.png", mat_dst_img);

    //! 3保留留胚区域误识别
    //1.计算面积比
    int_dst_area = sum(mat_pure_img)[0] / 255;
    if (int_bw_area > 0)
    {
        double_rate = 1.0 * int_dst_area / int_bw_area;
    }
    //cout<<"ori_double_rate = "<<double_rate<<endl;
    //2.小区域则对胚头缺口区域保留
    uchar *uchar_tmp_data;
    uchar *uchar_embroy_data;
    if (double_rate < 0.45 && double_rate > 0.0){
        if (int_best_angle == 1) {
            FindMaxNotch(sAlgRetRice.bImg1, sAlgRetRice.box1, int_row, 128, int_notch_x, int_notch_y, int_notch_area);
        }
        else if (int_best_angle == 2) {
            FindMaxNotch(sAlgRetRice.bImg2, sAlgRetRice.box2, int_row, 128, int_notch_x, int_notch_y, int_notch_area);
        }
        else {
            FindMaxNotch(sAlgRetRice.bImg3, sAlgRetRice.box3, int_row, 128, int_notch_x, int_notch_y, int_notch_area);
        }
        //cout<<"int_notch_x = "<<int_notch_x<<endl;
        //cout<<"int_notch_y = "<<int_notch_y<<endl;
        for (int int_i = 0; int_i < int_row; int_i++)
        {
            uchar_tmp_data = mat_pure_img.ptr<uchar>(int_i);
            uchar_embroy_data = sAlgRet.mat_embroy_dst_img.ptr<uchar>(int_i);
            for (int int_j = 0; int_j < int_col; int_j++)
            {
                if (uchar_tmp_data[int_j] == 255 && ((int_i >= int_notch_x && int_i < int_notch_y) || uchar_embroy_data[int_j] == 255))
                {
                    uchar_tmp_data[int_j] = 0;
                    int_dst_area = int_dst_area - 1;
                }
            }
        }

    }
    //cout<<"int_dst_area = "<<int_dst_area<<endl;

    //腐蚀膨胀
    Mat mat_tmp_img = Mat::zeros(int_row, int_col, CV_8UC1);
    Mat bImg = Mat::zeros(int_row, int_col, CV_8UC1);
    //morphologyEx(mat_bw_img, bImg, MORPH_ERODE, element);
    bImg = mat_bw_img;
    //morphologyEx(mat_tmp_img, mat_tmp_img, MORPH_DILATE, element);

    //! 4.病斑区域不计算白
    cv::Mat result_simple = sAlgRet.mat_lesion_dst_img.clone();
    morphologyEx(result_simple, result_simple, MORPH_DILATE, element);
    printf("result_simple size:%dx%d\n",result_simple.cols, result_simple.rows);
    printf("mat_pure_img size:%dx%d\n",mat_pure_img.cols, mat_pure_img.rows);
    cv::Mat condition = (result_simple == 255) & (mat_pure_img == 255); // 创建布尔掩码
    mat_pure_img.setTo(0, condition); // 将满足条件的位置置为0
    int_dst_area = sum(mat_pure_img)[0] / 255;

    //! 5.识别区域形状判断
    double double_min = 0.0;
    double double_hw = 0.0;
    int int_gray_area = 0;
    uchar *uchar_bw_data;
    //uchar *uchar_matbw_data;
    if (int_dst_area > 0){
        //1.保留最大连通域
        uchar *uchar_pure_img = new uchar[int_row * int_col];
        memset(uchar_pure_img, 0, int_row * int_col);
        uchar *uchar_pure_img1 = new uchar[int_row * int_col];
        memset(uchar_pure_img1, 0, int_row * int_col);
        memcpy(uchar_pure_img, mat_pure_img.data, int_row * int_col);
        RetainMaxConnect(uchar_pure_img, uchar_pure_img1, int_row, int_col);
        memcpy(mat_tmp_img.data, uchar_pure_img1, int_row *int_col);
        delete[]uchar_pure_img;
        delete[]uchar_pure_img1;
        //imwrite("white2.png", mat_tmp_img);

        //2.计算灰度长宽比
        for (int int_i = 0; int_i < int_row; int_i++)
        {
            //uchar_matbw_data = mat_bw_img.ptr<uchar>(int_i);
            uchar_bw_data = bImg.ptr<uchar>(int_i);
            uchar_tmp_data = mat_tmp_img.ptr<uchar>(int_i);
            for (int int_j = int_col1; int_j < int_col2; int_j++)
            {
                if (uchar_bw_data[int_j] == 255 && uchar_tmp_data[int_j] == 255)
                {
                    Point point1;
                    point1.x = int_j;
                    point1.y = int_i;
                    contours1.push_back(point1);

                    int_gray_area++;
                    int_gray = int_gray + mat_ori_img.at<Vec3b>(int_i, int_j)[0];
                }
            }
        }

        double double_h =  0.0;
        double double_w = 0.0;
        if(contours1.size() > 0) {
            RotatedRect tmp_box2 = minAreaRect(Mat(contours1));
            double_h = tmp_box2.size.height;
            double_w = tmp_box2.size.width;
        }
        double double_diagonal = 0.0;
        if (double_h == 0)
        {
            double_h = 1;
        }
        if (double_w == 0)
        {
            double_w = 1;
        }
        if (double_h > double_w)
        {
            double_hw = 1.0 * double_h / double_w;
            double_diagonal = double_h;
            double_min = double_w;
        }
        else
        {
            double_hw = 1.0 * double_w / double_h;
            double_diagonal = double_w;
            double_min = double_h;
        }
    }
    //cout<<"double_hw =  "<< double_hw<<endl;
    //cout<<"double_min =  "<< double_min<<endl;
    //3.对于细长窄的误识别进行保留
    if (double_hw >= 3.5 && double_min < 6.5){
        memset(mat_tmp_img.data, 0, int_row * int_col);
        int_dst_area = 0;
    }

    //! 6.结果数据处理
    //1.判断第三角度是否为其它角度复制而来
    bool bThirdLabel = false;
    if (mat_ori_img.at<Vec3b>(1, 1)[0] == 255 && mat_ori_img.at<Vec3b>(1, 1)[1] == 255 && mat_ori_img.at<Vec3b>(1, 1)[2] == 255)
    {
        bThirdLabel = true;
    }

    //2.判定是否为白米
    int_dst_area = sum(mat_tmp_img)[0] / 255;
    if (int_dst_area > 0 && !bThirdLabel) //&& fAveGray < 185.0)
    {
        flag = true;              //是白米
        memcpy(sAlgRet.mat_white_dst_img.data, mat_tmp_img.data, int_row * int_col);
        double_rate = 1.0 * int_dst_area / int_bw_area;

        int int_area = int_dst_area;
        if (double_rate > 0.95 )
        {
            int_area = sAlgRetRice.nEveryRiceBestArea;
        }
        sAlgRet.white_area = int_area;                      //白米的识别区域面积
        sAlgRet.fwhite_rate = double_rate;                       //白区域面积占比 */
        sAlgRet.white_gray = (int)(int_gray / int_gray_area);    //白的颜色深浅

        //test
        /*if (double_rate > 0.005){
        cout<<"whitegray = "<< sAlgRetRice.nWhiteGray<<endl;
        //cout<<"whitdstearea = "<< int_dst_area<<endl;
        cout<<"whitearea = "<< int_area<<endl;
        cout<<"w_rate = "<< double_rate<<endl;}
        imwrite("dst_white.png", mat_tmp_img);*/
    }
    else{
        sAlgRet.white_area = 0;
    }

    return flag;
}

/*******************************************************
*Function:   识别深黄米(true:是深黄米)
*Input:
*            mat_ori_img         输入的G分量图像
*            mat_bwimg           输入的二值图像
*            int_row，int_col    输入图像的行列值
*            double_thr          输入的色选阈值
*Output:
*            mat_yellow_dst_img     输出的结果图像
*Modify:[ADD] BY ZSC 2026/03/05
*******************************************************/
bool ScreenCustom::MyfvA2::_MyMillingPredictRegYellow(Mat &mat_ori_img, Mat &mat_bwimg, int int_row, int int_col, double double_thr, double double_thr2, structAlgRet &sAlgRet, Mat &mat_rb_dst_img2, float &fLYellowRate)
{
    //初始化
    bool flag = false;           //是否为深黄米标签
    int int_bw_area = 0;         //二值图像面积
    int int_dst_area = 0;        //深黄识别区域面积
    double double_rate = 0.0;    //深黄识别区域面积占比
    double fYellowRate = 0.0;    //深黄识别区域色差值
    fLYellowRate = 0.0;    //深黄识别区域色差值
    sAlgRet.mat_yellow_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);    //深黄米二值结果图像

    //分离三通道
    vector <Mat> vec_channels;
    Mat mat_rimg, mat_gimg, mat_bimg;
    split(mat_ori_img, vec_channels);
    mat_bimg = vec_channels[2];
    mat_gimg = vec_channels[1];
    mat_rimg = vec_channels[0];

    //红蓝色差
    Mat mat_rb_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);    //色差结果图像
    mat_rb_dst_img2 = Mat::zeros(int_row, int_col, CV_8UC1);    //色差结果图像
    //RBColorSel(mat_rimg, mat_bimg, mat_bwimg, mat_rb_dst_img, int_row, int_col, double_thr, fYellowRate);
    //imwrite("rb.png", mat_bwimg);
    RBColorSelNew(mat_rimg, mat_bimg, mat_bwimg, mat_rb_dst_img, mat_rb_dst_img2, int_row, int_col, double_thr, double_thr2, fYellowRate, fLYellowRate);
    //imwrite("h.png", mat_rb_dst_img);
    //imwrite("h2.png", mat_rb_dst_img2);

    //过纯度
    Mat mat_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);
    RegPure(mat_rb_dst_img, mat_bwimg, mat_dst_img, 4, 4, 8, int_row, int_col);

    //删除小连通域
    //uchar *uchar_dst_img = new uchar[int_row * int_col];
    //memset(uchar_dst_img, 0, int_row * int_col);
    //memcpy(uchar_dst_img, mat_des_img.data, int_row * int_col);
    ////DeleteSmallConnect(uchar_dst_img, 150, 510, int_row, int_col, 1);
    //Mat mat_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);
    //memcpy(mat_dst_img.data, uchar_dst_img, int_row * int_col);
    //delete[]uchar_dst_img;

    //计算面积占比
    int_dst_area = sum(mat_dst_img)[0] / 255;
    int_bw_area = sum(mat_bwimg)[0] / 255;
    if (int_bw_area > 0)
    {
        double_rate = 100.0 * int_dst_area / int_bw_area;
    }
    //判定是否满足深黄阈值
    if (double_rate > 30.0)
    {
        flag = true;
        sAlgRet.fYellowDegree = fYellowRate;
        memcpy(sAlgRet.mat_yellow_dst_img.data, mat_dst_img.data, int_row * int_col);

    }

    return flag;
}

/*******************************************************
*Function:   识别浅黄米(true:是浅黄米)
*Input:
*            mat_ori_img         输入的G分量图像
*            mat_bwimg           输入的二值图像
*            int_row，int_col    输入图像的行列值
*            double_thr          输入的色选阈值
*Output:
*            mat_ligthyellow_dst_img      输出的结果图像
*Modify:[ADD] BY ZSC 2026/03/05
*******************************************************/
bool ScreenCustom::MyfvA2::_MyMillingPredictRegLightYellow(Mat &mat_ori_img, Mat &mat_bw_img, Mat &mat_rb_dst_img, int int_row, int int_col, float fYellowRate, structAlgRet &sAlgRet)
{
    //初始化
    bool flag = false;        //是否为浅黄米标签
    int int_bw_area = 0;      //二值图像面积
    int int_dst_area = 0;     //浅黄识别区域面积
    double double_rate = 0.0; //浅黄识别区域面积占比
    //double fYellowRate = 0.0;    //深黄识别区域色差值
    sAlgRet.mat_ligthyellow_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);    //浅黄识别结果二值图

    //分离三通道
    vector <Mat> vec_channels;
    Mat mat_rimg, mat_gimg, mat_bimg;
    split(mat_ori_img, vec_channels);
    mat_bimg = vec_channels[2];
    mat_gimg = vec_channels[1];
    mat_rimg = vec_channels[0];

    //腐蚀
    Mat mat_bwimg = Mat::zeros(int_row, int_col, CV_8UC1);
    Mat mat_element = getStructuringElement(MORPH_RECT, Size(3, 3));
    morphologyEx(mat_bw_img, mat_bwimg, MORPH_ERODE, mat_element);

    //识别浅黄
    //Mat mat_rb_dst_img = Mat::zeros(int_row, int_col, CV_8UC1);
    //RBColorSel(mat_rimg, mat_bimg, mat_bwimg, mat_rb_dst_img, int_row, int_col, double_thr, fYellowRate);

    //过纯度
    Mat mat_des_img = Mat::zeros(int_row, int_col, CV_8UC1);
    RegPure(mat_rb_dst_img, mat_bwimg, mat_des_img, 4, 8, 8, int_row, int_col);

    //判断面积比
    int_bw_area = sum(mat_bwimg)[0] / 255;
    int_dst_area = sum(mat_des_img)[0] / 255;
    if (int_bw_area > 0)
    {
        double_rate = 100.0 * int_dst_area / int_bw_area;
    }

    //判断是否满足阈值要求
    if (double_rate >= 25.0)
    {
        flag = true;
        sAlgRet.fYellowDegree = fYellowRate;
        memcpy(sAlgRet.mat_ligthyellow_dst_img.data, mat_des_img.data, int_row * int_col);
    }

    return flag;
}

// 使用 OpenCV 内置函数保留最大连通域（替代你的 RetainMaxConnect）
Mat ScreenCustom::MyfvA2::RetainMaxConnectOpenCV(const Mat& src) {
    Mat dst = Mat::zeros(src.size(), src.type());

    // 检查输入是否为空
    if (src.empty() || src.rows == 0 || src.cols == 0) {
        return dst;
    }

    // 确保输入是8UC1类型
    CV_Assert(src.type() == CV_8UC1);

    int rows = src.rows;
    int cols = src.cols;

    // 使用标记数组进行连通域标记
    vector<vector<int>> labelMap(rows, vector<int>(cols, 0));
    int connectNum = 0;

    // 方向数组（8连通）
    int dx[] = {-1, -1, -1, 0, 0, 1, 1, 1};
    int dy[] = {-1, 0, 1, -1, 1, -1, 0, 1};

    // 遍历图像进行连通域标记
    for (int i = 0; i < rows; i++) {
        const uchar* src_row = src.ptr<uchar>(i);
        for (int j = 0; j < cols; j++) {
            if (src_row[j] == 255 && labelMap[i][j] == 0) {
                connectNum++;

                // BFS区域生长
                vector<pair<int, int>> queue;
                queue.push_back({i, j});
                labelMap[i][j] = connectNum;

                int head = 0;
                while (head < queue.size()) {
                    pair<int, int> curr = queue[head++];
                    int cx = curr.first;
                    int cy = curr.second;

                    // 检查8邻域
                    for (int k = 0; k < 8; k++) {
                        int nx = cx + dx[k];
                        int ny = cy + dy[k];

                        if (nx >= 0 && nx < rows && ny >= 0 && ny < cols) {
                            const uchar* neighbor_row = src.ptr<uchar>(nx);
                            if (neighbor_row[ny] == 255 && labelMap[nx][ny] == 0) {
                                labelMap[nx][ny] = connectNum;
                                queue.push_back({nx, ny});
                            }
                        }
                    }
                }
            }
        }
    }

    if (connectNum == 0) {
        return dst;
    }

    // 统计每个连通域的像素数量
    vector<int> connectArea(connectNum + 1, 0);
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            if (labelMap[i][j] > 0) {
                connectArea[labelMap[i][j]]++;
            }
        }
    }

    // 找到面积最大的连通域
    int largestLabel = 0;
    int maxArea = 0;
    for (int k = 1; k <= connectNum; k++) {
        if (connectArea[k] > maxArea) {
            maxArea = connectArea[k];
            largestLabel = k;
        }
    }

    // 只保留最大连通域的原始像素（不改变原始形状）
    if (largestLabel > 0 && maxArea > 0) {
        for (int i = 0; i < rows; i++) {
            uchar* dst_row = dst.ptr<uchar>(i);
            const uchar* src_row = src.ptr<uchar>(i);
            for (int j = 0; j < cols; j++) {
                if (labelMap[i][j] == largestLabel) {
                    dst_row[j] = src_row[j];  // 直接复制原始像素值
                }
            }
        }
    }

    return dst;
}

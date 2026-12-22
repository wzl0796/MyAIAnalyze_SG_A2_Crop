#include "../AI.h"

#include <queue>

#include "../inf/mFVKB_bottle.h"

using namespace cv;

//enum RiceClassify { BRORICE = 0, HOLERICE, PADDYRICE, ERRORICE, IMPURITY, IMCOMPLETERICE };
//enum BrownRiceClassify { dg = 0, fydg, sc, ssh, sqh, sl, zl, zsh, zh, zqh, zc, yc, zz, dp, baoya, wcsdg };
enum RiceClassify {BRORICE = 0, WHOLERICE, PADDYRICE, ERRORICE, IMPURITY, IMCOMPLETERICE, PADDYREEO, IMPURITYERRO, REDRICE, BROREDRICE, DEFORMED, BROKENBROWNRICE, WHOLEBROWNRICE, WHITEPLASTIC, TRANSPLASTIC};
enum QYSRiceClassify {SUIMI = 0, ZHENMI, DAOGU, ERRO, ZAZHI, MIJIANPOSUI, BRANNYRICE};
enum BrownRiceClassify{dg = 0, fydg, sc, sh, sl, zl, zh, zc, yc, zz, dp, wcsdg, suiheimi, zhenheimi, suibaimi, zhenbaimi};
enum RollingRiceClassify{TBCM = 0, ZL, ZH, SCM, DG, FYDG, ZZ, DP, YC};
enum PaddyClassify{Black_Kernel = 0, BlackSpot, Contaminant, DeepGreenPaddy, ErroImg, FailedKernel, Immature, LightGreenPaddy, PureVarity, Spiral, BrownRice, MutantContant};
enum DomesticPaddyClassify{Black_Paddy = 0, BlackSpot_Paddy, Moldy_Paddy, BaoYa, ZhongYa, ChangYa, DeepGreen_Paddy, Brown_Rice, RedBrown_Rice, Immature_Padd, Contaminant_Label, Erro_Img, PureVarity_Paddy, Spiral_Paddy, BrokenBrown_Rice, BrokenRedBrown_Rice};


namespace ScreenCustom {
    namespace MyfvA2 {

        /*******************************************************
        *Function:   分类结果处理
        *Input:
        *            vecPaddyBoxes       分类结果
        *Output:
        *            intLabel            输出标签序号（label对应文件读取）
        *Modify:[ADD] BY 02622(zsc) 2026/09/11
        *******************************************************/
        int getGenericClsResult(std::vector<BBox> &vecBoxes);

        /*******************************************************
        *Function:   A2分析仪稻谷分类结果处理
        *Input:
        *            vecBoxes            稻谷分类结果
        *Output:
        *            sAlgRet             输出参数
        *Modify:[ADD] BY 02622(zsc) 2025/11/04
        *******************************************************/
        void getPaddyClsResult(const cv::Mat& paddyImage, std::vector<BBox> &vecBoxes, std::vector<BBox> detect_outputs, structAlgRetRice sAlgRetRice, struArithBrown sAlgRice, structAlgRet &sAlgRet);
        void getDomesticPaddyClsResult(const cv::Mat& paddyImage, std::vector<BBox> detect_outputs, structAlgRetRice sAlgRetRice, struArithBrown sAlgRice, structAlgRet &sAlgRet);
        //void getDomesticPaddyClsResult(std::vector<BBox> &vecBoxes std::vector<BBox> detect_outputs, struArithBrown sAlgRice, structAlgRet &sAlgRet);


        /*******************************************************
        *Function:   A2分析仪稻谷品种分类结果处理
        *Input:
        *            vecBoxes            稻谷品种分类结果
        *            sAlgRetRice         输入参数
        *Output:
        *            sAlgRet             输出参数
        *Modify:[ADD] BY 02622(zsc) 2025/11/04
        *******************************************************/
        void getPaddyVarityResult(std::vector<BBox> &vecBoxes, structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet);

        /*******************************************************
        *Function:   A2分析仪砻谷段糙米稻谷分类结果处理
        *Input:
        *            ori_img             输入RGB图像
        *            vecBoxes            糙米分类结果
        *            vecPaddyBoxes       稻谷品种分类结果
        *            sAlgRetRice         输入参数
        *Output:
        *            sAlgRet             输出参数
        *Modify:[ADD] BY 02622(zsc) 2025/07/16
        *******************************************************/
        int getBrownRiceClsResult(cv::Mat& ori_img, std::vector<BBox> &vecBoxes,
                                  double fWhiteThr, double fWhiteRate, double fYellowThr, double yellowRate, int nBwsThr, bool bool_paddy,
                                  structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet);

        /*******************************************************
        *Function:   A2分析仪砻谷段糙米稻谷分类结果处理
        *Input:
        *            ori_img             输入RGB图像
        *            vecBoxes            糙米分类结果
        *            vecPaddyBoxes       稻谷品种分类结果
        *            sAlgRetRice         输入参数
        *Output:
        *            sAlgRet             输出参数
        *Modify:[ADD] BY 02622(zsc) 2025/07/16
        *******************************************************/
        int getRollongRiceResult(cv::Mat& ori_img, std::vector<BBox> &vecBoxes, cv::Mat& segOutMat, struArithRice &sAlgRice,
                                 structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet);

        /*******************************************************
        *Function:   A2分析仪化验室分类结果处理
        *Input:
        *            vecBoxes            分类结果
        *            sAlgRice            输入参数
        *Output:
        *            sAlgRetRice         输出类别
        *Modify:[ADD] BY 02622(zsc) 2024/01/09
        *******************************************************/
        void getClsResult(std::vector<BBox> &vecBoxes, struArithRice &sAlgRice, structAlgRetRice &sAlgRetRice);

        /*******************************************************
        *Function:   A2分析仪化验室分割结果处理
        *Input:
        *            inputMat            输入的rgb图
        *            inputInfraMat       输入850图
        *            segOutMat           输入语义分割结果图
        *            detect_outputs      输入蒸谷米检测结果
        *            vecMasks，vecBoxes  输入实例分割白的结果
        *            sAlgRice            输入参数
        *Output:
        *            sAlgRetRice
        *Modify:[ADD] BY 02622(zsc) 2026/07/21
        *******************************************************/
        void getSegResultMat(cv::Mat& inputMat, cv::Mat& inputInfraMat, cv::Mat& segOutMat, std::vector<BBox> detect_outputs,
                             const std::vector<cv::Mat>& vecMasks, const std::vector<BBox>& vecBoxes, struArithRice &sAlgRice, 
                             structAlgRetRice &sAlgRetRice);

        /*******************************************************
        Function:   A2分析仪化验室亨特白度计算
        *Input:
        *            inputMat            输入的rgb图
        *            sAlgRice            输入参数
        *            angle               输入计算角度
        *Output:
        *            fHTGray             白度
        *Modify:[ADD] BY 02622(zsc) 2025/06/17
        *******************************************************/
        float getHTGray(cv::Mat inputMat, structAlgRetRice sAlgRetRice, int angle);
        float getHTGrayFast(cv::Mat inputMat, structAlgRetRice &sAlgRetRice, double &fNGray, int angle);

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
        void _MySegmentProcess(Mat rgb_img, Mat &ori_img, Mat bw_img, int int_row, int int_col, int int_best_angle, structAlgRetRice &sAlgRetRice, Mat &mat_embroy_img, Mat &mat_lesion_img, Mat &mat_line_img, Mat &mat_out_line_img, Mat &mat_white_img, int nLesionThr1);

        /*******************************************************
        *Function:   识别背线米(true:是背线米)
        *Input:
        *            mat_ori_img         输入RGB图像
        *            mat_bw_img          输入物料二值图
        *            mat_des_img         输入深度识别图像
        *            int_row，int_col    输入图像的行列值
        *Output:
        *            sAlgRet.mat_line_dst_img    输出的结果图像
        *Modify:[ADD] BY ZSC 2022/10/28
        *******************************************************/
        bool _MyPredictRegBackLine(Mat &mat_ori_img, Mat &mat_des_img, Mat &mat_out_line_img, int int_row, int int_col, double fRedLineThr, structAlgRetRice &sAlgRet);

        /*******************************************************
        *Function:   识别留胚米（true:是留胚米）
        *Input:
        *            mat_rgb_img         输入原RGB图像
        *            mat_bwimg           输入的二值图像
        *            mat_dst_img         输入深度识别图像
        *            int_row，int_col    输入图像的行列值
        *            nEmbroyAreaThr      输入分级参数
        *Output:
        *            sAlgRet.mat_embroy_dst_img  输出留胚米二值图像
        *Modify:[ADD] BY ZSC 2022/10/28
        *******************************************************/
        bool _MyPredictRegEmbroy(Mat &mat_rgb_img, Mat &mat_dst_img, int int_row, int int_col, structAlgRetRice &sAlgRet);

        /*******************************************************
        *Function:   识别病斑米（true:是病斑米）
        *Input:
        *            mat_rgb_img         输入原RGB图像
        *            mat_bwimg           输入的二值图像
        *            mat_dst_img         输入深度识别图像
        *            int_row，int_col    输入图像的行列值
        *Output:
        *            mat_lesion_dst_img  输出病斑米结果二值图像
        *Modify:[ADD] BY ZSC 2022/10/28
        *******************************************************/
        bool _MyPredictRegLesion(Mat &mat_rgb_img, Mat &mat_dst_img, Mat mat_dst_line_img, int int_row, int int_col, structAlgRetRice &sAlgRet);

        /*******************************************************
        *Function:   识别白米(true:是白米)
        *Input:
        *            mat_ori_img         输入RGB图像
        *            mat_bw_img          输入物料二值图
        *            mat_dst_img         输入深度识别图像
        *            int_row，int_col    输入图像的行列值
        *            double_best_angel   输入识别角度与最佳角度面积比例
        *            int_best_angle      输入最佳角度位置标签
        *Output:
        *            mat_wholewhite_dst_img     输出的结果图像
        *Modify:[ADD] BY ZSC 2022/10/31
        *******************************************************/
        bool _MyPredictRegWhite(Mat &mat_ori_img, Mat &mat_bw_img, Mat &mat_dst_img, int int_row, int int_col, int int_best_angle, structAlgRetRice &sAlgRet);

        /*******************************************************
        *Function:   识别边白米(true:是白米)
        *Input:
        *            mat_ori_img         输入RGB图像
        *            mat_bw_img          输入物料二值图
        *            mat_dst_img         输入深度识别图像
        *            vecMasks,vecBoxes   输入实例分割的结果
        *            int_row，int_col    输入图像的行列值
        *            int_best_angle      输入最佳角度位置标签
        *Output:
        *            mat_wholewhite_dst_img     输出的结果图像
        *Modify:[ADD] BY ZSC 2026/07/21
        *******************************************************/
        Mat _MyPredictRegBellyWhite(Mat &mat_ori_img, Mat &mat_bw_img, Mat &mat_dst_img, const std::vector<cv::Mat>& vecMasks,
                                    const std::vector<BBox>& vecBoxes, int int_row, int int_col, int int_best_angle);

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
        bool _MyPredictRegYellow(Mat &mat_ori_img, Mat &mat_bwimg, int int_row, int int_col, double double_thr, double double_thr2, structAlgRetRice &sAlgRet, Mat &mat_rb_dst_img2, float &fLYellowRate);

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
        bool _MyPredictRegLightYellow(Mat &mat_ori_img, Mat &mat_bw_img, Mat &mat_rb_dst_img2, int int_row, int int_col, float fLYellowRate, structAlgRetRice &sAlgRet);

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
        void RegionLabel(const uchar *imgData, unsigned int *labelMap, int &connectNum, int nImgRow, int nImgCol);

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
        void FindMaxNotch(Mat bImg, RotatedRect box, int int_row, int int_col, int &int_notch_x, int &int_notch_y, int &int_max_area);

        /*******************************************************
        *Function:   孔洞填充
        *Input:      mat_ori_img         输入的二值图像
        *Output:     mat_ori_img         输出的二值图像
        *Modify:[ADD] BY ZSC 2019/08/31
        *******************************************************/
        void imfillholes(Mat &oriImg);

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
        void RetainMaxConnect2(uchar *uchar_ori_img, Mat &mat_dst_img, int &int_area, int int_row, int int_col);

        /*******************************************************
        *Function:   保留最大连通域
        *Input:
        *            uchar_ori_img        输入的二值图像(0, 255两个值)
        *            int_row,int_col      输入图像的行列
        *Output:
        *            uchar_dst_img        删除连通域后的图像
        *Modify:[ADD] BY ZSC 2020/04/14
        *******************************************************/
        void RetainMaxConnect(uchar *uchar_ori_img, uchar *uchar_dst_img, int int_imgrow, int int_imgcol);

        //红蓝色差
        void RBColorSel(Mat &RImg, Mat &BImg, Mat &bImg, Mat &dstImg, int nrow, int ncol, double fThr, double &fYellowRate);

        //红蓝色差
        void RBColorSelNew(Mat &RImg, Mat &BImg, Mat &bImg, Mat &dstImg, Mat &dstImg2, int nrow, int ncol, double fThr, double fThr2, double &fYellowRate, float &fLYellowRate);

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
        void RegPure(Mat &mat_ori_img, Mat &mat_bwimg, Mat &mat_dst_img, int int_h, int int_w, int int_thr, int int_row, int int_col);

        //计算像素差值calGrad
        void CalGradientMap(Mat &rgb_img, Mat &bw_img, Mat &dst_img, int int_row, int int_col, int nChr, int int_thr, int int_step);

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
        double _MyDarkImgReg(Mat ori_img, Mat mat_bw_img, int int_row, int int_col, structAlgRetRice &sAlgRetRice);

        /*******************************************************
        *Function:   检测结果按角度处理
        *Input:
        *            detect_inputs      输入检测结果
        *Output:
        *            detect_outputs     输出的结果
        *Modify:[ADD] BY ZSC 2025/04/15
        *******************************************************/
        int _MyZGMLabelPriority(std::vector<BBox> detect_inputs, int ncol, std::vector<BBox>& detect_outputs, bool *outputlabels, double *mylabelsprob);

        //获取不完善特征
        double _GetLesionFeature(Mat &mat_ori_img, Mat &mat_bw_img, int int_thr, int int_row, int int_col, int &nBwsArea);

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
        float _MyZGMRegYellow(Mat &mat_ori_img, Mat &mat_bwimg, int int_row, int int_col, double double_thr, structAlgRetRice &sAlgRetRice);

        //获取850红外特征
        double _Get850Feature(Mat &mat_ori_img, Mat &mat_bw_img, int int_thr, int int_row, int int_col, int int_white_angle);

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
        float _MyZGMRegLine(Mat rgb_img, Mat mat_bwimg, int int_row, int int_col);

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
        float _MyBrownRegYellow(Mat &mat_ori_img, Mat &mat_bwimg, int int_row, int int_col, double double_thr);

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
        void _MyRollingLineEmbroyWhite(Mat ori_img, Mat infra_img, Mat mat_bwimg, Mat mat_seg_out_img, int int_best_angle, double fYellowThr, double fDeepYellowThr, structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet);

        /*******************************************************
        *Function:   颜色分级处理（计算留皮度）
        *Input:
        *            ori_img              输入rgb图像
        *            bw_img               输入二值图像
        *            int_row,int_col      输入图像的行列
        *            flpd_thr             输入留皮度阈值（默认55.0）
        *Output:
        *            nLPDArea             输出留皮度分子
        *Modify:[ADD] BY ZSC 2026/04/21
        *******************************************************/
        void _MyPosterizeImg(Mat ori_img, Mat bw_img, int nrow, int ncol, double flpd_thr, structAlgRet &sAlgRet);

        //! 红背线和其他背线区分
        string _MyRedlineReg(Mat mat_ori_img, Mat mat_line_dst_img, double fRedLineThr);

        /*******************************************************
        *Function:   稻谷检测结果按角度处理
        *Input:
        *            detect_inputs      输入检测结果
        *Output:
        *            detect_outputs     输出的结果
        *Modify:[ADD] BY ZSC 2025/11/15
        *******************************************************/
        int _MyPaddyLabelPriority(std::vector<BBox> detect_inputs, int ncol, double (fPaddyThr)[14], std::vector<BBox>& detect_outputs, double *mylabelsprob);
        int _MyDomesticPaddyLabelPriority(std::vector<BBox> detect_inputs, int ncol, double (fPaddyThr)[16], std::vector<BBox>& detect_outputs, double *mylabelsprob);
        int _MyDomesticPaddyLabelPriority(std::vector<BBox> detect_inputs, int ncol, double fPaddyThr[16],
                                          std::vector<BBox>& detect_outputs, double* mylabelsprob,
                                          std::vector<int>& output_labels);

        void _AdjustDeepGreenAndPureVarityByColorThreshold(const cv::Mat&, const cv::Mat&, double, std::vector<int>&, double*);
        void _AdjustGreenAndPureVarityByColorThreshold(const cv::Mat& paddy_image,const cv::Mat& bw_image,
                                                       double GreenColorThrershed,
                                                       double deepGreenColorThrershed,
                                                       bool &bGreenPaddy, bool &bDeepGreenPaddy,
                                                       double &fGreenNess);

        /*******************************************************
        *Function:   碾米段检测结果按角度处理
        *Input:
        *            detect_inputs      输入检测结果
        *Output:
        *            detect_outputs     输出的结果
        *Modify:[ADD] BY ZSC 2025/11/25
        *******************************************************/
        int _MyMillingLabelPriority(std::vector<BBox> detect_inputs, int ncol, std::vector<BBox>& detect_outputs, double *mylabelsprob);

        /*******************************************************
        *Function:   红色度计算
        *Input:
        *            ori_img      输入检测结果
        *            bwMat        输入二值图
        *Output:
        *            fRedNess     输出的结果
        *Modify:[ADD] BY ZSC 2025/12/24
        *******************************************************/
        double _GetRedNess(Mat ori_img, Mat bw_img, int nrow, int ncol);

        /*******************************************************
        *Function:   计算Lab空间下大米区域的红色度（仅计算二值掩码内的有效区域）
        *Input:
        *            src_img             原始RGB图像
        *            mat_bwimg           输入的二值图像
        *Output:
        *            normal_whiteness        输出的结果图像
        *Modify:[ADD] BY ZSC 2025/12/30
        *******************************************************/
        float _CalculateRiceRednessLab(const cv::Mat& src_img, const cv::Mat& mask_img);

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
        bool _MyMillingPredictRegBackLine(Mat &mat_ori_img, Mat &mat_des_img, int int_row, int int_col, structAlgRet &sAlgRet);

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
        bool _MyMillingPredictRegEmbroy(Mat &mat_rgb_img, Mat &mat_dst_img, int int_row, int int_col, structAlgRet &sAlgRet);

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
        bool _MyMillingPredictRegLesion(Mat &mat_rgb_img, Mat &mat_dst_img, Mat mat_dst_line_img, int int_row, int int_col, structAlgRet &sAlgRet);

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
        bool _MyMillingPredictRegWhite(Mat &mat_ori_img, Mat &mat_bw_img, Mat &mat_dst_img, int int_row, int int_col, int int_best_angle, structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet);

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
        bool _MyMillingPredictRegYellow(Mat &mat_ori_img, Mat &mat_bwimg, int int_row, int int_col, double double_thr, double double_thr2, structAlgRet &sAlgRet, Mat &mat_rb_dst_img2, float &fLYellowRate);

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
        bool _MyMillingPredictRegLightYellow(Mat &mat_ori_img, Mat &mat_bw_img, Mat &mat_rb_dst_img, int int_row, int int_col, float fYellowRate, structAlgRet &sAlgRet);

        // 示例：使用 OpenCV 内置函数保留最大连通域（替代你的 RetainMaxConnect）
        Mat RetainMaxConnectOpenCV(const Mat& src);

        // 输入：
        //   rgbImage  : CV_8UC3，RGB 顺序（inputIsRgb=false 时按 BGR 解释，如 cv::imread 读入）
        //   bwImg     : CV_8UC1，物料区域掩膜，非 0 即物料（0/255 或 0/1 均可）
        // 输出：
        //   double    : 0-100 综合发白程度（越大越白）；无效输入返回 NaN
        // 说明：纯函数，不修改入参，可反复调用。
        double AnalyzeWhitening(const cv::Mat& rgbImage, const cv::Mat& bwImg,
                                bool inputIsRgb = true);
    }
}

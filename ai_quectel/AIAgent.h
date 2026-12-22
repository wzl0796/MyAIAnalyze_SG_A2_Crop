#ifndef _H_AI_AGENT
#define _H_AI_AGENT

#include "AI.h"

class AI_BASE;
/*
 * AI_Agent向上位机提供统一的接口，屏蔽各种算法初始化和调用逻辑
 * 上位机只需要与AI_Agent类进行交互即可获取深度学习的预测结果
 * 
 * 读取配置文件信息：
 *     通过getConfigValue读取配置文件中的键值对信息
 * 
 * 模型/环境是否可用：
 *     通过isAvailable判断模型和环境是否正确加载
 * 一般AI预测流程如下：
 *     1、通过getOutputType()获取模型输出类型
 *     2、根据不同输出类型，调用不同的请求接口，进行AI预测，并获取结果。
 *     3、上位机执行其他定制化需求
 * 修改参数：
 *     不同模型需要设置的参数并不一致，为了保证统一，通过setParam函数设置参数值
 * 优化前处理：
 *     由于AI模型接收的输入就是原始的uchar数据，因此为了减少数据拷贝过程
 *     可以提前通过getInputPointer函数获取输入数据的存放位置，
 *     从而在数据缓存时直接将数据放置到对应位置，避免多次数据拷贝造成的耗时。
 * 
**/   
class AI_Agent {
public:
    AI_Agent(const char* model_path, const char* config_path); // 构造函数
    ~AI_Agent();

    // 创建模型
    void createAIModel();

    // 与配置文件相关
    std::vector<std::string> getConfigValue(std::string key);

    /*----------------------AI内容------------------------------*/
    // 与模型预测相关
    void prepareImgData(unsigned char* pData);
    void prepareImgData(cv::Mat& inputMat);
    //void preProcess(cv::Mat& inputMat);
    bool doInference();
    cv::Mat requestMatResults(); // 后处理，并给出分割预测
    void requestBoxResults(std::vector<BBox> &vecBoxes); // 后处理，并给出候选框预测
    void requestVecBoxMatResults(std::vector<BBox> &vecBox, std::vector<cv::Mat> &vecMat); // 后处理，并返回保存Mat结果的Vector

    // 与模型属性相关
    int getModelInputHeight();
    int getModelInputWidth();
    int getModelInputDepth();
    std::string getModelType();
    uint8_t* getInputPointer();
    bool isAvailable();
    OUT_TYPE getModelOutputType();
    void setParam(SET_PARAM type, float const * const value, int size);
    const void* getParam(GET_PARAM type);

    bool supportFunc(const char* name); // 是否支持某可选功能
    /*----------------------色选机屏幕定制------------------------------*/
    // 该部分函数需适配不同类型输入，并保证如果遇到不支持的模型类型和输入类型，不对预测结果做改动
    // FPGA
    uint8_t* getFpgaDataPointer();
    void setFpgaMask(std::unordered_map<int, std::vector<int>>& map_inDetTradPair);
    void setFpgaBdPointsThr(int value);
    void setFpgaNClasses(int value);
    void mergeFpgaResult(void* pPredictData);

    // 选长短、宽窄、大小
    void filterByLength(void* pPredictData, int lowerThr, int upperThr, std::vector<int> vecSelectCls);
    void filterByWidth(void* pPredictData, int lowerThr, int upperThr, std::vector<int> vecSelectCls);
    void filterBySize(void* pPredictData, int lowerThr, int upperThr, std::vector<int> vecSelectCls);

    // 缩框、切边
    void shrinkEjArea(void* pPredictData, float* value);

    // 大米选粳籼、整碎
    void filterForDami(void* pPredictData, float whRateThr, float areaThr);

    /*----------------------B1分析仪定制------------------------------*/
    // B1分析仪糙米段、抛光和色选段
    void filterForB1(cv::Mat& inputMat, std::vector<BBox>& vecBoxes, std::vector<BBox>& by_bbox, float yellow_color_thr, float yellow_s_thr, B1_MATERIAL_TYPE material,
        std::vector <std::vector <float>>& m_LenData, int *result_np);

    // B1分析仪仿真
    void MyPicSimulationWithMat(cv::Mat &input_img, cv::Mat &input_img_by, std::vector<BBox>& detect_outputs, B1_MATERIAL_TYPE material, cv::Mat &out_img, std::vector<cv::Mat> &vec_out_img, std::vector<int> &vec_label,
                                float yellow_color_thr, float yellow_s_thr);

    /*----------------------A2分析仪定制------------------------------*/
    /*******************************************************
    *Function:   A2前处理
    *Input:
    *            inputImg            输入的RGB原图像
    *            inputInfraImg       输入的N图像
    *Modify:[ADD] BY ZSC 2023/12/26
    *******************************************************/
    void preProcessMYFVA2(cv::Mat& inputMat, cv::Mat &inputInfraMat, structAlgRet &sAlgRet, struArithRice sAlgRice, structAlgRetRice &sAlgRetRice); //调用定制化前处理

    /*******************************************************
    *Function:   A2分析仪稻谷分类结果处理
    *Input:
    *            vecBoxes            分类结果
    *Output:
    *            sAlgRet             输出参数
    *Modify:[ADD] BY 02622(zsc) 2025/11/04
    *******************************************************/
    void filterForMyfvA2PaddyClsResult(const cv::Mat& paddyImage, std::vector<BBox> &vecBoxes, std::vector<BBox> detect_outputs, structAlgRetRice sAlgRetRice, struArithBrown sAlgRice, structAlgRet &sAlgRet);
    void filterForDemesticPaddyClsResult(const cv::Mat& paddyImage, std::vector<BBox> detect_outputs, structAlgRetRice sAlgRetRice, struArithBrown sAlgRice, structAlgRet &sAlgRet);

    /*******************************************************
    *Function:   A2分析仪稻谷品种分类结果处理
    *Input:
    *            vecBoxes            分类结果
    *            sAlgRetRice         输入参数
    *Output:
    *            sAlgRet             输出参数
    *Modify:[ADD] BY 02622(zsc) 2025/11/04
    *******************************************************/
    void filterForMyfvA2PaddyVarityResult(std::vector<BBox> &vecBoxes, structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet);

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
    int filterForMyfvA2BrownCls(cv::Mat& ori_img, std::vector<BBox> &vecBoxes, double fWhiteThr, double fWhiteRate,
                                double fYellowThr, double yellowRate, int nBwsThr, bool bool_paddy, structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet);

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
    int filterForA2RollongRiceCls(cv::Mat& ori_img, std::vector<BBox> &vecBoxes, cv::Mat& segOutMat, struArithRice &sAlgRice,
                                  structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet);

    /*******************************************************
    *Function:   A2品控室分类后处理
    *Input:
    *            inputImg            输入的RGB原图像
    *            inputInfraImg       输入的N图像
    *Modify:[ADD] BY ZSC 2023/12/26
    *******************************************************/
    void filterForMyfvA2Cls(std::vector<BBox> &vecBoxes, struArithRice sAlgRice, structAlgRetRice &sAlgRetRice);

    /*******************************************************
    *Function:   A2品控室分割后处理
    *Input:
    *            inputImg            输入的RGB原图像
    *            inputInfraImg       输入的N图像
    *Modify:[ADD] BY ZSC 2023/12/26
    *******************************************************/
    void filterForMyfvA2Seg(cv::Mat& inputMat, cv::Mat& inputInfraMat, cv::Mat& segOutMat, std::vector<BBox> detect_outputs,
                            const std::vector<cv::Mat>& vecMasks, const std::vector<BBox>& vecBoxes, struArithRice sAlgRice, structAlgRetRice &sAlgRetRice);

    /*******************************************************
    *Function:   A2分析仪化验室亨特白度计算
    *Input:
    *            inputMat            输入的rgb图
    *            sAlgRetRice         输入参数
    *Output:
    *            fHTGray             白度
    *Modify:[ADD] BY 02622(zsc) 2025/02/12
    *******************************************************/
    float MyClsHTGray(cv::Mat RGB_img, structAlgRetRice &sAlgRetRice, double &fNGray, int angle);

    // 通用分类模型接口
    int filterForMfvA3GetGenericClsResult(std::vector<BBox> &vecBoxes);

    // A3杂粮发白程度量化值
    double getMyAnalyzeWhitening(const cv::Mat& rgbImage, const cv::Mat& bwImg,
                                 bool inputIsRgb = true);

private:
    std::unordered_map<std::string, std::vector<std::string>> m_mapConfig; // 存储配置文件键值对信息
    std::string m_sModelPath; // 存储模型路径

    OUT_TYPE m_outType;
    std::string m_modelType;

    AI_BASE* g_pModel;
};

#endif

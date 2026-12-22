#include "AIAgent.h"

#include "AI/DL/MyUtils.h"
#include "AI/DL/AIBase.h"
#include "AI/CustomProcess/doCustomProcess.h"

#include "ScreenCustom/ScreenCustom.h"

#include "AI/DL/Detection/Detection.h"
#include "AI/DL/Segmentation/Segmentation.h"
#include "AI/DL/Detection/Detect_Quan.h"
#include "AI/DL/Detection/Detect_Quan_9out.h"
#include "AI/DL/Segmentation/Reg.h"
#include "AI/DL/Segmentation/Seg_Reg.h"
#include "AI/DL/Segmentation/Seg_Quan.h"
#include "AI/DL/InstanceSeg/InstanceSeg.h"
#include "AI/DL/CustomModel/Kuihua_xstx.h"
#include "AI/DL/Classification/Classification.h"

// 为了避免在对外提供的AIAgent.h中引入深层依赖，使用全局变量进行控制
ScreenCustomProcessor* g_pScProcessor;

/*
 * 根据配置文件中的模型类型，初始化不同模型供调用
**/
void AI_Agent::createAIModel() {

    if (g_pModel != nullptr) delete g_pModel;
    g_pModel = nullptr;
    std::string model_type = m_mapConfig[CONFIG_K_MODELTYPE][0];
    if (model_type.compare(AIMODEL_TEST) == 0) {
        g_pModel = new AI_BASE(m_sModelPath.c_str(), m_mapConfig);
    }
    else if (model_type.compare(AIMODEL_DETECT) == 0) {
        g_pModel = new DetectionN::Detection(m_sModelPath.c_str(), m_mapConfig);
    }
    else if (model_type.compare(AIMODEL_SEGMENT) == 0) {
        g_pModel = new SegmentationN::Segmentation(m_sModelPath.c_str(), m_mapConfig);
    }
    else if (model_type.compare(AIMODEL_DET_QUAN) == 0) {
        g_pModel = new DetectionN::Detect_Quan(m_sModelPath.c_str(), m_mapConfig);
    }
    else if (model_type.compare(AIMODEL_DET_QUAN_9OUT) == 0) {
        g_pModel = new DetectionN::Detect_Quan_9out(m_sModelPath.c_str(), m_mapConfig);
    }
    else if (model_type.compare(AIMODEL_REG) == 0) {
        g_pModel = new SegmentationN::Reg(m_sModelPath.c_str(), m_mapConfig);
    }
    else if (model_type.compare(AIMODEL_SEG_REG) == 0) {
        g_pModel = new SegmentationN::Seg_Reg(m_sModelPath.c_str(), m_mapConfig);
    }
    else if (model_type.compare(AIMODEL_SEG_QUAN) == 0) {
        g_pModel = new SegmentationN::Seg_Quan(m_sModelPath.c_str(), m_mapConfig);
    }
    else if (model_type.compare(AIMODEL_ISTANCESEG) == 0) {
        g_pModel = new InstanceSegN::InstanceSeg(m_sModelPath.c_str(), m_mapConfig);
    }
    else if (model_type.compare(AIMODEL_CS_KUIHUA_XSTX) == 0) {
        g_pModel = new DL_CUSTOM_N::Kuihua_XSTX(m_sModelPath.c_str(), m_mapConfig);
    }
    else if (model_type.compare(AIMODEL_CLS) == 0) {
        g_pModel = new ClassificationN::Classification(m_sModelPath.c_str(), m_mapConfig);
    }
    else {
        printf("MODEL_TYPE: %s is not supported!\n", model_type.c_str());
        return;
    }

    m_modelType = g_pModel->getModelType();
    m_outType = g_pModel->getOutputType();
}

AI_Agent::AI_Agent(const char* model_path, const char* config_path) {
    m_sModelPath = std::string(model_path);
    g_pModel = nullptr;
    m_mapConfig.clear();
    parse_config(config_path, m_mapConfig);
    printf("Config file prase down\n");
    
    // 如果无配置文件或配置文件缺少关键内容则默认使用基础检测的配置
    if (m_mapConfig.find(CONFIG_K_PLATFORM) == m_mapConfig.end()) {
        m_mapConfig[CONFIG_K_PLATFORM] = std::vector<std::string>{CONFIG_DEFAULT_PLATFORM};
        printf("%s not found in config file, set to default value: %s\n", CONFIG_K_PLATFORM, CONFIG_DEFAULT_PLATFORM);
    }
    // if (m_mapConfig.find(CONFIG_K_OUTTYPE) == m_mapConfig.end()) {
    //     m_mapConfig[CONFIG_K_OUTTYPE] = std::vector<std::string>{CONFIG_DEFAULT_OUTTYPE};
    //     printf("%s not found in config file, set to default value: %s\n", CONFIG_K_OUTTYPE, CONFIG_DEFAULT_OUTTYPE);
    // }
    if (m_mapConfig.find(CONFIG_K_INODES) == m_mapConfig.end()) {
        m_mapConfig[CONFIG_K_INODES] = std::vector<std::string>{CONFIG_DEFAULT_INODES};
        printf("%s not found in config file, set to default value: %s\n", CONFIG_K_INODES, CONFIG_DEFAULT_INODES);
    }
    if (m_mapConfig.find(CONFIG_K_OUTNODES) == m_mapConfig.end()) {
        std::vector<std::string> outNodes;
        split(outNodes, CONFIG_DEFAULT_OUTNODES, ',');
        m_mapConfig[CONFIG_K_OUTNODES] = outNodes;
        printf("%s not found in config file, set to default value: %s\n", CONFIG_K_OUTNODES, CONFIG_DEFAULT_OUTNODES);
    }
    if (m_mapConfig.find(CONFIG_K_MODELTYPE) == m_mapConfig.end()) {
        m_mapConfig[CONFIG_K_MODELTYPE] = std::vector<std::string>{CONFIG_DEFAULT_MODELTYPE};
        printf("%s not found in config file, set to default value: %s\n", CONFIG_K_MODELTYPE, CONFIG_DEFAULT_MODELTYPE);
    }

    printf("---------CONFIG----------\n");
    for (auto &pair: m_mapConfig) {
        printf("%s: ", pair.first.c_str());
        for (auto &s: pair.second) {
            printf("%s ", s.c_str());
        }
        printf("\n");
    }
    printf("-------------------------\n");

    createAIModel();

    g_pScProcessor = new ScreenCustomProcessor(g_pModel);
}

AI_Agent::~AI_Agent(){
    if (g_pModel != nullptr) {
        delete g_pModel;
        g_pModel = nullptr;
    }
    if (g_pScProcessor != nullptr) {
        delete g_pScProcessor;
        g_pScProcessor = nullptr;
    }
}

std::vector<std::string> AI_Agent::getConfigValue(std::string key) {
    return m_mapConfig[key];
}

void AI_Agent::prepareImgData(unsigned char* pData) {
    g_pModel->doPreProcess(pData);
}
void AI_Agent::prepareImgData(cv::Mat& inputMat) {
    g_pModel->doPreProcess(inputMat);
}


/*void AI_Agent::preProcess(cv::Mat& inputMat) {
    cv::Mat& processedInput = CP::doCustomPreProcess(m_mapConfig, inputMat, g_pModel);
    memcpy(getInputPointer(), processedInput.data, processedInput.rows * processedInput.cols * processedInput.channels());
}*/

bool AI_Agent::doInference() {
    return g_pModel->doInference();
}

cv::Mat AI_Agent::requestMatResults(){
    cv::Mat mat = g_pModel->doPostProcessMat();
    void* pData = static_cast<void*>(&mat);
    CP::doCustomPostProcess(m_mapConfig, pData, g_pModel);
    return mat;
}

void AI_Agent::requestBoxResults(std::vector<BBox> &vecBoxes){
    g_pModel->doPostProcessBox(vecBoxes);
    void* pData = static_cast<void*>(&vecBoxes);
    CP::doCustomPostProcess(m_mapConfig, pData, g_pModel);
}

void AI_Agent::requestVecBoxMatResults(std::vector<BBox> &vecBox, std::vector<cv::Mat> &vecMat){
    g_pModel->doPostProcessVecBoxMat(vecBox, vecMat);
    std::pair<std::vector<BBox>*, std::vector<cv::Mat>*> rst_pair(&vecBox, &vecMat);
    void* pData = static_cast<void*>(&rst_pair);
    CP::doCustomPostProcess(m_mapConfig, pData, g_pModel);
}

int AI_Agent::getModelInputHeight(){
    return g_pModel->getModelInputHeight();
}

int AI_Agent::getModelInputWidth(){
    return g_pModel->getModelInputWidth();
}

int AI_Agent::getModelInputDepth(){
    return g_pModel->getModelInputDepth();
}

std::string AI_Agent::getModelType(){
    return g_pModel->getModelType();
}

uint8_t* AI_Agent::getInputPointer(){
    return g_pModel->getInputPointer();
}

bool AI_Agent::isAvailable(){
    return g_pModel->isAvailable();
}

OUT_TYPE AI_Agent::getModelOutputType(){
    return g_pModel->getOutputType();
}

void AI_Agent::setParam(SET_PARAM type, float const * const value, int size){
    g_pModel->setParam(type, value, size);
}

const void* AI_Agent::getParam(GET_PARAM type){
    return g_pModel->getParam(type);
}

bool AI_Agent::supportFunc(const char* name) {
    if (m_mapConfig[name].size() == 0) {
        return false;
    }
    if (m_mapConfig[name][0].compare("1") == 0) {
        return true;
    }
    else {
        return false;
    }
}

uint8_t* AI_Agent::getFpgaDataPointer(){
    return g_pScProcessor->getFpgaDataPointer();
}

void AI_Agent::setFpgaMask(std::unordered_map<int, std::vector<int>>& map_inDetTradPair){
    g_pScProcessor->setFpgaMask(map_inDetTradPair);
}

void AI_Agent::setFpgaBdPointsThr(int value){
    g_pScProcessor->setFpgaBdPointsThr(value);
}

void AI_Agent::setFpgaNClasses(int value){
    g_pScProcessor->setFpgaNClasses(value);
}

void AI_Agent::mergeFpgaResult(void* pPredictData){
    
    if (m_outType == OUT_TYPE::BOX) {
        std::vector<BBox>& vecBoxes = *static_cast<std::vector<BBox>*>(pPredictData);
        if (m_modelType.compare(AIMODEL_DETECT) == 0) {
            g_pScProcessor->mergeFpgaDetResult(vecBoxes);
        }
    }
    else if (m_outType == OUT_TYPE::MAT) {
        if (m_modelType.compare(AIMODEL_SEG_REG) == 0) {
            cv::Mat segMat = *static_cast<cv::Mat*>(pPredictData);
            cv::Mat regMat = *static_cast<cv::Mat*>(const_cast<void*>(g_pModel->getParam(GET_PARAM::SEGREG_REGMAT)));
            g_pScProcessor->mergeFpgaSegRegResult(segMat, regMat);
        }
    }
    else {
        printf("not supported type (%d) in %s\n", (int)m_outType, __func__);
    }
}

// 选长短
void AI_Agent::filterByLength(void* pPredictData, int lowerThr, int upperThr, std::vector<int> vecSelectCls){
    if (m_outType == OUT_TYPE::BOX) {
        std::vector<BBox>& vecBoxes = *static_cast<std::vector<BBox>*>(pPredictData);
        if (m_modelType.compare(AIMODEL_DET_QUAN) == 0 || m_modelType.compare(AIMODEL_DET_QUAN_9OUT) == 0) {
            g_pScProcessor->filterBoxesByLength(vecBoxes, lowerThr, upperThr, vecSelectCls);
        }
    }
    else {
        printf("not supported type (%d) in %s\n", (int)m_outType, __func__);
    }
}

// 选宽窄
void AI_Agent::filterByWidth(void* pPredictData, int lowerThr, int upperThr, std::vector<int> vecSelectCls){
    if (m_outType == OUT_TYPE::BOX) {
        std::vector<BBox>& vecBoxes = *static_cast<std::vector<BBox>*>(pPredictData);
        if (m_modelType.compare(AIMODEL_DET_QUAN) == 0 || m_modelType.compare(AIMODEL_DET_QUAN_9OUT) == 0) {
            g_pScProcessor->filterBoxesByWidth(vecBoxes, lowerThr, upperThr, vecSelectCls);
        }
    }
    else {
        printf("not supported type (%d) in %s\n", (int)m_outType, __func__);
    }
}

// 选大小
void AI_Agent::filterBySize(void* pPredictData, int lowerThr, int upperThr, std::vector<int> vecSelectCls){

}

// 缩框、切边
void AI_Agent::shrinkEjArea(void* pPredictData, float* value){

}

// 大米选粳籼、整碎
void AI_Agent::filterForDami(void* pPredictData, float whRateThr, float areaThr) {
    if (m_outType == OUT_TYPE::BOX) {
        std::vector<BBox>& vecBoxes = *static_cast<std::vector<BBox>*>(pPredictData);
        if (m_modelType.compare(AIMODEL_DET_QUAN) == 0 || m_modelType.compare(AIMODEL_DET_QUAN_9OUT) == 0) {
            std::string material_type = m_mapConfig[CONFIG_K_DAMI_MATERIAL][0];
            g_pScProcessor->filterBoxesForDami(vecBoxes, whRateThr, areaThr, material_type);
        }
    }
}

// B1分析仪后处理
void AI_Agent::filterForB1(cv::Mat& inputMat, std::vector<BBox>& vecBoxes, std::vector<BBox>& vecBYBoxes, float yellow_color_thr, float yellow_s_thr, B1_MATERIAL_TYPE material,
    std::vector <std::vector <float>>& m_LenData, int *result_np) {
    if (m_outType == OUT_TYPE::BOX) {
        //std::vector<BBox>& vecBoxes = *static_cast<std::vector<BBox>*>(pPredictData);
        //std::vector<BBox>& vecBYBoxes = *static_cast<std::vector<BBox>*>(pBYPredictData);
        g_pScProcessor->filterBoxesForB1(inputMat, vecBoxes, vecBYBoxes, yellow_color_thr, yellow_s_thr, material, m_LenData, result_np);
    }
}

// B1分析仪-仿真
void AI_Agent::MyPicSimulationWithMat(cv::Mat &input_img, cv::Mat &input_img_by, std::vector<BBox> &detect_outputs, B1_MATERIAL_TYPE material, cv::Mat &out_img, std::vector<cv::Mat> &vec_out_img, std::vector<int> &vec_label,
float yellow_color_thr, float yellow_s_thr){
    if (m_outType == OUT_TYPE::BOX) {
        g_pScProcessor->SimulationForB1(input_img, input_img_by, detect_outputs, material, out_img, vec_out_img, vec_label,
                                        yellow_color_thr, yellow_s_thr);
    }
}

// A2前处理
void AI_Agent::preProcessMYFVA2(cv::Mat& inputMat, cv::Mat &inputInfraMat, structAlgRet &sAlgRet, struArithRice sAlgRice, structAlgRetRice &sAlgRetRice) {
    std::vector<std::string> proTypeVec = m_mapConfig[CONFIG_K_CUSTOMPROCESS];
    if (proTypeVec.size() == 0) return;
    std::string proType = proTypeVec[0];

    if (proType.compare(MYFV_A2_CM) == 0) {
        const cv::Mat& processedInput = CP::doCustomPreProcess(inputMat, sAlgRet, g_pModel);
        memcpy(getInputPointer(), processedInput.data, processedInput.rows * processedInput.cols * processedInput.channels());
    }
    else if (proType.compare(MYFV_A2_DM) == 0)
    {
        const cv::Mat& processedInput = CP::doCustomPreProcess(inputMat, inputInfraMat, sAlgRice, sAlgRetRice, g_pModel);
        memcpy(getInputPointer(), processedInput.data, processedInput.rows * processedInput.cols * processedInput.channels());
    }    
}

// A2分析仪稻谷分类结果处理
void AI_Agent::filterForMyfvA2PaddyClsResult(const cv::Mat& paddyImage, std::vector<BBox> &vecBoxes, std::vector<BBox> detect_outputs, structAlgRetRice sAlgRetRice, struArithBrown sAlgRice, structAlgRet &sAlgRet){
    g_pScProcessor->filterForPaddyClsResult(paddyImage, vecBoxes, detect_outputs, sAlgRetRice, sAlgRice, sAlgRet);
}

void AI_Agent::filterForDemesticPaddyClsResult(const cv::Mat& paddyImage, std::vector<BBox> detect_outputs, structAlgRetRice sAlgRetRice, struArithBrown sAlgRice, structAlgRet &sAlgRet){
    g_pScProcessor->filterForDemesticPaddyClsResult(paddyImage, detect_outputs, sAlgRetRice, sAlgRice, sAlgRet);
}

// A2分析仪稻谷品种分类结果处理
void AI_Agent::filterForMyfvA2PaddyVarityResult(std::vector<BBox> &vecBoxes, structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet){
    g_pScProcessor->filterForPaddyVarityResult(vecBoxes, sAlgRetRice, sAlgRet);
}

// A2糙米稻谷分类后处理
int AI_Agent::filterForMyfvA2BrownCls(cv::Mat& ori_img, std::vector<BBox> &vecBoxes,
                                      double fWhiteThr, double fWhiteRate, double fYellowThr, double yellowRate, int nBwsThr, bool bool_paddy,
                                      structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet) {
    return g_pScProcessor->filterForA2BrownCls(ori_img, vecBoxes, fWhiteThr, fWhiteRate, fYellowThr, yellowRate, nBwsThr, bool_paddy, sAlgRetRice, sAlgRet);
}

// A2碾米分类后处理
int AI_Agent::filterForA2RollongRiceCls(cv::Mat& ori_img, std::vector<BBox> &vecBoxes, cv::Mat& segOutMat, struArithRice &sAlgRice,
                                        structAlgRetRice &sAlgRetRice, structAlgRet &sAlgRet){
    return g_pScProcessor->filterForA2RollongRice(ori_img, vecBoxes, segOutMat, sAlgRice, sAlgRetRice, sAlgRet);
}

// A2品控室分类后处理
void AI_Agent::filterForMyfvA2Cls(std::vector<BBox> &vecBoxes, struArithRice sAlgRice, structAlgRetRice &sAlgRetRice) {
    g_pScProcessor->filterForA2Cls(vecBoxes, sAlgRice, sAlgRetRice);
}

// A2品控室分割后处理
void AI_Agent::filterForMyfvA2Seg(cv::Mat& inputMat, cv::Mat& inputInfraMat, cv::Mat& segOutMat, std::vector<BBox> detect_outputs,
                                  const std::vector<cv::Mat>& vecMasks, const std::vector<BBox>& vecBoxes, struArithRice sAlgRice, structAlgRetRice &sAlgRetRice) {
    /*std::vector<std::string> proTypeVec = m_mapConfig[CONFIG_K_CUSTOMPROCESS];
    if (proTypeVec.size() == 0) return;
    std::string proType = proTypeVec[0];

    if (proType.compare(MYFV_A2_CM) == 0) {
        g_pScProcessor->filterForA2Seg(inputMat, inputInfraMat, segOutMat, sAlgRice, sAlgRetRice);
    }
    else if (proType.compare(MYFV_A2_DM) == 0)
    {
        printf("A2SegProcess start ...\n");
        g_pScProcessor->filterForA2Seg(inputMat, inputInfraMat, segOutMat, sAlgRetRice);
    }*/        

    g_pScProcessor->filterForA2Seg(inputMat, inputInfraMat, segOutMat, detect_outputs, vecMasks, vecBoxes, sAlgRice, sAlgRetRice);
}

// A2分析仪计算亨特白度
float AI_Agent::MyClsHTGray(cv::Mat RGB_img, structAlgRetRice &sAlgRetRice, double &fNGray, int angle) {
    return g_pScProcessor->ClsHTGray(RGB_img, sAlgRetRice, fNGray, angle);
}

// 通用分类模型接口
int AI_Agent::filterForMfvA3GetGenericClsResult(std::vector<BBox> &vecBoxes){
    return g_pScProcessor->filterForA3GetGenericClsResult(vecBoxes);
}

// A3杂粮发白程度量化值
double AI_Agent::getMyAnalyzeWhitening(const cv::Mat& rgbImage,
                                       const cv::Mat& bwImg,
                                       bool inputIsRgb = true){
    return g_pScProcessor->myAnalyzeWhitening(rgbImage, bwImg, true);
}
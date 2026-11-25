#ifndef _H_AI_BASE
#define _H_AI_BASE

#include <iostream>
#include "stdio.h"
#include "string.h"

#include <unordered_map>
#include <vector>
#include <opencv2/opencv.hpp>

#include "zdl/SNPE/SNPEFactory.hpp"
#include "zdl/SNPE/SNPE.hpp"
#include "zdl/SNPE/SNPEBuilder.hpp"
#include "zdl/DlSystem/DlEnums.hpp" 
#include "zdl/DlSystem/StringList.hpp"
#include "zdl/DlSystem/UserBufferMap.hpp"
#include "zdl/DlSystem/IUserBuffer.hpp"
#include "zdl/DlSystem/RuntimeList.hpp"
#include "zdl/CreateUserBuffer.hpp"
#include "zdl/DlContainer/IDlContainer.hpp"

#include "MyUtils.h"
#include "AI.h"

#define INV_SIGMOID_01 -2.197
#define MAX_NEWDATA_BUFFER_NUM 8

/**
 * 1、为了规范不同平台部署代码，建议所有AI平台的操作类均应该继承AI_BASE类，并实现下列接口。
 * 2、为了方便上位机，通过AI_BASE*统一调用，屏蔽具体算法实现细节，参见AI_Agent相关部分。
 * 3、在功能上，构造函数部分实现了基础的模型构建，和部分基础功能。子类需进一步实现剩余功能或重写已有函数。
*/
class AI_BASE {
public:
    AI_BASE(std::string model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig); // 初始化SNPE模型
    virtual ~AI_BASE(); //释放SNPE资源
    virtual void releaseSNPE();

    inline virtual int getModelInputHeight() {return m_nInHeight;}; // 返回模型输入高度
    inline virtual int getModelInputWidth() {return m_nInWidth;}; // 返回模型输入宽度
    inline virtual int getModelInputDepth() {return m_nInDepth;}; // 返回模型输入通道数
    inline virtual std::string getModelType() {return m_sModelType;}; // 返回模型类型（从配置文件获取
    inline virtual uint8_t* getInputPointer() {return m_pInputData;}; // 获取输入指针，上位机可借此省略前处理步骤
    virtual bool isAvailable(); // 返回模型是否可用（初始化是否成功）

    // 通用接口，子类必须实现
    virtual OUT_TYPE getOutputType() {return OUT_TYPE::Empty;}; // 返回模型输出类型

    // 通用接口，已有默认实现
    virtual void setParam(SET_PARAM type, float const * const value, int size); // 设置其他需要的阈值、参数等，并用于预设以外信息的传递，在各子类中覆写
    virtual const void* getParam(GET_PARAM type); // 获取其他的信息，由子类覆写实现，默认不支持。
    virtual void doPreProcess(unsigned char* pData); // 前处理，读取数据并交付模型
    virtual void doPreProcess(cv::Mat& srcMat); // 前处理，读取数据并交付模型
    virtual bool doInference(); // 模型推理

    // 三种后处理，每种对应一种输出类型，默认不支持
    virtual cv::Mat doPostProcessMat(); // 后处理，并给出分割预测
    virtual void doPostProcessBox(std::vector<BBox> &vecBoxes); // 后处理，并给出候选框预测
    virtual void doPostProcessVecBoxMat(std::vector<BBox> &vecBox, std::vector<cv::Mat> &vecMat); // 后处理，并返回保存Mat结果的Vector

protected:
    std::unordered_map<std::string, std::vector<std::string>> m_mapConfig; // 存储配置文件键值对信息
    std::string m_sModelPath; // 存储模型路径

    // SNPE model related
    std::string m_sModelType;
    int m_nInWidth, m_nInHeight, m_nInDepth, m_nBatchSize;
    int m_ImgSize;
    std::unique_ptr<zdl::SNPE::SNPE> m_Snpe;
    zdl::DlSystem::StringList m_outTensors;
    zdl::DlSystem::UserBufferMap m_InputMap, m_OutputMap;
    std::unordered_map <std::string, std::vector<uint8_t>> m_ApplicationOutputBuffers, m_ApplicationInputBuffers;
    std::vector <std::unique_ptr<zdl::DlSystem::IUserBuffer>> m_SnpeUserBackedInputBuffers, m_SnpeUserBackedOutputBuffers;
    uint8_t* m_pInputData;

    // for labels
    std::vector<std::string> m_labels;

    // for input buffer
    bool m_bUseInputBuffer;
    uint8_t* m_pInputReceive;
    int m_nInputNewDataSize;
    int m_nCrossRows;
    int m_nNewRows;
    uint8_t* m_pNewDataBuffer[MAX_NEWDATA_BUFFER_NUM];
    int m_nReadBufIndex;
};

#endif

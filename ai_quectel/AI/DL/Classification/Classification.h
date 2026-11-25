#ifndef _H_CLASSIFICATION
#define _H_CLASSIFICATION

#include "../AIBase.h"
#include "../MyUtils.h"

namespace ClassificationN {

class Classification: public AI_BASE {

public:
    Classification(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig);
    virtual ~Classification();
    Classification(const Classification&) = delete;
    Classification &operator=(const Classification&) = delete;

    virtual OUT_TYPE getOutputType() override;
    virtual void doPreProcess(unsigned char* pData) override; // 接收单张图片，用于batchsize==1情况
    virtual void doPreProcess(cv::Mat& srcMat) override; // 接收单张图片，用于batchsize==1情况
    virtual void doPreProcessMultiBatch(std::vector<cv::Mat> &vecInputMat); // 使用多batch推理，不对上位机暴露。
    virtual void doPostProcessBox(std::vector<BBox> &vecBoxes) override;
    virtual void setParam(SET_PARAM type, float const * const value, int size) override;
    virtual const void* getParam(GET_PARAM type) override;

private:
// func
    void getClsRst(MyLayer& layer, std::vector<BBox> &vecBoxes);
    void resizeImgWithPad(cv::Mat& srcMat, cv::Mat& dstMat);


// parameters
    int m_nSingleInputSize;
    int m_nClasses;
    int m_nCurrentObjectNum;
    cv::Mat m_matModelInput;
};

}

#endif

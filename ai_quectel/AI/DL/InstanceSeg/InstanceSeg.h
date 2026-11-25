#ifndef _H_INSTANCESEG
#define _H_INSTANCESEG

#include "../AIBase.h"
#include "../MyUtils.h"

#define DEFAULT_NFGMASKCH 2

namespace InstanceSegN {

class InstanceSeg: public AI_BASE {

public:
    InstanceSeg(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig);
    virtual ~InstanceSeg();

    virtual OUT_TYPE getOutputType() override; 
    virtual void doPostProcessVecBoxMat(std::vector<BBox> &vecBox, std::vector<cv::Mat> &vecMat) override;
    virtual void setParam(SET_PARAM type, float const * const value, int size) override;
    virtual const void* getParam(GET_PARAM type) override;

protected: // func
    virtual void NMS(std::vector<BBox>& rst, std::vector<BBox>& candBoxes);
    virtual void getCandidateBoxes(MyLayer& layer, int outIndex);
    virtual void getFgMask(MyLayer& layer, std::vector<BBox> &vecBox, std::vector<cv::Mat> &vecMat);

protected: // var
    int m_nFgMaskCh;
    int m_nClasses;
    int m_nGroup;
    int m_sampleRate;
    std::vector<std::vector<BBox>> m_BoxesPerGroup;
    float* m_pThresholds;
    float m_fMaskThresh;
    int* m_pGroup;
    float m_IOUThresh;
    bool m_shapeFlag;

    // Anchor and Stride
    std::vector<std::vector<int>> m_vVecAnchors;
    std::vector<int> m_vecStrides;

};

}

#endif

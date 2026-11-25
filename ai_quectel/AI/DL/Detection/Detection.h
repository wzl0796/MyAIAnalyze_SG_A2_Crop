#ifndef _H_DETECTION
#define _H_DETECTION

#include "../AIBase.h"
#include "../MyUtils.h"

#define MAX_NEWDATA_BUFFER_NUM 8

namespace DetectionN {

class Detection: public AI_BASE {
public:
    Detection(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig);
    virtual ~Detection();
    Detection(const Detection&) = delete;
    Detection &operator=(const Detection&) = delete;

    virtual OUT_TYPE getOutputType() override; 
    virtual void doPostProcessBox(std::vector<BBox> &vecBoxes) override;
    virtual bool doInference() override;
    virtual void setParam(SET_PARAM type, float const * const value, int size) override;
    virtual const void* getParam(GET_PARAM type) override;

protected: // func
    virtual void NMS(std::vector<BBox>& rst, std::vector<BBox>& candBoxes);
    virtual void getCandidateBoxes(MyLayer& layer, int outIndex);
    virtual void getFilteredCandidateBoxes(MyLayer& layer, int outIndex);

protected: // var
    int m_nClasses;
    int m_nGroup;
    std::vector<std::vector<BBox>> m_BoxesPerGroup;
    float* m_pThresholds;
    float* m_pBoxShrinkRatio;
    int* m_pGroup;
    float m_IOUThresh;

    // Anchor and Stride
    std::vector<std::vector<int>> m_vVecAnchors;
    std::vector<int> m_vecStrides;

    // for fast postprocess
    bool m_bUseFastPP;
    float* m_pConfBuffer;
    std::vector<int> m_vecIndexSaver;
    const int BUFFER_X = 512; // 512 grids along x-axis
    const int BUFFER_Y = 256; // 256 grids along y-axis
    const int BUFFER_C = 16;  // 16 classes supported

    // for input buffer
    bool m_bUseInputBuffer;
    uint8_t* m_pInputReceive;
    int m_nCrossRows;
    int m_nNewRows;
    uint8_t* m_pNewDataBuffer[MAX_NEWDATA_BUFFER_NUM];
    int m_nReadBufIndex;
};

}
#endif
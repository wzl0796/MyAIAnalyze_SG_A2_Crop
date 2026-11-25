#include "Classification.h"

unsigned char g_inputReadyFlag = 0;
int g_inWidth = 0;
int g_inHeight = 0;

int g_count = 0;

ClassificationN::Classification::Classification(const char* model_path, std::unordered_map<std::string, std::vector<std::string>>& mapConfig): AI_BASE(model_path, mapConfig) {
    printf("Init Classification Model ...\n");

    m_nClasses = m_ApplicationOutputBuffers.at(m_outTensors.at(0)).size();
    //printf("nClass: %d\n", m_nClasses);
    //printf("m_nInDepth: %d m_pInputData: %d m_nInHeight: %d\n", m_nInDepth, m_nInHeight, m_pInputData);
    m_matModelInput = cv::Mat(m_nInHeight, m_nInWidth, CV_8UC3, m_pInputData);
    m_nSingleInputSize = m_nInDepth * m_nInHeight * m_nInWidth;
    m_nCurrentObjectNum = 0;

    printf("Classification model initializing successfully!\n");
    fflush(0);
}

ClassificationN::Classification::~Classification() {
    // pass
}

OUT_TYPE ClassificationN::Classification::getOutputType() {
    return OUT_TYPE::BOX;
}

void ClassificationN::Classification::resizeImgWithPad(cv::Mat& srcMat, cv::Mat& dstMat) {
    if (srcMat.empty()) {
        printf("src data is empty!\n");
        return;
    }
    if (srcMat.rows == dstMat.rows && srcMat.cols == dstMat.cols) {
        srcMat.copyTo(dstMat);
        return;
    }

    int current_width = srcMat.cols;
    int current_height = srcMat.rows;
    int target_width = dstMat.cols;
    int target_height = dstMat.rows;
    double scale = std::min((double) target_width / current_width, (double) target_height / current_height);
    int new_width = static_cast<int>(current_width * scale);
    int new_height = static_cast<int>(current_height * scale);
    cv::Mat resized_image;
    cv::resize(srcMat, resized_image, cv::Size(new_width, new_height), 0, 0);
    int start_height = (target_height - new_height) / 2;
    int start_width = (target_width - new_width) / 2;
    
    resized_image.copyTo(dstMat(cv::Rect(start_width, start_height, new_width, new_height)));
}

void ClassificationN::Classification::doPreProcess(unsigned char* pData) {
    if (g_inputReadyFlag != 0x11) {
        printf("Input image size unkown, please use setParam to set input image size !\n");
        return;
    }
    if (g_inHeight == 0 || g_inWidth == 0) {
        printf("Empty input\n");
        return;
    }

    memset(m_matModelInput.data, 0, m_nSingleInputSize);
    printf("g_inHeight: %d g_inWidth: %d\n", g_inHeight, g_inWidth);
    //cv::Mat input_img(g_inHeight, g_inWidth, CV_8UC3, pData);
    cv::Mat input_img = cv::Mat::zeros(g_inHeight, g_inWidth, CV_8UC3);
    //memset(input_img.data, 0, 3 * g_inHeight * g_inWidth);
    memcpy(input_img.data, pData, 3 * g_inHeight * g_inWidth);

    std::vector<cv::Mat> vecInput = {input_img};
    doPreProcessMultiBatch(vecInput);

    //g_inputReadyFlag = 0;

}
void ClassificationN::Classification::doPreProcess(cv::Mat& srcMat) {
    if (g_inputReadyFlag != 0x11) {
        printf("Input image size unkown, please use setParam to set input image size !\n");
        return;
    }
    if (g_inHeight == 0 || g_inWidth == 0) {
        printf("Empty input\n");
        return;
    }

    memset(m_matModelInput.data, 0, m_nSingleInputSize);
    cv::Mat input_img = srcMat;

    std::vector<cv::Mat> vecInput = {input_img};
    doPreProcessMultiBatch(vecInput);

    //g_inputReadyFlag = 0;

}

void ClassificationN::Classification::doPreProcessMultiBatch(std::vector<cv::Mat> &vecInputMat) {

    uint8_t* pInput = m_pInputData;
    cv::Mat singleInputMat = cv::Mat(m_nInHeight, m_nInWidth, CV_8UC3, pInput);
    if (m_nCurrentObjectNum > m_nBatchSize) {
        m_nCurrentObjectNum = m_nBatchSize;
        printf("Object number is larger than batchsize!\n");
    }
    else {
        m_nCurrentObjectNum = vecInputMat.size();
    }
    
    for (int i=0; i<m_nCurrentObjectNum; i++) {
        cv::Mat& img = vecInputMat[i];
        //cv::imwrite("input_img.png",img);
        resizeImgWithPad(img, singleInputMat);
        pInput += m_nSingleInputSize;
        singleInputMat.data = pInput;
    }

}

void ClassificationN::Classification::doPostProcessBox(std::vector<BBox> &vecBoxes) {
    vecBoxes.clear();

    for(int i=0; i < m_outTensors.size(); i++) {
        const char* name = m_outTensors.at(i);
        MyLayer layer(name, m_OutputMap, m_ApplicationOutputBuffers);
        getClsRst(layer, vecBoxes);    
    }
}

/*void ClassificationN::Classification::getClsRst(MyLayer& layer, std::vector<BBox> &vecBoxes) {
    uint8_t* pSrcData = layer.getQDataPointer();
    printf("pSrcData: %d\n", pSrcData);
    for (int b=0; b<m_nCurrentObjectNum; b++) {
        printf("m_nClasses1: %d\n", m_nClasses);
        auto pMax = std::max_element(pSrcData, pSrcData+m_nClasses);
        printf("pMax: %d\n", pMax);
        int label = std::distance(pSrcData, pMax);
        printf("idx: %d cls: %d\n", b, label);
        BBox tmpBox;
        memset(&tmpBox, 0, sizeof(BBox));
        tmpBox.cx = 0;
        tmpBox.cy = 0;
        tmpBox.bw = 0;
        tmpBox.bh = 0;
        tmpBox.label = label;
        tmpBox.prob = 0.9;  
        vecBoxes.push_back(tmpBox);
        printf("cls: %d\n", vecBoxes[b].label);
        pSrcData += m_nClasses;
    }
}*/
void ClassificationN::Classification::getClsRst(MyLayer& layer, std::vector<BBox> &vecBoxes) {
    if (m_nClasses <= 0 || m_nCurrentObjectNum <= 0) return;

    for (int b=0; b<m_nCurrentObjectNum; b++) {
        size_t base = (size_t)b * m_nClasses;

        for (int c = 0; c < m_nClasses; ++c){
            float score = static_cast<float>(layer.readFp32Data(base + c));

            BBox tmpBox;
            memset(&tmpBox, 0, sizeof(BBox));
            tmpBox.label = c;
            tmpBox.prob = score;
            vecBoxes.push_back(tmpBox);
        }
    }
}

void ClassificationN::Classification::setParam(SET_PARAM type, float const * const value, int size) {
    if (type == SET_PARAM::CLS_INHEIGHT) {
        g_inHeight = *(const int* const)value;
        g_inputReadyFlag |= 0x01;
    }
    else if (type == SET_PARAM::CLS_INWIDTH) {
        g_inWidth = *(const int* const)value;
        g_inputReadyFlag |= 0x10;
    }
    else {
        return AI_BASE::setParam(type, value, size);
    }
}

const void* ClassificationN::Classification::getParam(GET_PARAM type) {
    // pass
}

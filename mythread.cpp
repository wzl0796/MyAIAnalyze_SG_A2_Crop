#include "mythread.h"
#include <QtGlobal>

MyPredictThread *g_predictThread;

MyPredictThread::MyPredictThread()
{
    memset(pData, 0, IMG_ROW_256*IMG_PIXEL_256*MAX_CAM*MAX_CAM);
    memset(pInfraData, 0, IMG_ROW_256*IMG_PIXEL_256*MAX_CAM*MAX_CAM);
    memset(pCamData, 0, MAX_CAM*SINGLE_IMG_SIZE);

    m_bRunning = false;
    resetQueue();
}

MyPredictThread::~MyPredictThread()
{
}

void MyPredictThread::resetQueue()
{
    for(int i = 0; i < MAX_CAM; ++i){
        nDataIndex[i] = 0;
        nHandleIndex[i] = 0;
    }
}

void MyPredictThread::setRunStatus(bool bRun)
{
    m_bRunning = bRun;
}

void MyPredictThread::run(void)
{
    while(true){
        if (!m_bRunning){
            msleep(100);
            continue;
        }

        if(nHandleIndex[CAM_1] == gParams.nDisplayNum[CAM_1]
                || nHandleIndex[CAM_2] == gParams.nDisplayNum[CAM_2]
                || nHandleIndex[CAM_3] == gParams.nDisplayNum[CAM_3]){
            msleep(100);
            continue;
        }

        if(nDataIndex[0] == gParams.nImgRcv[0]
        || nDataIndex[1] == gParams.nImgRcv[1]
        || nDataIndex[2] == gParams.nImgRcv[2]) {
            msleep(100);
            continue;
        }

        int nPixel = IMG_PIXEL, nRow = IMG_ROW;

        if(gParams.bBigPic){
            nPixel = IMG_PIXEL_256;
            nRow = IMG_ROW_256;
        }

        int oneCamSize = nRow*nPixel*INFRA_TYPE;
        int picSize = nRow*nPixel*MAX_CAM*MAX_CAM;

        //! 合并图像
        for(int i = CAM_1; i < MAX_CAM; i++){
            memcpy(pCamData[i], gBuffer.pDataUpload[i] + nDataIndex[i]*oneCamSize, oneCamSize);
        }

        //! 判断物料序号
        if(!isPicNumEqual())
            continue;

        memset(pData, 0, picSize);
        memset(pInfraData, 0, picSize);

        for(int camIndex = CAM_1; camIndex < MAX_CAM; camIndex++){
            for(int i = 0; i < nRow; ++i) {
                for(int j = 0; j < nPixel; ++j)
                {
                    int SrcBias = nPixel*MAX_CAM*(i*3+camIndex)+j*3;
                    int DstBias = i*nPixel*INFRA_TYPE+j*INFRA_TYPE;

                    //! RGB
                    pData[SrcBias]  = pCamData[camIndex][DstBias+1];
                    pData[SrcBias+1] = pCamData[camIndex][DstBias+2];
                    pData[SrcBias+2] = pCamData[camIndex][DstBias+3];

                    //! infra infra infra
                    pInfraData[SrcBias]   = pCamData[camIndex][DstBias];
                    pInfraData[SrcBias+1] = pCamData[camIndex][DstBias];
                    pInfraData[SrcBias+2] = pCamData[camIndex][DstBias];
                }
            }
        }

        memcpy(gBuffer.pData+     nDataIndex[0]*picSize, pData,      picSize);
        memcpy(gBuffer.pInfraData+nDataIndex[0]*picSize, pInfraData, picSize);

        emit sigDataReady(nDataIndex[0]);

        for(int i = 0; i < MAX_CAM; ++i) {
            ++nDataIndex[i];
            ++nHandleIndex[i];

            //判断接收索引和处理索引，如果下料太快，处理不过来，则通知上位机
//            int diff = qAbs(gParams.nImgRcv[i] - nDataIndex[i]);
//            if((gParams.nImgRcv[i] > nDataIndex[i] && diff > BUFFER_SIZE-200)
//                    ||(gParams.nImgRcv[i] < nDataIndex[i] && diff < 200))
//                emit sigBufferFull();

            if(nDataIndex[i] >= BUFFER_SIZE)
                nDataIndex[i] = 0;
        }
    }
}

bool MyPredictThread::isPicNumEqual()
{
    int nPixel = IMG_PIXEL, nRow = IMG_ROW;

    if(gParams.bBigPic){
        nPixel = IMG_PIXEL_256;
        nRow = IMG_ROW_256;
    }

    int nNum1 = pCamData[CAM_1][nPixel*INFRA_TYPE];
    int nNum2 = pCamData[CAM_2][nPixel*INFRA_TYPE];
    int nNum3 = pCamData[CAM_3][nPixel*INFRA_TYPE];
    if(nNum1 == nNum2 && nNum1 == nNum3) {
//        for(int i = 0; i < MAX_CAM; ++i) {
//            ++nDataIndex[i];
//            ++nHandleIndex[i];
//            if(nDataIndex[i] >= BUFFER_SIZE)
//                nDataIndex[i] = 0;
//        }
        return true;
    }
    else {
        printf("Pic No not equal,(%d,%d,%d)", nNum1, nNum2, nNum3);

        //! 物料序号不一致，抛除序号小的元素
        if(nNum1 < 5 || nNum1 > 250 || nNum2 < 5 || nNum2 > 250 || nNum3 < 5 || nNum3 > 250) {
            nNum1 = (nNum1+50)%256;
            nNum2 = (nNum2+50)%256;
            nNum3 = (nNum3+50)%256;
        }

        QVector<int> numVct = {nNum1, nNum2, nNum3};
        auto min = std::min_element(std::begin(numVct), std::end(numVct));
        int nMinIndex = std::distance(std::begin(numVct), min);

        ++nDataIndex[nMinIndex];
        ++nHandleIndex[nMinIndex];
        if(nDataIndex[nMinIndex] >= BUFFER_SIZE)
            nDataIndex[nMinIndex] = 0;
    }

    return false;
}


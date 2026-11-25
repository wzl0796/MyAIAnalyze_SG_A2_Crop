#include "mybuffer.h"

/*!
 * \brief 图像缓存类
 * \param parent
 */
MyBuffer::MyBuffer(QObject *parent) : QObject(parent)
{
#ifdef UDP_TRANSFER
    for (int i = 0; i < BUFFER_NUM; i++) {
        for (int j = 0; j < MAX_CAM; j++) {
            m_pData[i][j] = new char[SINGLE_IMG_SIZE];
        }
    }
    for (int i = 0; i < MAX_CAM; i++) {
        m_pDataRsv[i] = new char[SINGLE_IMG_SIZE];
    }
#elif defined USB_TRANSFER
    for (int i = 0; i < BUFFER_NUM; i++) {
        for (int j = 0; j < MAX_CAM; j++) {
            m_pData[i][j] = new char[SINGLE_IMG_SIZE_MAX];
        }
    }
    for (int i = 0; i < MAX_CAM; i++) {
        m_pDataRsv[i] = new char[SINGLE_IMG_SIZE_MAX];
    }
#endif
}

/*!
 * \brief MyBuffer::~MyBuffer
 */
MyBuffer::~MyBuffer()
{
    for (int i = 0; i < BUFFER_NUM; i++) {
        for (int j = 0; j < MAX_CAM; j++) {
            delete(m_pData[i][j]);
        }
    }
    for (int i = 0; i < MAX_CAM; i++) {
        delete(m_pDataRsv[i]);
    }
}

/*!
 * \brief 清空操作
 */
void MyBuffer::clear()
{
    //! 第一次缓存图像行+保留行数据
    m_nRow = 1;
    m_nRow_bd = 1;
    m_nBufIdx = BUFFER_PING;
    if(m_bIsBad){
        m_arrayFlag[BUFFER_PING].resize(gParams.nImgHei/(gParams.nPktRow * gParams.nFPGABadDataR));
        m_arrayFlag[BUFFER_PING].fill(0);
        m_arrayFlag[BUFFER_PONG].resize(gParams.nRowCap/(gParams.nPktRow * gParams.nFPGABadDataR));
        m_arrayFlag[BUFFER_PONG].fill(0);
    }else{
        m_arrayFlag[BUFFER_PING].resize(gParams.nImgHei/gParams.nPktRow);
        m_arrayFlag[BUFFER_PING].fill(0);
        m_arrayFlag[BUFFER_PONG].resize(gParams.nRowCap/gParams.nPktRow);
        m_arrayFlag[BUFFER_PONG].fill(0);
    }
}

void MyBuffer::setDataType(bool bIsBadData)
{
    m_bIsBad = bIsBadData;
}

/*!
 * \brief 槽：数据到达
 * \param nIdx：缓存数据
 * \param nRow：起始行号
 */
void MyBuffer::onDataReceived(int nIdx, uint nRow)
{
    int nDiff = nRow - m_nRow;
    if (nDiff < 0) { //! 数据滞后
        gFlow.printInfo(QString("Row is lag, %1 vs %2(ok)").arg(nRow).arg(m_nRow));
        _correctRowNum(nRow, nIdx);
    } else if (nDiff < _getRowInterval()) { //! 数据正常
        _copyToData(nDiff, nIdx);
        if (_dataIsReady()) {
            _emitDataReady();
        }
    } else if (nDiff < (_getRowInterval() + MAX_FAULT_TOLERANCE*gParams.nPktRow)) { //! 错位数据缓存（行号靠后的数据先到）
        gFlow.printInfo(QString("Row is ahead, %1 vs %2(ok)").arg(nRow).arg(m_nRow));
#ifdef UDP_TRANSFER
        int nCpSize = gParams.nRowSize * gParams.nPktRow;
        int nBufIdx = (m_nBufIdx == BUFFER_PING) ? BUFFER_PONG : BUFFER_PING;
        int nBlkIdx = (nDiff - _getRowInterval())/gParams.nPktRow;
        m_arrayFlag[nBufIdx][nBlkIdx] = 1;
        int nOffset = nBlkIdx*nCpSize;
        for (int i = 0; i < gParams.nCamNum; i++) {
            memcpy(m_pData[nBufIdx][i]+nOffset, gBuffer.pDataUdp[nIdx][i], nCpSize);
        }

#elif defined USB_TRANSFER
        int nCpSize = gParams.resolution * gParams.pixelDepth * gParams.nPktRow;
        int nBufIdx = (m_nBufIdx == BUFFER_PING) ? BUFFER_PONG : BUFFER_PING;
        int nBlkIdx = (nDiff - _getRowInterval())/gParams.nPktRow;
        m_arrayFlag[nBufIdx][nBlkIdx] = 1;
        int nOffset = nBlkIdx*nCpSize;
        for (int i = 0; i < gParams.nCamNum; i++) {
            memcpy(m_pData[nBufIdx][i]+nOffset, gBuffer.pDataUsb[nIdx], nCpSize);
        }
#endif
    } else { //! 丢包异常处理
        gFlow.printInfo(QString("Row is too ahead, %1 vs %2(ok)").arg(nRow).arg(m_nRow));
        gParams.nErrorPktCount ++;
        _emitDataReady(false);
        _correctRowNum(nRow, nIdx);
    }
}


void MyBuffer::onDataReceived_bd(int nIdx, uint nRow)
{
    int nDiff = nRow - m_nRow_bd;
    if (nDiff < 0) { //! 数据滞后
        gFlow.printInfo(QString("bad Row is lag, %1 vs %2(ok)").arg(nRow).arg(m_nRow_bd));
        _correctRowNum_bd(nRow, nIdx);
    } else if (nDiff < _getRowInterval_bd()) { //! 数据正常
        _copyToData_bd(nDiff, nIdx);
        if (_dataIsReady()) {
            _emitDataReady_bd();
        }
    } else if (nDiff < (_getRowInterval_bd() + MAX_FAULT_TOLERANCE*gParams.nPktRow)) { //! 错位数据缓存（行号靠后的数据先到）        
        gFlow.printInfo(QString("bad Row is ahead, %1 vs %2(ok)").arg(nRow).arg(m_nRow_bd));
        int nCpSize = gParams.resolution * gParams.nPktRow/gParams.nFPGABadDataR;
        int nBufIdx = (m_nBufIdx == BUFFER_PING) ? BUFFER_PONG : BUFFER_PING;
        int nBlkIdx = (nDiff - _getRowInterval_bd())/gParams.nPktRow;
        m_arrayFlag[nBufIdx][nBlkIdx] = 1;
        int nOffset = nBlkIdx*nCpSize;
//        for (int i = 0; i < gParams.nCamNum; i++) {
//            memcpy(m_pData[nBufIdx][i]+nOffset, gBuffer.pDataUsbBad[nIdx], nCpSize);
//        }
    } else { //! 丢包异常处理
        gFlow.printInfo(QString("bad Row is too ahead, %1 vs %2(ok)").arg(nRow).arg(m_nRow_bd));
        gParams.nErrorPktCount ++;
        _emitDataReady_bd(false);
        _correctRowNum_bd(nRow, nIdx);
    }
}

/*!
 * \brief 判断数据是否准备完毕
 * \return
 */
bool MyBuffer::_dataIsReady()
{
    foreach (char c, m_arrayFlag[m_nBufIdx]) {
        if (c == 0) {
            return false;
        }
    }
    return true;
}

/*!
 * \brief 发送数据完成信号
 * \param bDataOk：数据是否正确，若不正确则不再预测
 */
void MyBuffer::_emitDataReady(bool bDataOk)
{
    //! 记录起始时间
    if (bDataOk) {
        gParams.tRcv = steady_clock::now();
    }

    //! 数据拷贝&发送
    int nRsvSize = gParams.nRowRsv * gParams.nRowSize;
    int nCurSize = gParams.nRowCap * gParams.nRowSize;

    if (m_nRow == 1) {
        for (int i = 0; i < gParams.nCamNum; i++) {
#ifdef QUECTEL
//            memcpy(gBuffer.pDataUpload_Quectel[i], m_pData[m_nBufIdx][i], (nCurSize+nRsvSize));
#elif
            memcpy(gBuffer.pDataUpload[i], m_pData[m_nBufIdx][i], (nCurSize+nRsvSize));
#endif
        }
    } else {
        for (int i = 0; i < gParams.nCamNum; i++) {
#ifdef QUECTEL
//            memcpy(gBuffer.pDataUpload_Quectel[i], m_pDataRsv[i], nRsvSize);
//            memcpy(gBuffer.pDataUpload_Quectel[i]+nRsvSize, m_pData[m_nBufIdx][i], nCurSize);
#elif
            memcpy(gBuffer.pDataUpload[i], m_pDataRsv[i], nRsvSize);
            memcpy(gBuffer.pDataUpload[i]+nRsvSize, m_pData[m_nBufIdx][i], nCurSize);
#endif
        }
    }

    uint nRow = (m_nRow == 1) ? 1 : (m_nRow-gParams.nRowRsv);

    //! 数据正确时预测并保留图像
    if (bDataOk) {
        if (gParams.bGpuFree) {
            emit sigDataReady(nRow);
        }
        for (int i = 0; i < gParams.nCamNum; i++) {
#ifdef QUECTEL
//            memcpy(m_pDataRsv[i], gBuffer.pDataUpload_Quectel[i]+nCurSize, nRsvSize);  //! 保留数据
#elif
            memcpy(m_pDataRsv[i], gBuffer.pDataUpload[i]+nCurSize, nRsvSize);  //! 保留数据
#endif
        }
    }

    //! 缓存配置
    if (m_nRow == 1) {
        m_nRow += gParams.nImgHei;
        m_arrayFlag[m_nBufIdx].resize(gParams.nRowCap/gParams.nPktRow);
        m_arrayFlag[m_nBufIdx].fill(0);
    } else {
        m_nRow += gParams.nRowCap;
        m_arrayFlag[m_nBufIdx].fill(0);
    }

    m_nBufIdx = (m_nBufIdx == BUFFER_PING) ? BUFFER_PONG : BUFFER_PING;
    //gFlow.printInfo(QString("read package: %1, %2, %3").arg(__FILE__).arg(__FUNCTION__).arg(__LINE__));
}

void MyBuffer::_emitDataReady_bd(bool bDataOk)
{
    //! 数据拷贝&发送
    int nRsvSize = gParams.nRowRsv * gParams.resolution/(gParams.nFPGABadDataR*gParams.nFPGABadDataR);
    int nCurSize = gParams.nRowCap * gParams.resolution/(gParams.nFPGABadDataR*gParams.nFPGABadDataR);

    if (m_nRow_bd == 1) {
//        for (int i = 0; i < gParams.nCamNum; i++) {
//            memcpy(gBuffer.pDataUpload_bad[i], m_pData[m_nBufIdx][i], (nCurSize+nRsvSize));
//        }
    } else {
//        for (int i = 0; i < gParams.nCamNum; i++) {
//            memcpy(gBuffer.pDataUpload_bad[i], m_pDataRsv[i], nRsvSize);
//            memcpy(gBuffer.pDataUpload_bad[i]+nRsvSize, m_pData[m_nBufIdx][i], nCurSize);
//        }
    }

    //! 数据正确时预测并保留图像
    if (bDataOk) {        
        if(m_nRow_bd == 1){
            gParams.nBdCurRowId = 1;
        }else{
            gParams.nBdCurRowId = (m_nRow_bd - 1)*gParams.nFPGABadDataR + 1 - gParams.nRowRsv;
        }

        if(gParams.nBdCurRowId == 1 || gParams.nBdCurRowId == (gParams.nRowCap+1) ){
            gParams.bBdDataReady = false;
        }else{
            gParams.bBdDataReady = true;
        }

//        for (int i = 0; i < gParams.nCamNum; i++) {
//            memcpy(m_pDataRsv[i], gBuffer.pDataUpload_bad[i]+nCurSize, nRsvSize);  //! 保留数据
//        }
    }

    //! 缓存配置
    if (m_nRow_bd == 1) {
        m_nRow_bd += gParams.nImgHei/gParams.nFPGABadDataR;
        m_arrayFlag[m_nBufIdx].resize(gParams.nRowCap/(gParams.nPktRow*gParams.nFPGABadDataR));
        m_arrayFlag[m_nBufIdx].fill(0);
    } else {
        m_nRow_bd += gParams.nRowCap/gParams.nFPGABadDataR;
        m_arrayFlag[m_nBufIdx].fill(0);
    }
//    printf("_emitDataReady_bd  bDataOk=%d, m_nRow_bd=%d  \n", bDataOk?1:0, m_nRow_bd);
//    fflush(0);

    m_nBufIdx = (m_nBufIdx == BUFFER_PING) ? BUFFER_PONG : BUFFER_PING;
    //gFlow.printInfo(QString("read package: %1, %2, %3").arg(__FILE__).arg(__FUNCTION__).arg(__LINE__));
}

/*!
 * \brief 拷贝至缓存区
 * \param nDiff：行号差值
 * \param pData：数据
 */
void MyBuffer::_copyToData(int nDiff, int nIdx)
{
#ifdef UDP_TRANSFER
    int nCpSize = gParams.nRowSize * gParams.nPktRow;
    int nBlkIdx = nDiff/gParams.nPktRow;
    m_arrayFlag[m_nBufIdx][nBlkIdx] = 1;
    int nOffsetDst = nBlkIdx * nCpSize;
    for (int i = 0; i < gParams.nCamNum; i++) {
        memcpy(m_pData[m_nBufIdx][i]+nOffsetDst, gBuffer.pDataUdp[nIdx][i], nCpSize);
    }

#elif defined USB_TRANSFER
    int nBlkIdx = nDiff/gParams.nPktRow;
    m_arrayFlag[m_nBufIdx][nBlkIdx] = 1;

    int nCpSize = gParams.nPktRow * (gParams.resolution * gParams.pixelDepth);
    int nOffsetDst = nBlkIdx * nCpSize;
    for (int i = 0; i < gParams.nCamNum; i++) {
        memcpy(m_pData[m_nBufIdx][i]+nOffsetDst, gBuffer.pDataUsb[nIdx], nCpSize);
    }
#endif
}

void MyBuffer::_copyToData_bd(int nDiff, int nIdx)
{
    int nBlkIdx = nDiff/gParams.nPktRow;
    m_arrayFlag[m_nBufIdx][nBlkIdx] = 1;

    int nCpSize = gParams.nPktRow * gParams.resolution/gParams.nFPGABadDataR;
    int nOffsetDst = nBlkIdx * nCpSize;
//    for (int i = 0; i < gParams.nCamNum; i++) {
//        memcpy(m_pData[m_nBufIdx][i]+nOffsetDst, gBuffer.pDataUsbBad[nIdx], nCpSize);
//    }
}

/*!
 * \brief 获取行号间隔
 * \return
 */
int MyBuffer::_getRowInterval()
{
    if (m_nRow == 1) {
        return gParams.nImgHei;
    }
    return gParams.nRowCap;
}
int MyBuffer::_getRowInterval_bd()
{
    if (m_nRow_bd == 1) {
        return gParams.nImgHei/gParams.nFPGABadDataR;
    }
    return gParams.nRowCap/gParams.nFPGABadDataR;
}

/*!
 * \brief 校正行号
 * \param nRow
 * \param nIdx
 */
void MyBuffer::_correctRowNum(uint nRow, int nIdx)
{
    if(nRow < gParams.nRowRsv){
        m_nRow = 1;
    }else{
        m_nRow = ((nRow-gParams.nRowRsv)/gParams.nRowCap)*gParams.nRowCap + gParams.nRowRsv + 1;
    }

    int nDiff = nRow - m_nRow;
    _copyToData(nDiff, nIdx);
    gFlow.printInfo(QString("Correct row number to %1").arg(m_nRow));
}

void MyBuffer::_correctRowNum_bd(uint nRow, int nIdx)
{
    if(nRow < gParams.nRowRsv){
        m_nRow_bd = 1;
    }else{
        int tmpRsv = gParams.nRowRsv/gParams.nFPGABadDataR;
        int tmpCap = gParams.nRowCap/gParams.nFPGABadDataR;
        m_nRow_bd = ((nRow-tmpRsv)/tmpCap)*tmpCap + tmpRsv + 1;
    }

    int nDiff = nRow - m_nRow_bd;
    _copyToData_bd(nDiff, nIdx);
    gFlow.printInfo(QString("Correct badrow number to %1").arg(m_nRow_bd));
}

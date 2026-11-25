#include "myudpthread.h"

MyUdpThread::MyUdpThread(int nPort, QObject *parent) : QThread(parent)
{
#ifdef Q_OS_WIN
    WSAStartup(MAKEWORD(2, 2), &m_ws);
#endif
    m_socket = socket(AF_INET, SOCK_DGRAM, 0);
    m_nPort = nPort;
    m_nBufIdx = m_nPort - PORT_DATA;

    //! 绑定端口
    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(m_nPort);
    int nRet = bind(m_socket, (sockaddr*)&addr, sizeof(addr));
    if (nRet == -1) {
        qDebug("绑定端口失败，或者端口已被占用");
        return;
    }

    //! 设置目的端IP
    setDst(IP_DST);
}

MyUdpThread::~MyUdpThread()
{
#ifdef Q_OS_WIN
    closesocket(m_socket);
    WSACleanup();
#endif
#ifdef Q_OS_UNIX
    close(m_socket);
#endif
}

/*!
 * \brief 设置目标IP
 * \param ip
 */
void MyUdpThread::setDst(QString ip)
{
    memset(&m_dst, 0, sizeof(m_dst));
    m_dst.sin_family = AF_INET;
    m_dst.sin_addr.s_addr = inet_addr(ip.toLatin1().data());
    m_dst.sin_port = htons(m_nPort);
}

/*!
 * \brief 清空统计数据
 */
void MyUdpThread::clearStatistics()
{
    m_nTotal = 0;
    m_nRcv = 0;
    m_nMiss = 0;
    m_nError = 0;
    m_nCorrect = m_nBeginNum;
    m_vRepair.clear();
}

/*!
 * \brief 线程运行
 */
void MyUdpThread::run()
{
    clearStatistics();
    char *pData = new char[UDP_PKT_LEN];

    m_bRunning = true;
    while (m_bRunning) {
//RECEIVE:
        sockaddr_in addrFrom;

#ifdef Q_OS_WIN
        int nAddrLen = sizeof(struct sockaddr_in);
        int nRcvSize = recvfrom(m_socket, pData, UDP_PKT_LEN, 0, (sockaddr*)&addrFrom, &nAddrLen);
#else
        socklen_t nAddrLen = sizeof(struct sockaddr_in);
        int nRcvSize = recvfrom(m_socket, pData, UDP_PKT_LEN, 0, (sockaddr*)&addrFrom, &nAddrLen);
#endif
        //! 判断接收长度
        if (nRcvSize != UDP_PKT_LEN) {
            continue;
        }

        //! 拷贝数据
        uint nCurrent = _getRowNum((uchar *)pData);
        for (int i = 0; i < gParams.nCamNum; i++) {
            for (int j = 0; j < gParams.nPktRow; j++) {
                int nOffsetDst = j * gParams.nRowSize;
                int nOffsetSrc = (j*gParams.nCamNum + i) * gParams.nRowSize + PKT_IMG_DATA_1;
                //memcpy(gBuffer.pDataUdp[m_nBufIdx][i]+nOffsetDst, pData+nOffsetSrc, gParams.nRowSize);
            }
        }
        emit sigDataReceived(m_nBufIdx, nCurrent);

        //! 记录行号信息
        if (nCurrent == m_nCorrect) {
            m_nTotal = nCurrent/m_nInterval + 1;
        } else {    //! 非补包即判断为丢包
            gFlow.printInfo(QString("Port %1, row number %2 vs %3(ok)").arg(m_nPort).arg(nCurrent).arg(m_nCorrect));
            int nMiss = (nCurrent - m_nCorrect)/m_nInterval;
            m_nMiss += nMiss;
        }   //! if (nCurrent != m_nCorrect)
        m_nRcv++;
        m_nCorrect = nCurrent + m_nInterval;
    }
    delete(pData);
}

/*!
 * \brief 获取行号
 * \param p：数据
 * \return 行号
 */
uint MyUdpThread::_getRowNum(uchar *p)
{
    if (p[PKT_IMG_HEADER_1] == 0xAA && p[PKT_IMG_HEADER_2] == 0xAA
            && p[PKT_IMG_HEADER_3] == 0xAA && p[PKT_IMG_HEADER_4] == 0xAA) {
        return (p[PKT_IMG_ROW_NUM_1]*256*256*256 + p[PKT_IMG_ROW_NUM_2]*256*256
                + p[PKT_IMG_ROW_NUM_3]*256 + p[PKT_IMG_ROW_NUM_4]);
    }
    return 0;
}

/*!
 * \brief 发送重传包
 * \param nRow
 * \param nNum
 */
void MyUdpThread::_sendRepair(uint nRow, int nNum)
{
    QByteArray data;
    data.resize(8);
    data.fill(0);
    data[0] = nRow/(256*256*256);
    data[1] = nRow/(256*256);
    data[2] = nRow/256;
    data[3] = nRow%256;
    data[6] = (nNum*gParams.nPktRow)/256;
    data[7] = (nNum*gParams.nPktRow)%256;
    QByteArray pkt = gFlow.packetData(MODULE_TRANSFER_BOARD, 0x00, CMD_UPLOAD_AGAIN, data);

#if 0
    printf("SendRepair: ");
    for (int i = 0; i < 20; i++) {
        printf("%02x ", (uchar)sBuf[i]);
    }
    printf("\n");
    fflush(0);
#endif

    //! 设置发往的地址
    sendto(m_socket, pkt.data(), pkt.size(), 0, (sockaddr*)&m_dst, sizeof(sockaddr));
}

/*!
 * \brief 设置广播
 */
void MyUdpThread::setBroadcast()
{
    //! 打开广播选项
    bool bOpt = true;
    setsockopt(m_socket, SOL_SOCKET, SO_BROADCAST, (char*)&bOpt, sizeof(bOpt));
#ifdef Q_OS_UNIX
    setsockopt(m_socket, SOL_SOCKET, SO_BINDTODEVICE, "eth0", 4);
#endif
}

/*!
 * \brief 设置缓存大小
 */
void MyUdpThread::setBufferSize(int nSize)
{
    setsockopt(m_socket, SOL_SOCKET, SO_RCVBUF, (const char *)&nSize, sizeof(int));
}

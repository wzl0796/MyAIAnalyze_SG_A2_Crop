#ifndef MYUDPTHREAD_H
#define MYUDPTHREAD_H

#include <QObject>
#include <QThread>
#include <QDateTime>
#include <QString>
#include <QVector>
#ifdef Q_OS_WIN
#include <WinSock2.h>
#endif
#ifdef Q_OS_UNIX
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#endif
#include "myparams.h"
#include "myflow.h"

#define UDP_PKT_LEN     49184
#define MAX_REPAIR      16
#define MAX_MISS        2

#define CMD_UPLOAD_AGAIN    0x6002

/*!
 * \brief UDP采集线程
 */
class MyUdpThread : public QThread
{
    Q_OBJECT
public:
    explicit MyUdpThread(int nPort, QObject *parent = nullptr);
    ~MyUdpThread();

    void setDst(QString ip);    /*! 设置目标IP */
    void stop(void) {m_bRunning = false;}
    void clearStatistics(void); /*! 清空统计数据 */
    void setBeginNum(int nNum) {m_nBeginNum = nNum;}    /*! 设置起始行号 */
    void setInterval(int nInterval) {m_nInterval = nInterval;}  /*! 设置行号间隔 */

    int getTotal(void) {return m_nTotal;}
    int getRcv(void) {return m_nRcv;}
    int getMiss(void) {return m_nMiss;}
    int getRepair(void) {return m_nRepair;}
    int getError(void) {return m_nError;}

    void setBroadcast(void);    /*! 设置广播 */
    void setBufferSize(int nSize);  /*! 设置缓存大小 */

signals:
    void sigDataReceived(int nIdx, uint nRow);  /*! 信号：数据接受完成 */

protected:
    void run(void);     /*! 线程运行 */

private:
    uint _getRowNum(uchar *p);  /*! 获取行号 */
    void _sendRepair(uint nRow, int nNum);  /*! 发送重传包 */

private:
#ifdef Q_OS_WIN
    WSADATA m_ws;
#endif
    int m_socket;
    sockaddr_in m_dst;
    int m_nPort;

    bool m_bRunning = true;
    int m_nBeginNum;    //! 起始行号
    int m_nSerialNum = 0;       //! 下发包序号
    int m_nInterval;    //! 两个图像包行号间隔
    uint m_nCorrect;    //! 正确行号
    QVector<uint > m_vRepair;   //! 重传包号
    int m_nBufIdx = 0;

    /** 通信统计 */
    int m_nTotal = 0;
    int m_nRcv = 0;
    int m_nMiss = 0;
    int m_nRepair = 0;
    int m_nError = 0;
};

#endif // MYUDPTHREAD_H

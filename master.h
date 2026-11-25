#ifndef MASTER_H
#define MASTER_H

#include <QUdpSocket>
#include <QtGui/QPixmap>
#include <QtGui/QPen>
#include <QtGui/QPainter>
#include <QObject>
#include "myparams.h"
#include "myudpthread.h"
#include "mybuffer.h"
#include "myprocess.h"
#include "myoperate.h"
#include "myanalysis.h"
#include "mythread.h"
#include "myusbthread.h"

#define TIME_THRESH     12              //! 处理时间阈值
#define MAX_FILE_SIZE   (1024 * 1024)   //! 定义日志文件的最大容量1MB
#define GBYTES          (1024 * 1024 * 1024)    //! 定义GB
#define LOG_INTERVAL    (60 * 1000)     //! 定义记录日志的时间间隔1min
#define CHECK_INTERVAL  (10 * 1000)     //! 定义容量检查的时间间隔10s
#define TEMP_INTERVAL   (300 * 1000)    //! 定义记录CPU温度的时间间隔5min
#define TEMP_THRESH     60000           //! CPU温度阈值

/*!
 * \brief UI类
 */
class Master : public QObject
{
    Q_OBJECT

public: 
    explicit Master(bool bTest = false, QObject *parent = 0);
    ~Master();

    void initAll(void);         /*! 初始化 */
    void connectSigAndSlt(void);    /*! 连接信号&槽 */
    void saveTemperature(void);     /*! 保存温度信息 */

protected:
    void timerEvent(QTimerEvent *event);    /*! 定时器事件 */

signals:
#ifdef Q_OS_UNIX
    void sigSaveLabel(cv::Mat image, QVector<struMaterial> vMaterial); /*! 信号：保存标记图像 */
#endif
    void sigSaveRaw(int nWid, int nHei, bool checkBg);    /*! 信号：保存原始图像 */
    void sigInitThread(void);   /*! 信号：初始化子线程 */
    void sigStartImage(void);   /*! 信号：初始化子线程 */

public slots:
    void sltProcessFinished(int nSaveFlag);  /*! 槽：预测完成 */
    void sltStartFeeder(void);  /*! 槽：开启供料 */

private:
    MyUsbThread *m_usb[USB_DEVICE_NUM];
    MyUdpThread *m_udp[PORT_NUM];
    MyBuffer *m_buffer;
    QThread *m_threadBuffer;
    MyBuffer *m_badDataBuffer;
    QThread *m_badDataThreadBuffer;

    QUdpSocket *m_socket;
    MyProcess *m_process;
    QThread *m_threadProcess;
    MyOperate *m_operate;
    QThread *m_threadOperate;
    MyAnalysis *m_analysis;
    QThread *m_threadAnalysis;
    QPen m_pen;

    int m_nTimerLog;
    int m_nTimerCheck;
    int m_nTimerTemp;
    int m_nMin = 255;
    int m_nMax = 0;
    int m_nTotal = 0;

    bool m_bTestPic = false;
};

#endif // MASTER_H

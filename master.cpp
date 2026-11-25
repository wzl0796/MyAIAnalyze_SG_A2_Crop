#include "master.h"

/*!
 * \brief UI类
 * \param parent
 */
Master::Master(bool bTest, QObject *parent)
    : QObject(parent)
    , m_bTestPic(bTest)
{ 
    initAll();

    connectSigAndSlt();

    m_nTimerLog = startTimer(LOG_INTERVAL);
    m_nTimerCheck = startTimer(CHECK_INTERVAL);
    m_nTimerTemp = startTimer(TEMP_INTERVAL);

    sltStartFeeder();
    gFlow.saveInfo(QString("APP on"));
}

Master::~Master()
{

}

/*!
 * \brief 初始化
 */
void Master::initAll()
{
    gParams.init();

#ifdef UDP_TRANSFER
    //! UDP数据包
    for (int i = 0; i < PORT_NUM; i++) {
        m_udp[i] = new MyUdpThread(PORT_DATA + i);
        m_udp[i]->setBeginNum(i*gParams.nPktRow + 1);
        m_udp[i]->setInterval(PORT_NUM * gParams.nPktRow);
        m_udp[i]->start();
    }
    printf("UDP init over\n");

#elif defined USB_TRANSFER
    for (int i = 0; i < USB_DEVICE_NUM; i++) {
        m_usb[i] = new MyUsbThread(USB_VIDS[i], USB_PIDS[i]);
        m_usb[i]->start();
    }
    printf("USB init over\n");
    fflush(0);
#endif

    g_predictThread = new MyPredictThread;

    //! 命令解析
     m_analysis = new MyAnalysis;
     m_threadAnalysis = new QThread;
     m_analysis->moveToThread(m_threadAnalysis);
     m_threadAnalysis->start();

     //! 数据缓存
     m_buffer = new MyBuffer;
     m_threadBuffer = new QThread;
     m_buffer->moveToThread(m_threadBuffer);
     m_threadBuffer->start();

     m_badDataBuffer = new MyBuffer;
     m_badDataThreadBuffer = new QThread;
     m_badDataBuffer->moveToThread(m_badDataThreadBuffer);
     m_badDataBuffer->setDataType(true);
     m_badDataThreadBuffer->start();

     //! 数据处理线程
     m_process = new MyProcess;
     m_threadProcess = new QThread;
     m_process->moveToThread(m_threadProcess);
     m_threadProcess->start();

     //! 数据保存&转换
     m_operate = new MyOperate;
     m_threadOperate = new QThread;
     m_operate->moveToThread(m_threadOperate);
     m_threadOperate->start();

     //! 设置画笔
     m_pen.setColor(Qt::red);
     m_pen.setWidth(1);

#ifdef BITMAIN
     QProcess process;
     process.start("sudo chown linaro /home/linaro/meyer.bin");
     process.waitForFinished();
#endif
}

/*!
 * \brief 连接信号&槽
 */
void Master::connectSigAndSlt()
{
#ifdef UDP_TRANSFER
    for (int i = 0; i < PORT_NUM; i++) {
        connect(m_udp[i], SIGNAL(sigDataReceived(int,uint)), m_buffer, SLOT(onDataReceived(int,uint)));
    }
#elif defined USB_TRANSFER
    for (int i = 0; i < USB_DEVICE_NUM; i++) {
         connect(m_usb[i], SIGNAL(sigUsbImgDataReceived(int, uint)),   m_buffer, SLOT(onDataReceived(int,uint)));
         connect(m_usb[i], SIGNAL(sigUsbBadDataReceived(int, uint)),   m_badDataBuffer, SLOT(onDataReceived_bd(int,uint)));
         connect(m_usb[i], SIGNAL(sigUsbCommandReceived(uchar*, int)), m_analysis, SLOT(sltReciveCommand(uchar*, int)));
         connect(m_process, SIGNAL(sigSendUsbData(char*, int)),  m_usb[i], SLOT(sltSendUsbData(char*, int)), Qt::DirectConnection);
         connect(m_analysis, SIGNAL(sigSendUsbData(char*, int)), m_usb[i], SLOT(sltSendUsbData(char*, int)), Qt::DirectConnection);
         connect(m_analysis, SIGNAL(sigSetPackLen(int)), m_usb[i], SLOT(setPackLen(int)));
         connect(m_analysis, SIGNAL(sigClearUDPData()),  m_usb[i], SLOT(clearStatistics()));
    }
#endif

//     connect(m_buffer, SIGNAL(sigDataReady(uint)), m_process, SLOT(sltStartProcess(uint)));
     connect(m_process, SIGNAL(sigProcessFinished(int)), this, SLOT(sltProcessFinished(int)));
     connect(this, SIGNAL(sigSaveRaw(int, int, bool)), m_operate, SLOT(sltSaveRaw(int, int, bool)));
     connect(m_operate, SIGNAL(sigOpModelUpgradeOk(short)), m_process, SLOT(sltResetModel(short)));
     connect(m_operate, SIGNAL(sigOpLookupOK()), m_analysis, SLOT(sltLookupOk()));
     connect(m_analysis, SIGNAL(sigModelMode(short)), m_process, SLOT(sltResetModel(short)));
     connect(m_analysis, SIGNAL(sigDelModel(short)),  m_process, SLOT(sltDelModel(short)));
     connect(m_analysis, SIGNAL(sigStartFeeder()), this, SLOT(sltStartFeeder()));
     connect(m_analysis, SIGNAL(sigResetChannel()),   m_process, SLOT(sltResetPxOfEj()));
     connect(m_analysis, SIGNAL(sigExecOperate(int)), m_operate, SLOT(sltExecOperate(int)));
     connect(m_analysis, SIGNAL(sigResetThreshold()), m_process, SLOT(sltResetThreshold()));
     connect(m_analysis, SIGNAL(sigSimulate()),       m_process, SLOT(sltSimulate()));
     connect(m_analysis, SIGNAL(sigResetThreadQueue()),       g_predictThread, SLOT(resetQueue()));
     connect(m_analysis, SIGNAL(sigSetThreadRunStatus(bool)), g_predictThread, SLOT(setRunStatus(bool)));
     connect(g_predictThread, SIGNAL(sigDataReady(int)), m_process, SLOT(sltStartProcess(int)), Qt::BlockingQueuedConnection);
     connect(this, SIGNAL(sigStartImage()), m_process, SLOT(sltStartImage()));
     connect(this, SIGNAL(sigInitThread()), m_process, SLOT(sltInitSocket()));
     connect(this, SIGNAL(sigInitThread()), m_analysis, SLOT(sltInitSocket()));
     connect(this, SIGNAL(sigInitThread()), m_operate, SLOT(sltInitProcess()));

#ifdef Q_OS_UNIX
    qRegisterMetaType<cv::Mat>("cv::Mat");
    qRegisterMetaType<QVector<struMaterial>>("QVector<struMaterial>");
    connect(this, SIGNAL(sigSaveLabel(cv::Mat,QVector<struMaterial>)),
            m_operate, SLOT(sltSaveLabel(cv::Mat,QVector<struMaterial>)));
#endif

     emit sigInitThread();
}

/*!
 * \brief 保存温度信息
 * \return
 */
void Master::saveTemperature()
{
    QFile file("/sys/devices/virtual/thermal/thermal_zone0/temp");
    if (file.open(QIODevice::ReadOnly)) {
        QString temp = QString::fromUtf8(file.readAll());
        if (temp.toInt() > TEMP_THRESH) {
            gFlow.printInfo(temp, true);
        }
        file.close();
    }
}

/*!
 * \brief 定时器事件
 * \param event
 */
void Master::timerEvent(QTimerEvent *event)
{
    int nId = event->timerId();
    if (nId == m_nTimerLog) {   //! 记录日志
//        if (!gFlow.getLog().isEmpty()) {
            QFile file(LOG_FILE);
            if (file.size() > (10 * MAX_FILE_SIZE)) {
                file.remove();
            }
//            if (file.open(QIODevice::Append)) {
//                file.write(gFlow.getLog().toLatin1());
//                file.close();
//                gFlow.clearLog();
//            }
//        }
    } else if (nId == m_nTimerCheck) {  //! 检查目录占用空间
        if (gParams.nSaveType != SAVE_NONE) {
            //! 磁盘剩余空间小于2GB后不再保存图像
            if (gFlow.getDiskSpace() < (qint64)2*GBYTES) {
                gParams.bDiskIsFull = true;
            } else {
                gParams.bDiskIsFull = false;
            }
        }
    } else if (nId == m_nTimerTemp) {
        saveTemperature();  //! 保存温度信息
    }
}

/*!
 * \brief 槽：预测完成
 */
void Master::sltProcessFinished(int nSaveFlag)
{
    //! 保存有识别框的图
    if (gParams.nSaveType == SAVE_LABEL && !gParams.bDiskIsFull) {
        if(gParams.nModelOutputType[MODEL_FL] ==  MODEL_OUT_MAT){
            if(1 == nSaveFlag){
                emit sigSaveRaw(gParams.resolution, gParams.nImgHei, false);
            }else if(0 == nSaveFlag){
                gParams.bOpeFree = true;
            }
        }else{
            if(1 == nSaveFlag){
                for (int i = 0; i < gParams.nCamNum; i++) {
                    QVector<struMaterial > vMaterial = m_process->getMaterial(i);
                    if (vMaterial.size() > 0) {
#ifdef Q_OS_UNIX
//                        cv::Mat mat;
//                        m_process->arrayToMat(gBuffer.pSaveRawData[i], gParams.nImgHei, gParams.resolution, gParams.pixelDepth, mat);
//                        emit sigSaveLabel(mat, vMaterial);
#endif
                    }
                }
                gParams.bOpeFree = true;
            }else if(0 == nSaveFlag){
                gParams.bOpeFree = true;
            }
        }
    }

    //! 保存原始图像
    if (gParams.nSaveType == SAVE_RAW) {
        emit sigSaveRaw(gParams.resolution, gParams.nImgHei, true);
    }
}

/*!
 * \brief 槽：开启供料
 */
void Master::sltStartFeeder()
{
    if(!m_bTestPic){
        QString sPath = QString("%1png/").arg(HOME);
        gFlow.clearImage(sPath);
        sPath = QString("%1png2/").arg(HOME);
        gFlow.clearImage(sPath);
    }

    m_buffer->clear();
    m_badDataBuffer->clear();
#ifdef USB_TRANSFER
    usleep(1000);
    FILE* fp = nullptr;
    fp = popen("echo 80 > /proc/irq/$(cat /proc/interrupts | grep usb | awk -F ':' '{print $1}')/smp_affinity", "r");
    if (!fp) {
        printf("popen failed in set usb interrupts\n");
        return;
    }
    for (int i = 0; i < USB_DEVICE_NUM; i++) {
        m_usb[i]->clearStatistics();
    }
#elif defined UDP_TRANSFER
    for (int i = 0; i < PORT_NUM; i++) {
        m_udp[i]->clearStatistics();
    }
#endif

    gParams.nBdCurRowId = 1;
    gParams.bBdDataReady = false;

    if(!m_bTestPic){
        g_predictThread->start();
        g_predictThread->setRunStatus(true);
    }else{
        gFlow.msleep(1000);
        emit sigStartImage();
    }
}

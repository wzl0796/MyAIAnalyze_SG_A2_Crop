/*!
 * \Copyright   Copyright (C) 2013 Hefei Meyer Optoelectronic Technology Inc.\n
 *              All rights reserved.
 * \file        mythread.h
 * \brief       子线程头文件
 * \date        2020.01.08
 */
#ifndef MYTHREAD_H
#define MYTHREAD_H

#include <QtCore>
#include <QTimer>
#include <QObject>
#include "myparams.h"
#include "myprocess.h"

/*!
 * \brief 物料识别线程
 */
class MyPredictThread : public QThread
{
    Q_OBJECT

public:
    MyPredictThread();
    ~MyPredictThread();

protected:
    void run(void);
    bool isPicNumEqual();       /*! 判断三张图序号是否一致 */

public slots:
    void resetQueue();          /*! 重置缓存队列 */
    void setRunStatus(bool);

signals:
    void sigDataReady(int);
//    void sigBufferFull();

private:
    char  pData[IMG_ROW_256*IMG_PIXEL_256*MAX_CAM*MAX_CAM]; /*! 图像缓存 */
    char  pInfraData[IMG_ROW_256*IMG_PIXEL_256*MAX_CAM*MAX_CAM];/*! 红外图像缓存 */

    uchar pCamData[MAX_CAM][SINGLE_IMG_SIZE];     /*! 图像缓存 */

    int   nDataIndex[MAX_CAM];                      /*! 当前数据索引 */
    int   nHandleIndex[MAX_CAM];                    /*! 当前数据索引 */
    bool  m_bRunning;
};

extern MyPredictThread *g_predictThread;
#endif // MYTHREAD_H

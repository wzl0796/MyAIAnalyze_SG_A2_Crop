#ifndef MYBUFFER_H
#define MYBUFFER_H

#include <QObject>
#include <QByteArray>
#include <QDateTime>
#include <QImage>
#include "myparams.h"
#include "myflow.h"

#define MAX_FAULT_TOLERANCE 2   //! 定义最大数据包容错数

/**
 * \enum 枚举缓存区
 */
enum {
    BUFFER_PING = 0,
    BUFFER_PONG,
    BUFFER_NUM
};

/*!
 * \brief 图像缓存类
 */
class MyBuffer : public QObject
{
    Q_OBJECT
public:
    explicit MyBuffer(QObject *parent = nullptr);
    ~MyBuffer();
    void clear(void);   /*! 清空操作 */
    void setDataType(bool bIsBadData);
signals:
    void sigDataReady(uint nRow);   /*! 信号：数据准备完毕 */

public slots:
    void onDataReceived(int nIdx, uint nRow);   /*! 槽：数据到达 */
    void onDataReceived_bd(int nIdx, uint nRow);   /*! 槽：数据到达 */

private:
    bool _dataIsReady(void);    /*! 判断数据是否准备完毕 */
    void _emitDataReady(bool bDataOk = true);   /*! 发送数据完成信号 */
    void _copyToData(int nDiff, int nIdx);      /*! 拷贝至缓存区 */
    int _getRowInterval(void);  /*! 获取行号间隔 */
    void _correctRowNum(uint nRow, int nIdx);   /*! 校正行号 */

    void _emitDataReady_bd(bool bDataOk = true);   /*! 发送数据完成信号 */
    void _copyToData_bd(int nDiff, int nIdx);      /*! 拷贝至缓存区 */
    int _getRowInterval_bd(void);  /*! 获取行号间隔 */
    void _correctRowNum_bd(uint nRow, int nIdx);   /*! 校正行号 */
private:
    int m_nBufIdx = BUFFER_PING;        /*! 数据索引 */
    char *m_pData[BUFFER_NUM][MAX_CAM]; /*! 实时数据缓存 */
    char *m_pDataRsv[MAX_CAM];          /*! 保留数据缓存 */
    QByteArray m_arrayFlag[BUFFER_NUM]; /*! 数据标志 */
    uint m_nRow = 1;    /*! 记录缓存起始行号 */
    uint m_nRow_bd = 1;    /*! 记录缓存起始行号 */
    bool m_bIsBad = false;

    int m_nLast = 0;
    int m_nMin = 255;
    int m_nMax = 0;
    int m_nTotal = 0;
    int m_nTimes = 0;
};

#endif // MYBUFFER_H

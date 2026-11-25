#ifndef MYFLOW_H
#define MYFLOW_H

#include <QObject>
#include <QDateTime>
#include <QCoreApplication>
#include <QByteArray>
#include <QDir>
#include <QFileInfoList>
#include <QImage>
#include <QStorageInfo>
#include "myparams.h"
#include <QtGui/private/qzipreader_p.h>
#include <QtGui/private/qzipwriter_p.h>

#define MAX_STRING  8192        //! 定义单次写入日志文件的最大字符数

/*!
 * \brief 全局流程类
 */
class MyFlow
{
public:
    MyFlow();

    uint crcFPGA(char *pData, int nLen);    /*! CRC校验 */
    void msleep(int msecs);     /*! 休眠函数 */
    void printInfo(QString str, bool bNecessary = false);   /*! 打印信息 */
    void saveInfo(QString str); /*! 保存信息-测试使用 */
    QString getLog(void) {return m_strLog;} /*! 获取日志 */
    void clearLog(void) {m_strLog.clear();} /*! 清空日志 */
    QByteArray packetData(int nModuleType, int nModuleAddr, int nCmd, QByteArray data);   /*! 数据打包，对应协议K类包 */
    QByteArray packetUpgradeData(int nModuleType, int nModuleAddr, int nCmd, int nCount, QByteArray data);
    qint64 getDiskSpace(void);  /*! 获取磁盘空间 */
    QString getCmd(QString cmd);/*! 获取命令-用于兼容多平台 */
    void createLabelImgDir(void);   /*! 创建标记图像目录 */
    QStringList getModelLabelInfo();
    bool _zipReader(QString sFile, QString sDir);
    bool _zipWiter(QString sZipPath, QString sDir);
    void clearImage(const QString);             /*! 删除图像 */

private:
    QString m_strLog;
};

extern MyFlow gFlow;

#endif // MYFLOW_H

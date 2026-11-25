#include "myflow.h"

MyFlow gFlow;

/*!
 * \brief 全局流程类
 */
MyFlow::MyFlow()
{

}

/*!
 * \brief CRC校验
 * \param pData
 * \param nLen
 * \return
 */
uint MyFlow::crcFPGA(char *pData, int nLen)
{
    uchar j;
    uint nCrc = 0;
    while (nLen--) {
        for (j = 0x80; j != 0; j >>= 1) {
            if ((nCrc&0x8000) != 0) {
                nCrc <<= 1;
                nCrc ^= 0x1021;
            } else {
                nCrc <<= 1;
            }
            if ((*pData&j) != 0) {
                nCrc ^= 0x1021;
            }
        }
        pData++;
    }
    return nCrc;
}

/*!
 * \brief 休眠函数
 * \param msecs
 */
void MyFlow::msleep(int msecs)
{
    QDateTime dieTime = QDateTime::currentDateTime().addMSecs(msecs);
    while (QDateTime::currentDateTime() < dieTime) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
    }
}

/*!
 * \brief 打印信息
 * \param str
 * \param bNecessary
 */
void MyFlow::printInfo(QString str, bool bNecessary)
{
    QString strLog = QString("%1: %2").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss")).arg(str);
    qDebug("%s", strLog.toLatin1().data());

    //! 记录至日志中
    if (bNecessary || m_strLog.size() < MAX_STRING) {
        m_strLog += strLog + "\r\n";
    }
}

/*!
 * \brief 保存信息-测试使用
 * \param str
 */
void MyFlow::saveInfo(QString str)
{
    QString strLog = QString("%1: %2").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss")).arg(str);
    qDebug("%s", strLog.toLatin1().data());

    QFile file(LOG_FILE);
    if (file.open(QIODevice::Append)) {
        strLog += "\r\n";
        file.write(strLog.toLatin1());
        file.close();
    }
}

/*!
 * \brief 数据打包，对应协议K类包
 * \param nModuleType：模块类型
 * \param nModuleAddr：模块地址
 * \param nCmd：命令编码
 * \param data：数据
 * \return 打包数据
 */
QByteArray MyFlow::packetData(int nModuleType, int nModuleAddr, int nCmd, QByteArray data)
{
    QByteArray pkt;
    int nDataLen = data.size();
    pkt.resize(nDataLen + 16);
    pkt.fill(0);

    pkt[0] = 0xAA;
    pkt[1] = 0xAA;
    pkt[2] = 0xAA;
    pkt[3] = 0xAA;
    pkt[6] = nModuleType;
    pkt[7] = nModuleAddr;
    pkt[8] = nCmd/256;
    pkt[9] = nCmd%256;
    pkt[10] = nDataLen/256;
    pkt[11] = nDataLen%256;
    for (int i = 0; i < nDataLen; i++) {
        pkt[12 + i] = data[i];
    }

    uint nCrc = gFlow.crcFPGA(pkt.data() + 4, nDataLen + 8);

    pkt[nDataLen + 12] = nCrc/256;
    pkt[nDataLen + 13] = nCrc%256;
    pkt[nDataLen + 14] = 0x55;
    pkt[nDataLen + 15] = 0x55;
    return pkt;
}

QByteArray MyFlow::packetUpgradeData(int nModuleType, int nModuleAddr, int nCmd, int nCount, QByteArray data)
{
    QByteArray pkt;
    int datalen = data.size();
    pkt.resize(datalen + 14);
    pkt.fill(0);
    pkt[0] = 0xF0;
    pkt[1] = 0xA5;
    pkt[4] = nModuleType;
    pkt[5] = nModuleAddr;
    pkt[6] = nCmd/256;
    pkt[7] = nCmd%256;
    pkt[8] = nCount/256;
    pkt[9] = nCount%256;
    for(int i=0; i<datalen; i++){
        pkt[10+i] = data[i];
    }

    uint nCrc = gFlow.crcFPGA(pkt.data()+2, datalen+8);
    pkt[datalen + 12] = nCrc/256;
    pkt[datalen + 13] = nCrc%256;
    pkt[datalen + 14] = 0xFF;
    pkt[datalen + 15] = 0xFF;
    return pkt;
}

/*!
 * \brief 获取磁盘空间
 * \return
 */
qint64 MyFlow::getDiskSpace()
{
    QStorageInfo diskInfo;
    diskInfo.setPath(IMG_DIR);
    diskInfo.refresh();
    return diskInfo.bytesAvailable();
}

/*!
 * \brief 获取命令-用于兼容多平台
 * \param cmd
 * \return
 */
QString MyFlow::getCmd(QString cmd)
{
#ifdef QUECTEL
    return cmd;
#endif

#ifndef ROCKCHIP
    return QString("sudo %1").arg(cmd);
#else
    return cmd;
#endif
}

/*!
 * \brief 创建标记图像目录
 */
void MyFlow::createLabelImgDir()
{
    QString strDir = QString("%1%2").arg(IMG_DIR).arg(QDateTime::currentDateTime().toString("yyyyMMdd"));
    if (!QDir(strDir).exists()) {
        QDir dir;
        if (dir.mkpath(strDir)) {
            gParams.strDirLabelImg = strDir;
        } else {
            qDebug("[ERR]: Failed to create directory for saving label image!");

        }
    }
}

/*!
 * \brief Get model label info
 */
QStringList MyFlow::getModelLabelInfo()
{
    QStringList  strLst;
    strLst.clear();
    QString fileName;
    fileName = QString("%1Model%2/").arg(CNF_DIR).arg(gParams.struModeInfos.id);

#ifdef ROCKCHIP
    fileName += QString("labels.rlabel");
    DECRYPT encrypt_model;
    std::string content = encrypt_model.decrypt_label(fileName.toLocal8Bit().constData());
    QString str = QString("%1").arg(content.data()).trimmed();
#else
    fileName += QString("labels");
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        printf("fail to read labels!\n");
        fflush(0);
        return strLst;
    }

    QTextStream in(&file);
    QString str = in.readAll().trimmed();
    file.close();
#endif

    strLst = str.split(" ");
    return strLst;
}

/*!
 * \brief 解压缩文件
 * \param sFile：压缩包
 * \param sDir：解压缩路径
 * \return
 */
bool MyFlow::_zipReader(QString sFile, QString sDir)
{
    QDir dir(sDir);
    if (!dir.exists()) {
        dir.mkpath(sDir);
    }
    QZipReader reader(sFile);
    return reader.extractAll(sDir);
}

/*!
 * \brief 压缩文件
 * \param sFile：压缩包
 * \param sDir：压缩路径
 * \return
 */
bool MyFlow::_zipWiter(QString sZipPath, QString sDir)
{
    QDir dir(sDir);
    if (!dir.exists()) {
        return false;
    }
    QFileInfoList picList = dir.entryInfoList(QStringList()<<"*.png"<<"*.bmp");
    QZipWriter *zipWriter = new QZipWriter(sZipPath);

    foreach (QFileInfo fileInfo, picList) {
        QFile file(fileInfo.filePath());
        if(!file.exists())
            continue;
        file.open(QIODevice::ReadOnly);
        zipWriter->addFile(fileInfo.fileName(), file.readAll());
        file.close();
    }
    zipWriter->close();
    if(zipWriter != nullptr){
        delete zipWriter;
        zipWriter = nullptr;
    }
    return true;
}

void MyFlow::clearImage(const QString path)
{
    QDir dir(path);
    QFileInfoList list = dir.entryInfoList(QDir::Files);
    foreach (QFileInfo info, list) {
        QFile file(info.absoluteFilePath());
        file.remove();
    }
}

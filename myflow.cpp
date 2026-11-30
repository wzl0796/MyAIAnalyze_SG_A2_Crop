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

/*!
 * \brief 根据Json文件路径读取文件并获取多个key对应的value
 * \param filePath Json文件路径
 * \param keys 需要查询的key列表
 * \param outValues 传出的key-value映射表
 * \return 是否成功读取并解析文件
 */
bool MyFlow::getJsonValues(const QString &filePath, const QStringList &keys, QMap<QString, QString> &outValues)
{
    outValues.clear();

    QFile file(filePath);
    if (!file.exists()) {
        printInfo(QString("[ERR]: Json file does not exist: %1").arg(filePath));
        return false;
    }

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        printInfo(QString("[ERR]: Failed to open json file: %1").arg(filePath));
        return false;
    }

    QByteArray data = file.readAll();
    file.close();

    try {
        json jsonObj = json::parse(data.constData());
        if (!jsonObj.is_object()) {
            printInfo(QString("[ERR]: Root of json is not an object: %1").arg(filePath));
            return false;
        }

        for (const QString &key : keys) {
            std::string stdKey = key.toStdString();
            if (jsonObj.contains(stdKey)) {
                const auto &val = jsonObj[stdKey];
                if (val.is_string()) {
                    outValues[key] = QString::fromStdString(val.get<std::string>());
                } else {
                    outValues[key] = QString::fromStdString(val.dump());
                }
            } else {
                printInfo(QString("[WARN]: Key '%1' not found in %2").arg(key).arg(filePath));
            }
        }
    } catch (const json::exception &e) {
        printInfo(QString("[ERR]: Failed to parse json file: %1, error: %2").arg(filePath).arg(e.what()));
        return false;
    } catch (...) {
        printInfo(QString("[ERR]: Unknown exception while parsing json file: %1").arg(filePath));
        return false;
    }

    return true;
}

/*!
 * \brief 根据Json文件路径读取文件并获取多个key对应的value（重载版本，直接返回Map）
 * \param filePath Json文件路径
 * \param keys 需要查询的key列表
 * \return key-value映射表
 */
QMap<QString, QString> MyFlow::getJsonValues(const QString &filePath, const QStringList &keys)
{
    QMap<QString, QString> outValues;
    getJsonValues(filePath, keys, outValues);
    return outValues;
}

/*!
 * \brief 根据Json文件路径读取文件并获取多个key对应的value（传出为json对象）
 * \param filePath Json文件路径
 * \param keys 需要查询的key列表
 * \param outJson 传出的json对象
 * \return 是否成功读取并解析文件
 */
bool MyFlow::getJsonValues(const QString &filePath, const QStringList &keys, json &outJson)
{
    outJson = json::object();

    QFile file(filePath);
    if (!file.exists()) {
        printInfo(QString("[ERR]: Json file does not exist: %1").arg(filePath));
        return false;
    }

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        printInfo(QString("[ERR]: Failed to open json file: %1").arg(filePath));
        return false;
    }

    QByteArray data = file.readAll();
    file.close();

    try {
        json jsonObj = json::parse(data.constData());
        if (!jsonObj.is_object()) {
            printInfo(QString("[ERR]: Root of json is not an object: %1").arg(filePath));
            return false;
        }

        for (const QString &key : keys) {
            std::string stdKey = key.toStdString();
            if (jsonObj.contains(stdKey)) {
                outJson[stdKey] = jsonObj[stdKey];
            } else {
                printInfo(QString("[WARN]: Key '%1' not found in %2").arg(key).arg(filePath));
            }
        }
    } catch (const json::exception &e) {
        printInfo(QString("[ERR]: Failed to parse json file: %1, error: %2").arg(filePath).arg(e.what()));
        return false;
    } catch (...) {
        printInfo(QString("[ERR]: Unknown exception while parsing json file: %1").arg(filePath));
        return false;
    }

    return true;
}

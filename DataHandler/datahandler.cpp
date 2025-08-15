#include "datahandler.h"

#include <QCoreApplication>
#include <QDir>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>

DataHandler * DataHandler::m_dataHandler = nullptr;

DataHandler::DataHandler(QObject *parent)
    : QObject{parent}
{

}

DataHandler *DataHandler::getInstance()
{
    if(!m_dataHandler)
    {
        m_dataHandler = new DataHandler();
    }

    return m_dataHandler;
}

//解析配置文件
bool DataHandler::parseDevicesConfig()
{
    m_deviceMap.clear();
    m_statusMap.clear();
    m_zlgCanIp.clear();

    //获取可执行文件所在的目录
    QString exePath = QCoreApplication::applicationDirPath();

    QString configFile = QDir(exePath).filePath("device_config.json");

    QFile file(configFile);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        qWarning() << "配置文件打开失败：" << configFile;
        return false;
    }

    QByteArray jsonData = file.readAll();
    file.close();

    QJsonDocument jsonDoc = QJsonDocument::fromJson(jsonData);
    if (jsonDoc.isNull())
    {
        qWarning() << "解析配置文件失败";
        return false;
    }

    QJsonObject rootObj = jsonDoc.object();

    QJsonArray devices = rootObj["devices"].toArray();
    for(const QJsonValue& deviceVal : devices)
    {
        QJsonObject deviceObj = deviceVal.toObject();
        int type = deviceObj["type"].toInt();
        int can_id = deviceObj["can_id"].toInt();

        //构建设备类型图
        m_deviceMap.insert(can_id, type);

        //构建设备连接状态图
        m_statusMap.insert(can_id, false);
    }

    m_zlgCanIp = rootObj["zlg_can_ip"].toString();
    m_port = rootObj["http_port"].toString().toUShort();

    return true;
}

//根据can id返回设备类型
int DataHandler::getDeviceTypeById(int id)
{
    int type = -1;

    if(m_deviceMap.contains(id))
    {
        type = m_deviceMap.value(id);
    }
    else
    {
        qWarning() << "设备：" << id << "不存在";
    }

    return type;
}

QString DataHandler::zlgCanIp() const
{
    return m_zlgCanIp;
}

bool DataHandler::getCanOpenStatus(int can_id)
{
    if(!m_statusMap.contains(can_id))
    {
        qWarning() << "状态图中找不到此设备id：" << can_id;
        return false;
    }

    return m_statusMap[can_id];
}

void DataHandler::setCanOpenStatus(int can_id, bool newCanOpenStatus)
{
    if(!m_statusMap.contains(can_id))
    {
        qWarning() << "状态图中找不到此设备id：" << can_id;
        return;
    }

    m_statusMap[can_id] = newCanOpenStatus;
}

quint16 DataHandler::port() const
{
    return m_port;
}

QMap<int, int> DataHandler::deviceMap() const
{
    return m_deviceMap;
}

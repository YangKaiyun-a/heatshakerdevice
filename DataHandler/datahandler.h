#ifndef DATAHANDLER_H
#define DATAHANDLER_H

#include <QObject>
#include <QMap>

class DataHandler : public QObject
{
    Q_OBJECT
public:
    explicit DataHandler(QObject *parent = nullptr);
    static DataHandler *getInstance();
    bool parseDevicesConfig();                          ///< 解析配置文件
    int getDeviceTypeById(int id);                      ///< 根据can id返回设备类型

    QMap<int, int> deviceMap() const;
    QString zlgCanIp() const;

    bool getCanOpenStatus(int can_id);
    void setCanOpenStatus(int can_id, bool newCanOpenStatus);

    quint16 port() const;

private:
    static DataHandler *m_dataHandler;
    QMap<int, int> m_deviceMap;                         ///< 存储每个设备的can id与其类型，0：常温振荡模块，1：加热振荡模块
    QString m_zlgCanIp;                                 ///< 存储can盒ip
    QMap<int, bool> m_statusMap;                        ///< 记录每个模块can是否连接成功
    quint16 m_port = 0;                                 ///< http端口
};

#endif // DATAHANDLER_H

#include "log/logmanager.h"
#include "DataHandler/datahandler.h"
#include "Executor/canopenserver.h"
#include "Http/HttpServerHandler.h"

#include <QCoreApplication>
#include <QTimer>


int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    //初始化日志
    LogManager::getInstance();

    //获取配置文件
    if(!DataHandler::getInstance()->parseDevicesConfig())
    {
        qWarning() << "获取配置文件失败";
    }

    QTimer canOpenTimer;
    QObject::connect(&canOpenTimer, &QTimer::timeout, [&]() {
        if(CanOpenServer::instance()->CanopenInit())
        {
            qDebug() << "canOpen服务启动成功！";
            canOpenTimer.stop();
        }
        else
        {
            qWarning() << "canOpen服务启动失败，正在重试...";
        }
    });

    canOpenTimer.start(1000);

    //启动Http服务
    quint16 port = DataHandler::getInstance()->port();
    HttpServerHandler httpServer(port);

    return a.exec();
}

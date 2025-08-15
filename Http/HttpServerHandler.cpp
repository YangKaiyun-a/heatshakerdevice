#include "HttpServerHandler.h"
#include "../Executor/executor.h"
#include "../Executor/datadef.h"

#include <QHttpServerResponse>
#include <QHttpServerRequest>




HttpServerHandler::HttpServerHandler(quint16 port, QObject *parent): QObject(parent), m_port(port)
{
    if(!m_threadPool)
    {
        m_threadPool = new QThreadPool(this);
        m_threadPool->setMaxThreadCount(10);
    }

    if(!m_httpServer.listen(QHostAddress::Any, m_port))
    {
        qWarning() << "http 服务端口" << m_port << "监听失败";
    }
    qDebug() << "启动http服务，端口：" << m_port;

    setUpRoutes();
}

void HttpServerHandler::setUpRoutes()
{
    // 初始化 0x2800
    m_httpServer.route("/device/init", QHttpServerRequest::Method::Post, [this](const QHttpServerRequest &request, QHttpServerResponder &&responder) {
        handleRequest(request, std::move(responder), "init");
    });

    // 开始加热 0x2815
    m_httpServer.route("/device/heating_start", QHttpServerRequest::Method::Post, [this](const QHttpServerRequest &request, QHttpServerResponder &&responder) {
        handleRequest(request, std::move(responder), "heating_start");
    });

    // 停止加热 0x2816
    m_httpServer.route("/device/heating_stop", QHttpServerRequest::Method::Post, [this](const QHttpServerRequest &request, QHttpServerResponder &&responder) {
        handleRequest(request, std::move(responder), "heating_stop");
    });

    // 开启振荡 0x2817
    m_httpServer.route("/device/shaking_start", QHttpServerRequest::Method::Post, [this](const QHttpServerRequest &request, QHttpServerResponder &&responder) {
        handleRequest(request, std::move(responder), "shaking_start");
    });

    // 停止振荡 0x2818
    m_httpServer.route("/device/shaking_stop", QHttpServerRequest::Method::Post, [this](const QHttpServerRequest &request, QHttpServerResponder &&responder) {
        handleRequest(request, std::move(responder), "shaking_stop");
    });

    // 获取温度和状态 0x280C
    m_httpServer.route("/device/get_status", QHttpServerRequest::Method::Post, [this](const QHttpServerRequest &request, QHttpServerResponder &&responder) {
        handleRequest(request, std::move(responder), "get_status");
    });
}

//处理http请求
void HttpServerHandler::handleRequest(const QHttpServerRequest &request, QHttpServerResponder responder, const QString &action)
{
    auto responderPtr = std::make_shared<QHttpServerResponder>(std::move(responder));

    if(!m_threadPool)
    {
        qWarning() << "线程池不存在";
        return;
    }

    // 启动新线程处理请求，但在主线程中发送响应
    QtConcurrent::run(m_threadPool, [this, &request, responderPtr, action]() {
        QJsonObject response = processRequest(request, action);

        // 将发送响应的操作放到主线程中
        QMetaObject::invokeMethod(this, [responderPtr, response]() {
            responderPtr->write(QJsonDocument(response).toJson(QJsonDocument::Compact), "application/json");
        });
    });
}


/* http消息请求格式
 *
 *  {
 *      "can_id": 1,                ///< 设备名称
 *      "temperature":75,           ///< 目标温度
 *  }
 *
 *  {
 *      "can_id": 1,                ///< 设备名称
 *      "speed": 1200               ///< 转速（正数：顺时针，负数：逆时针）
 *  }
 *
*/


/* http接口返回格式
 *
 *  {
 *      "HttpErr":
 *      {
 *          "IsError": true,
 *          "ErrorCode": 1
 *      },
 *      "Data": {
 *          "can_id": 1,
 *          "temperature": 75.5,
 *          "status": 1
 *      },
 *      "Des":
 *      {
 *          "BeginTime": 1609459200,
 *          "EndTime": 1612137600,
 *          "ServerName": "Server1"
 *      }
 *  }
*/

//进一步处理http请求
QJsonObject HttpServerHandler::processRequest(const QHttpServerRequest &request, const QString &action)
{
    QJsonObject response;
    QJsonObject httpErr;
    QJsonObject des;
    QJsonObject data;

    int32_t currentTemperature = -1;
    int32_t currentStatus = -1;

    qDebug() << "接收到请求：" << action;

    // 设置 ServerName
    des["ServerName"] = action;

    if(request.method() == QHttpServerRequest::Method::Post)
    {
        int can_id = -1;        //设备名称
        float param = -1;       //运行参数，目标温度或者转速
        int resCode = -1;       //指令执行结果

        QByteArray requestBody = request.body();
        QJsonParseError jsonError;
        QJsonDocument doc = QJsonDocument::fromJson(requestBody, &jsonError);

        qDebug() << "received body: " << doc;

        //解析json失败
        if(jsonError.error != QJsonParseError::NoError)
        {
            httpErr["IsError"] = true;
            httpErr["ErrorCode"] = GLOBAL_ENUM::Execute_Result::PARSE_DATA_FAILED;
            response["HttpError"] = httpErr;
            response["Des"] = des;
            response["Data"] = data;
            return response;
        }

        QJsonObject jsonData = doc.object();
        can_id = jsonData["can_id"].toInt();                //设备id
        data["can_id"] = can_id;

        if(jsonData.contains("temperature"))
        {
            param = jsonData["temperature"].toDouble();     //目标温度
        }
        else if(jsonData.contains("speed"))
        {
            param = jsonData["speed"].toDouble();           //转速（正数：顺时针，负数：逆时针）
        }


        QJsonObject localDes = des;
        localDes["BeginTime"] = QDateTime::currentSecsSinceEpoch();

        //执行指令
        Executor executor(can_id, action, param);

        if(action == "get_status")
        {
            resCode = executor.executorCode(currentTemperature, currentStatus);
        }
        else
        {
            resCode = executor.executorCode();
        }

        if (resCode != 0)
        {
            //执行失败
            httpErr["IsError"] = true;
            httpErr["ErrorCode"] = resCode;
        }
        else
        {
            //执行成功
            httpErr["IsError"] = false;
            httpErr["ErrorCode"] = GLOBAL_ENUM::Execute_Result::SUCCESS;
        }

        localDes["EndTime"] = QDateTime::currentSecsSinceEpoch();
        response["HttpErr"] = httpErr;
        response["Des"] = localDes;
        data["temperature"] = currentTemperature / 1000.0;
        data["status"] = currentStatus;
        response["Data"] = data;
    }
    else
    {
        httpErr["IsError"] = true;
        httpErr["ErrorCode"] = "Invalid request.";
        response["HttpError"] = httpErr;
        response["Des"] = des;
        response["Data"] = data;
    }

    return response;
}

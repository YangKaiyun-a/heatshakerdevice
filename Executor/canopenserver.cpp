#include "canopenserver.h"
#include "acturator.h"
#include "waiting_list.h"
#include "executorfactory.h"
#include "../DataHandler/datahandler.h"


#include <QThread>


CanOpenServer* CanOpenServer::m_canOpenServer = nullptr;

//存储每个索引的状态
const QVector<CanOpenServer::reg_s> CanOpenServer::regs = {
    {0x2800, 0x02}, {0x2801, 0x02}, {0x2802, 0x02},
    {0x2803, 0x02}, {0x2804, 0x02}, {0x2805, 0x02},
    {0x2806, 0x02}, {0x2807, 0x02}, {0x2808, 0x02},
    {0x2809, 0x02}, {0x280A, 0x02}, {0x280B, 0x02},
    {0x280C, 0x02}, {0x280D, 0x02}, {0x280E, 0x02},
    {0x280F, 0x02}, {0x2810, 0x02}, {0x2811, 0x02},
    {0x2812, 0x02}, {0x2813, 0x02}, {0x2814, 0x02},
    {0x2815, 0x02}, {0x2816, 0x02}, {0x2817, 0x02},
    {0x2818, 0x02}, {0x5F01, 0x02}
};

//添加对warning的监视
// const QVector<CanOpenServer::reg_s> CanOpenServer::warning_regs = {
//     {0x2600, 0x05}, {0x2600, 0x03}
// };

CanOpenServer::CanOpenServer(QObject *parent): QObject(parent)
{

}

CanOpenServer *CanOpenServer::instance()
{
    if(!m_canOpenServer)
    {
        m_canOpenServer = new CanOpenServer();
    }

    return m_canOpenServer;
}

//初始化canOpen服务
bool CanOpenServer::CanopenInit()
{
    TimerInit();
    InitSdoClients();

    QString zlg_can_ip = DataHandler::getInstance()->zlgCanIp();

    QByteArray ba = zlg_can_ip.toLocal8Bit();
    char *busname = ba.data();

    board.busname = busname;

    qDebug() << "board.busname: " << board.busname;

    if(canOpen(&board, &eds_master_Data) == 0)
    {
        //打开Can服务失败
        return false;
    }

    //启动定时器
    eds_master_Data.heartbeatError = OnHeartbeatError;
    eds_master_Data.post_SlaveBootup = OnSlaveBootup;
    RegCallbacks(&eds_master_Data);
    StartTimerLoop(NULL);
    QThread::sleep(1);

    setNodeId(&eds_master_Data, 0x01);
    setState(&eds_master_Data, Initialisation);

    //打开Can服务成功
    qDebug() << "连接can盒成功";
    return true;
}

void CanOpenServer::InitSdoClients()
{
    UNS32 errcode;
    ODCallback_t *callbacks = NULL;

    int index = 0;
    QMap<int, int> deviceMap = DataHandler::getInstance()->deviceMap();

    for(auto it = deviceMap.begin(); it != deviceMap.end(); ++it)
    {
        int can_id = it.key();

        // 初始化SDO客户端，scanIndexOD的作用是在对象字典_Data中找到目标索引值
        const indextable *entry = scanIndexOD(&eds_master_Data, index + 0x1280, &errcode, &callbacks);

        subindex *subentry = entry->pSubindex;
        *(UNS32 *)subentry[1].pObject = 0x600 + can_id;      //0x01的值
        *(UNS32 *)subentry[2].pObject = 0x580 + can_id;      //0x02的值
        *(UNS8 *)subentry[3].pObject = can_id;               //0x03的值

        entry = scanIndexOD(&eds_master_Data, 0x1016, &errcode, &callbacks);
        subentry = entry->pSubindex;
        *(UNS32 *)subentry[index + 1].pObject = can_id << 16 | 20000;    //依次写0x1016每个子索引的值
        index++;

        qDebug() << "设备类型:" << (it.value() == 0 ? "常温振荡" : "加热振荡") << ", can id:" << can_id;
    }
}

void CanOpenServer::OnHeartbeatError(CO_Data *d, uint8_t heartbeatID)
{
    std::thread t(ProcessEvents, (int)heartbeatID, 0);
    t.detach();
}

void CanOpenServer::OnSlaveBootup(CO_Data *d, uint8_t nodeId)
{
    std::thread t(ProcessEvents, (int)nodeId, 1);
    t.detach();
}

void CanOpenServer::ProcessEvents(int canID, int event)
{
    Actuator act(canID, 0x1017);
    if (event == 1)
    {
        //设备在线，写入心跳时间
        QThread::msleep(canID * 60);
        UNS16 time = 1000;
        act.writeSDO(0x1017, 0x00, uint16, &time, sizeof(time));

        qDebug() << "设备id: " << canID << "连接";
        DataHandler::getInstance()->setCanOpenStatus(canID, true);
    }
    else
    {
        //读取状态，如果读取失败，则认为真的离线
        uint32_t status;
        if (act.readSDO(0x1000, 0x00, uint32, sizeof(status), &status) != 0)
        {
            //设备断开连接
            qWarning() << "设备id: " << canID << "断开连接";
            DataHandler::getInstance()->setCanOpenStatus(canID, false);
        }
        else
        {
            QThread::msleep(200);  //延迟; //加一个延时，避免信号量阻塞未取到值
        }
    }
}

void CanOpenServer::RegCallbacks(CO_Data* d)
{
    //通过回调函数监控每个动作的上报信息
    for(auto i:regs)
    {
        RegisterSetODentryCallBack(d, i.index, i.sub_index, callback);
    }

    //通过回调函数监控故障信息
    // for(auto j:warning_regs)
    // {
    //     RegisterSetODentryCallBack(d, j.index, j.sub_index, warning_callback);
    // }
}

UNS32 CanOpenServer::callback(CO_Data *d, const indextable *table, UNS8 bSubindex)
{
    int32_t *p = (int32_t *)table->pSubindex[bSubindex].pObject;
    int16_t can_id = (*p) >> 16;
    int16_t data = (*p) & 0xffff;

    qDebug()<< "Received (index: " << QString::number(table->index, 16) << ", subindex: " <<QString::number((int)bSubindex, 16) << "):" << *p << "," << data;

    auto item = find_item2(can_id, table->index, bSubindex);
    if (item != nullptr)
    {
        item->result = data;
        item->sem->release();
    }

    return 0;
}

UNS32 CanOpenServer::warning_callback(CO_Data *d, const indextable *table, UNS8 bSubindex)
{
    // int32_t *p = (int32_t *) table->pSubindex[bSubindex].pObject;
    // int16_t can_id = (*p) >> 16;
    // int16_t data = (*p) & 0xffff;

    // AlarmMessage msg;

    // //取subindex的值，根据subindex不同值返回不同信息
    // switch((int) bSubindex)
    // {
    //     case 3:
    //     {
    //         if(data == 1)
    //         {

    //         }

    //         if(data == 2)
    //         {

    //         }

    //         break;
    //     }
    //     case 5:
    //     {
    //         if(data == 2)
    //         {

    //         }

    //         if(data == 3)
    //         {

    //         }

    //         if(data == 4)
    //         {

    //         }
    //         break;
    //     }
    // }
}





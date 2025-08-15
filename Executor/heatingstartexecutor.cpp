#include "heatingstartexecutor.h"
#include "acturator.h"
#include "../DataHandler/datahandler.h"

#include <QDebug>

HeatingStartExecutor::HeatingStartExecutor(int can_id, const QString &action)
    : ExecutorWrapper(can_id, action)
{
    this->index = 0x2815;
    this->control = 0x01;
    this->status = 0x02;
}

//执行成功返回0
GLOBAL_ENUM::Execute_Result HeatingStartExecutor::run(float param)
{
    //判断can是否已连接
    if(DataHandler::getInstance()->getCanOpenStatus(can_id) == -1)
    {
        qWarning() << "设备id: " << can_id << "执行失败，can通信未连接成功";
        return GLOBAL_ENUM::Execute_Result::CAN_DISCONNECTED;
    }

    //判断是否为加热振荡模块
    if(DataHandler::getInstance()->getDeviceTypeById(can_id) == 0)
    {
        qDebug() << "启动加热失败，该模块" << can_id << "不具备加热功能";
        return GLOBAL_ENUM::Execute_Result::CANNOT_HEATING;
    }

    //判断上一条指令是否执行结束
    if (this->in_process())
    {
        qDebug() << "设备id: " << can_id << "设备忙";
        return GLOBAL_ENUM::Execute_Result::BUSY;
    }

    this->set_processing();

    //先检查是否已经在加热
    int32_t heatingStatus = -1;
    if(getHeatingStatus(heatingStatus) == 0)
    {
        qDebug() << "heatingStatus: " << heatingStatus;

        if(heatingStatus == GLOBAL_ENUM::Module_Status::UNKNOWN)
        {
            qDebug() << "设备id: " << can_id << "未初始化";
            this->set_finished();
            return GLOBAL_ENUM::Execute_Result::UNINIT;
        }

        qDebug() << "设备id: " << can_id << "即将开始加热";
    }
    else
    {
        qDebug() << "设备id: " << can_id << "获取加热状态失败";
        this->set_finished();
        return GLOBAL_ENUM::Execute_Result::ERROR;
    }

    //写入目标温度
    if(writeTargetTemperature(param) != 0)
    {
        qDebug() << "设备id: " << can_id << "写入目标温度失败";
        this->set_finished();
        return GLOBAL_ENUM::Execute_Result::ERROR;
    }

    //将 0x01 control 置为1
    uint32_t value = 1;
    Actuator acturator(can_id);
    if(acturator.writeSDO(this->index, this->control, uint32, &value, sizeof(uint32_t)) != 0)
    {
        this->set_finished();

        //下发失败
        return GLOBAL_ENUM::Execute_Result::ERROR;
    }

    m_sem.acquire();

    this->set_finished();

    return GLOBAL_ENUM::Execute_Result::SUCCESS;
}

//写入目标温度，执行成功返回0
int HeatingStartExecutor::writeTargetTemperature(float param)
{
    //温度*1000
    int targetTemperature = param * 1000;

    Actuator acturator(this->can_id, this->index);
    return acturator.writeSDO(this->index, 0x03, uint32, &targetTemperature, 4);
}

//是否处于加热
int HeatingStartExecutor::getHeatingStatus(int32_t &status)
{
    Actuator acturator(this->can_id, 0x280C);
    return acturator.readSDO(0x280C, 0x05, uint32, sizeof(status), &status);
}

#include "shakingstartexecutor.h"
#include "acturator.h"
#include "../DataHandler/datahandler.h"

#include <QDebug>

ShakingStartExecutor::ShakingStartExecutor(int can_id, const QString &action)
    : ExecutorWrapper(can_id, action)
{
    this->index = 0x2817;
    this->control = 0x01;
    this->status = 0x02;
}

//执行成功返回0
GLOBAL_ENUM::Execute_Result ShakingStartExecutor::run(float param)
{
    //判断can是否已连接
    if(!DataHandler::getInstance()->getCanOpenStatus(can_id))
    {
        qWarning() << "设备id: " << can_id << "执行失败，can通信未连接成功";
        return GLOBAL_ENUM::Execute_Result::CAN_DISCONNECTED;
    }

    //判断上一条指令是否执行结束
    if (this->in_process())
    {
        return GLOBAL_ENUM::Execute_Result::BUSY;
    }

    this->set_processing();

    //先检查是否已经在振荡
    int32_t shakingStatus = -1;
    if(getShakingStatus(shakingStatus) == 0)
    {
        qDebug() << "shakingStatus: " << shakingStatus;

        if(shakingStatus == GLOBAL_ENUM::Module_Status::UNKNOWN)
        {
            qDebug() << "设备id" << can_id << "未初始化";
            this->set_finished();
            return GLOBAL_ENUM::Execute_Result::UNINIT;
        }
        else if(shakingStatus != GLOBAL_ENUM::Module_Status::STOP)
        {
            qDebug() << "设备id" << can_id << "已在振荡";
            this->set_finished();
            return GLOBAL_ENUM::Execute_Result::SHAKE_STABLITY;
        }
    }
    else
    {
        qDebug() << "设备id: " << can_id << "获取振荡状态失败";
        this->set_finished();
        return GLOBAL_ENUM::Execute_Result::ERROR;
    }

    qDebug() << "设备id: " << can_id << "未处于振荡";

    //如果是加热振荡模块，则检查是否已达到加热稳定状态
    int32_t heatingStatus = -1;

    if(DataHandler::getInstance()->getDeviceTypeById(can_id) == 1)
    {
        if(getHeatingStatus(heatingStatus) == 0)
        {
            qDebug() << "heatingStatus: " << heatingStatus;

            if(heatingStatus == GLOBAL_ENUM::Module_Status::UNKNOWN)
            {
                qDebug() << "设备id: " << can_id << "未初始化";
                this->set_finished();
                return GLOBAL_ENUM::Execute_Result::UNINIT;
            }
            else if(heatingStatus != GLOBAL_ENUM::Module_Status::KEEP)
            {
                qDebug() << "设备id: " << can_id << "还未达到加热稳定状态，开启振荡失败";
                this->set_finished();
                return GLOBAL_ENUM::Execute_Result::HEAT_INSTABLITY;
            }
        }
        else
        {
            qDebug() << "设备id: " << can_id << "获取加热状态失败";
            this->set_finished();
            return GLOBAL_ENUM::Execute_Result::ERROR;
        }
    }

    qDebug() << "设备id: " << can_id << "即将开始振荡";

    //写入目标转速
    if(writeTargetSpeed(param) != 0)
    {
        qDebug() << "设备id: " << can_id << "写入目标转速失败";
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

//写入目标转速，执行成功返回0
int ShakingStartExecutor::writeTargetSpeed(float param)
{
    int speed = static_cast<int>(param);

    Actuator acturator(this->can_id, this->index);
    return acturator.writeSDO(this->index, 0x03, uint32, &speed, 4);
}

//获取振荡状态
int ShakingStartExecutor::getShakingStatus(int32_t &status)
{
    Actuator acturator(this->can_id, 0x2812);
    return acturator.readSDO(0x2812, 0x07, uint32, sizeof(status), &status);
}

//获取加热状态
int ShakingStartExecutor::getHeatingStatus(int32_t &status)
{
    Actuator acturator(this->can_id, 0x280C);
    return acturator.readSDO(0x280C, 0x05, uint32, sizeof(status), &status);
}

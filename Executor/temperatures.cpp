#include "temperatures.h"
#include "datadef.h"
#include "../DataHandler/datahandler.h"

#include <QDebug>

Temperatures::Temperatures(int can_id, const QString &action)
    : ExecutorWrapper(can_id, action)
{
    this->index = 0x280C;
    m_subindex_temperature = 0x04;
    m_subindex_heating_status = 0x05;
}

GLOBAL_ENUM::Execute_Result Temperatures::run(int32_t &temperature, int32_t &status)
{
    //判断can是否已连接
    if(!DataHandler::getInstance()->getCanOpenStatus(can_id))
    {
        qWarning() << "设备id: " << can_id << "执行失败，can通信未连接成功";
        return GLOBAL_ENUM::Execute_Result::CAN_DISCONNECTED;
    }

    //获取温度
    if(read_param(m_subindex_temperature, temperature) != 0)
    {
        //下发失败
        return GLOBAL_ENUM::Execute_Result::ERROR;
    }

    //获取状态
    if(read_param(m_subindex_heating_status, status) != 0)
    {
        //下发失败
        return GLOBAL_ENUM::Execute_Result::ERROR;
    }

    qDebug() << "获取到 can id：" << this->can_id << "的设备温度为：" << temperature / 1000.0 << "，状态为：" << status;

    return GLOBAL_ENUM::Execute_Result::SUCCESS;
}

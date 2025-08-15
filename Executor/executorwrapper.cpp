#include "executorwrapper.h"
#include "acturator.h"
#include "waiting_list.h"
#include "../DataHandler/datahandler.h"

#include <QDebug>

static bool is_running(int can_id, int index, int sub_index)
{
    return find_item2(can_id, index, sub_index) != nullptr;
}




bool ExecutorWrapper::in_process()
{
    return is_running(this->can_id, this->index, this->status);
}

// 添加等待项
void ExecutorWrapper::set_processing()
{
    wait_item item = {can_id, this->index, this->status, &(this->m_sem)};
    insert_wait_item(item);
}

//移除等待项
int ExecutorWrapper::set_finished()
{
    wait_item item = {this->can_id, this->index, this->status, &(this->m_sem)};
    remove_wait_item(item);

    return item.result;
}

//暂时没用
int ExecutorWrapper::wait_result()
{
    set_processing();
    m_sem.acquire();
    return set_finished();
}

//下发can指令
GLOBAL_ENUM::Execute_Result ExecutorWrapper::run(float args)
{
    Q_UNUSED(args);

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

    //检查设备是否已经初始化，初始化后会将振荡、加热索引中的status置为非0
    int32_t status = -1;
    if(getStatus(status) == 0)
    {
        qDebug() << "status: " << status;

        if(action != "init" && status == GLOBAL_ENUM::Module_Status::UNKNOWN)
        {
            qDebug() << "设备id: " << can_id << "未初始化";
            this->set_finished();
            return GLOBAL_ENUM::Execute_Result::UNINIT;
        }
    }

    //设为运行
    this->set_processing();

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

//获取温度、状态
GLOBAL_ENUM::Execute_Result ExecutorWrapper::run(int32_t &temperature, int32_t &status)
{
    //在Temperatures中重写
    Q_UNUSED(temperature);
    Q_UNUSED(status);
}

int ExecutorWrapper::write_param(int subIndex, int32_t value)
{
    int ret = 0;
    if (this->in_process())
    {
        return -EBUSY;
    }

    Actuator acturator(can_id, this->index);

    this->set_processing();

    if (acturator.writeSDO(this->index, subIndex, uint32, &value, sizeof(value)) != 0)
    {
        this->set_finished();
        return -EFAULT;
    }

    ret = acturator.setRunning();

    if(ret == 0)
    {
        m_sem.acquire();
        return set_finished();
    }

    return set_finished();
}

//读取参数，通过引用返回参数
int ExecutorWrapper::read_param(int subIndex, int32_t &value)
{
    Actuator acturator(can_id, this->index);
    int ret = acturator.readSDO(this->index, subIndex, uint32, sizeof(value), &value);
    return ret;
}

//获取模块状态，以加热状态为准
int ExecutorWrapper::getStatus(int32_t &status)
{
    Actuator acturator(this->can_id, 0x280C);
    return acturator.readSDO(0x280C, 0x05, uint32, sizeof(status), &status);
}

#include "executor.h"
#include "executorfactory.h"

#include <QDebug>

Executor::Executor(int can_id, const QString &action, float param, QObject *parent)
    : QObject{parent}, m_can_id(can_id), m_action(action), m_param(param)
{

}

int Executor::executorCode()
{
    qDebug() << "设备id：" << m_can_id << "，执行指令：" << m_action << "，参数：" << m_param;

    auto e = ExecutorFactory::Instance().CreateExecutorWrapper(m_can_id, m_action);

    int result = -1;
    if(e != nullptr)
    {
        result = e->run(m_param);
    }

    return result;
}

//查询温度、状态
int Executor::executorCode(int32_t &temperature, int32_t &statis)
{
    qDebug() << "设备id：" << m_can_id << "，执行指令：" << m_action;

    auto e = ExecutorFactory::Instance().CreateExecutorWrapper(m_can_id, m_action);

    int result = -1;
    if(e != nullptr)
    {
        result = e->run(temperature, statis);
    }

    return result;

}

#pragma once
#include "datadef.h"

#include <QObject>
#include <QSemaphore>

class ExecutorWrapper : public QObject
{
    Q_OBJECT
public:
    ExecutorWrapper(int can_id, const QString &action, QObject *parent = nullptr)
        : QObject{parent}, can_id(can_id), action(action), m_sem(0)
    {

    }

    virtual GLOBAL_ENUM::Execute_Result run(float args);           ///< 运行控制命令
    virtual GLOBAL_ENUM::Execute_Result run(int32_t &temperature, int32_t &status);    //获取温度、状态

    int write_param(int subIndex, int32_t value);      ///< 写参数
    int read_param(int subIndex, int32_t &value);       ///< 读参数

    int getStatus(int32_t &status);                     ///< 获取模块状态

    virtual int write_data(int paramName,int32_t value)
    {
        return 0;
    }

    virtual int read_data(int paramName,int32_t &value)
    {
        return 0;
    }

protected:
    QString action;
    QSemaphore m_sem;

protected:
    int index;
    int control;
    int status;
    int can_id;

    bool in_process();
    void set_processing();
    int set_finished();
    int wait_result();
};

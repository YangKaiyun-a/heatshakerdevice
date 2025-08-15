#ifndef EXECUTOR_H
#define EXECUTOR_H

#include <QObject>

class Executor : public QObject
{
    Q_OBJECT
public:
    explicit Executor(int can_id, const QString &action, float param, QObject *parent = nullptr);

    int executorCode();

    int executorCode(int32_t &temperature, int32_t &statis);  ///< //查询温度、状态

private:
    int m_can_id;           //设备id
    QString m_action;       //设备动作
    float m_param;          //设备动作的参数
};

#endif // EXECUTOR_H

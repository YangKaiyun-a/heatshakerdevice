#include "heatingstoptexecutor.h"

HeatingStoptExecutor::HeatingStoptExecutor(int can_id, const QString &action)
    : ExecutorWrapper(can_id, action)
{
    this->index = 0x2816;
    this->control = 0x01;
    this->status = 0x02;
}

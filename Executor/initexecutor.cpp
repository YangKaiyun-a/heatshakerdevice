#include "initexecutor.h"

InitExecutor::InitExecutor(int can_id, const QString &action)
    : ExecutorWrapper(can_id, action)
{
    this->index = 0x2800;
    this->control = 0x01;
    this->status = 0x02;
}

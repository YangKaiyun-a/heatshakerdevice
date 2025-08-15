#include "shakingstopexecutor.h"

ShakingStopExecutor::ShakingStopExecutor(int can_id, const QString &action)
    : ExecutorWrapper(can_id, action)
{
    this->index = 0x2818;
    this->control = 0x01;
    this->status = 0x02;
}

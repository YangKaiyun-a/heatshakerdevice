#ifndef HEATINGSTOPTEXECUTOR_H
#define HEATINGSTOPTEXECUTOR_H

#include "executorwrapper.h"

class HeatingStoptExecutor : public ExecutorWrapper
{
public:
    explicit HeatingStoptExecutor(int can_id, const QString &action);
};

#endif // HEATINGSTOPTEXECUTOR_H

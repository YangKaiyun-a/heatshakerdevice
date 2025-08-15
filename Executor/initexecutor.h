#ifndef INITEXECUTOR_H
#define INITEXECUTOR_H

#include "executorwrapper.h"

class InitExecutor : public ExecutorWrapper
{
public:
    explicit InitExecutor(int can_id, const QString &action);

signals:
};

#endif // INITEXECUTOR_H

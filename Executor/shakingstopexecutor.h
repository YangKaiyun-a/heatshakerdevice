#ifndef SHAKINGSTOPEXECUTOR_H
#define SHAKINGSTOPEXECUTOR_H

#include "executorwrapper.h"

class ShakingStopExecutor : public ExecutorWrapper
{
public:
    explicit ShakingStopExecutor(int can_id, const QString &action);
};

#endif // SHAKINGSTOPEXECUTOR_H

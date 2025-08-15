#ifndef TEMPERATURES1_H
#define TEMPERATURES1_H

#include "executorwrapper.h"
class Temperatures:public ExecutorWrapper
{
public:
    Temperatures(int can_id, const QString &action);
    GLOBAL_ENUM::Execute_Result run(int32_t &temperature, int32_t &status) override;

private:
    int m_subindex_temperature;
    int m_subindex_heating_status;
};

#endif // TEMPERATURES1_H

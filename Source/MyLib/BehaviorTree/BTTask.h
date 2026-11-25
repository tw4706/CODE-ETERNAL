#pragma once
#include "BTNode.h"
#include <functional>

class BTTask : public BTNode
{
public:
    using TaskFunc = std::function<BTStatus(EnemyAIContext&)>;

    BTTask(TaskFunc func)
        : func_(func)
    {
    }

    BTStatus Execute(EnemyAIContext& bb) override
    {
        return func_(bb);
    }
private:
    TaskFunc func_;
};

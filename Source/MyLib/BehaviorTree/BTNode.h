#pragma once
#include "BTStatus.h"

struct EnemyAIContext;
class BTNode
{
public:
    virtual ~BTNode() = default;
    virtual BTStatus Execute(EnemyAIContext& bb) = 0;
};

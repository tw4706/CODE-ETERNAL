#pragma once
#include "BTNode.h"
#include <vector>
#include <memory>

class BTSequence : public BTNode
{
public:
    void AddChild(std::unique_ptr<BTNode> child)
    {
        children_.push_back(std::move(child));
    }

    BTStatus Execute(EnemyAIContext& bb) override
    {
        for (auto& child : children_)
        {
            BTStatus status = child->Execute(bb);

            if (status != BTStatus::Success)
            {
                return status;
            }
        }

        return BTStatus::Success;
    }

private:
    std::vector<std::unique_ptr<BTNode>> children_;
};

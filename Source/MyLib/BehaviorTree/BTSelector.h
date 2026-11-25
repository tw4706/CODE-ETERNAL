#pragma once
#include "BTNode.h"
#include <vector>
#include <memory>

//子を順に実行し、Failure以外が返った時点でそのまま返す
class BTSelector : public BTNode
{
public:
	void AddChild(std::unique_ptr<BTNode> child) { children_.push_back(std::move(child)); }

	//1つでも成功すればその時点での結果を返す
	BTStatus Execute(EnemyAIContext& bb) override
	{
		for (auto& child : children_)
		{
			BTStatus status = child->Execute(bb);
			if (status != BTStatus::Failure) return status;
		}
		return BTStatus::Failure;
	}

private:
	std::vector<std::unique_ptr<BTNode>> children_;
};

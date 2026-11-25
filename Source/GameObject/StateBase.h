#pragma once

//ステートの基底クラス
//誰を操作するかを派生クラスに任せる
class StateBase
{
public:
    StateBase() = default;

    virtual ~StateBase() = default;

    virtual void Enter() = 0;
    virtual void Update() = 0;
    virtual void Exit() = 0;
};

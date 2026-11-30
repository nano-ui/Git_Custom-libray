#include "EditorActionNode.h"

//コンストラクタ
EditorActionNode::EditorActionNode(
	int node_id,
	const std::string& anim_name,
	bool loop,
	bool root_motion,
	float duration,
	ResultType finish_res,
	std::function<void(uint32_t, const std::string&, bool, bool)> on_execute_callback)
	:BehaviorNode(node_id)
	, animation_name(anim_name)
	, is_loop(loop)
	, is_root_motion(root_motion)
	, action_duration(duration)
	, finish_result(finish_res)
	, on_execute(on_execute_callback) 
{
}

//ノード実行
NodeState EditorActionNode::Execute(float elapsed_time)
{
	//実行時コールバックの呼び出し
	if (on_execute)
	{
		on_execute(static_cast<uint32_t>(GetID()), animation_name, is_loop, is_root_motion);
	}

	//非ループアニメーションの終了判定（切り替え直後の初回フレーム誤検知を防ぐため timer > 0 を条件とする）
	if (!is_loop && current_timer > 0.0f && is_anim_finished)
	{
		current_timer = 0.0f;
		is_anim_finished = false;
		return (finish_result == ResultType::Failure) ? NodeState::Failure : NodeState::Success;
	}

	//経過時間の加算と指定時間による完了判定
	current_timer += elapsed_time;

	if (action_duration >= 0.0f)
	{
		if (current_timer >= action_duration)
		{
			current_timer = 0.0f;
			is_anim_finished = false;
			return(finish_result == ResultType::Failure) ? NodeState::Failure : NodeState::Success;
		}
		return NodeState::Running;
	}

	//時間未指定（-1.0f）時の安全用フォールバックタイムアウト判定
	constexpr float fallback_action_timeout = 3.0f;
	if (current_timer >= fallback_action_timeout)
	{
		current_timer = 0.0f;
		is_anim_finished = false;
		return (finish_result == ResultType::Failure) ? NodeState::Failure : NodeState::Success;
	}
	return NodeState::Running;
}

//ノード検索
std::shared_ptr<BehaviorNode> EditorActionNode::SearchNode(int search_id)
{
	// 自身のIDと一致する場合はスマートポインタを返却
	if (GetID() == search_id)
	{
		return shared_from_this();
	}
	return nullptr;
}

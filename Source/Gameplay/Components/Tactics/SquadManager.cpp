#include "SquadManager.h"
#include "Gameplay\GameObjects\ObjectManager.h"
#include "Gameplay\GameObjects\GameObjectTag.h"
#include "Gameplay\GameObjects\GameObject.h"
#include "Gameplay\GameObjects\Character\Allie.h"
#include "Gameplay\Components\AI\HateComponent.h"
#include "Gameplay\Common\Blackboard.h"
#include "Gameplay\Components\Tactics\TacticalTypes.h"
#include <Engine\Core\Log\Log.h>

//コンストラクタ
SquadManager::SquadManager()
{
	squad_blackboard = std::make_shared<Blackboard>();
	allies_hate = std::make_shared<HateComponent>();
	enemys_hate = std::make_shared<HateComponent>();
	is_initial = false;
	max_member_count = 0;
	tactical_action = TacticalAction::None;
	squad_blackboard->BindVariable(current_tactical_action, [this]() {return static_cast<int>(tactical_action); });
}

//更新処理
void SquadManager::Update(float elapsed_time)
{
	allies_hate->Update(elapsed_time);
	enemys_hate->Update(elapsed_time);
}

//クリア
void SquadManager::Clear()
{
	members.clear();
	member_objects.clear();
	squad_groups.clear();
	allies_hate->Initialize();
	enemys_hate->Initialize();
	is_initial = false;
	max_member_count = 0;
}

//部隊登録
void SquadManager::RegisterToSquad(uint32_t squad_id, GameObject* member)
{
	//ガード処理
	if (!member)
	{
		LOG_ERROR({ u8"設定" }, u8"設定されたメンバーのポインタがnullです");
		return;
	}

	//登録済みか確認
	for (const auto& [id, obj] : squad_groups)
	{
		for (int i = 0; i < obj.size(); ++i)
		{
			if (!obj[i] || !obj[i]->IsActive())continue;
			if (obj[i]->GetObjectId() == member->GetObjectId())
			{
				LOG_WARNING({ u8"登録" }, u8"既に同じオブジェクトが登録されています");
				return;
			}
		}
		squad_groups[squad_id].push_back(member);
	}
}

//部隊解除
void SquadManager::UnregisterFromSquad(uint32_t squad_id, GameObject* member)
{
	//ガード処理
	if (!member)
	{
		LOG_ERROR({ u8"設定" }, u8"設定されたメンバーのポインタがnullです");
		return;
	}
	auto found = squad_groups.find(squad_id);
	if (found == squad_groups.end())
	{
		LOG_WARNING({ u8"検索" }, u8"存在しない部隊IDを設定しています(部隊ID:%u)", squad_id);
		return;
	}
	std::vector<GameObject*>& target_list = found->second;
	//リスト内の該当オブジェクトの検索
	for (auto it = target_list.begin(); it != target_list.end(); ++it)
	{
		if (!(*it))continue;
		if ((*it)->GetObjectId() == member->GetObjectId())
		{
			//メンバーの削除
			target_list.erase(it);
			return;
		}
	}
	LOG_WARNING({ u8"検索" }, u8"検索した部隊に指定のメンバーがいませんでした");
}

//部隊リストへ登録
void SquadManager::RegisterMember(Allie* member)
{
	if (!member)
	{
		LOG_ERROR({ u8"部隊管理" }, u8"RegisterMember: 無効なメンバーが渡されました。");
		return;
	}

	for (const auto* existing_member : members)
	{
		if (existing_member == member)
		{
			LOG_WARNING({ u8"部隊管理" }, u8"RegisterMember: 既に登録済みのメンバーです。");
			return;
		}
	}

	Blackboard* member_blackboard = member->GetBlackboard();
	if (member_blackboard)member_blackboard->SetParent(squad_blackboard);
	else LOG_WARNING({ u8"取得" }, u8"部隊のブラックボードが取得できませんでした");
	members.push_back(member);
	member_objects.push_back(member);
	if (max_member_count < members.size())max_member_count = members.size();
}

//部隊リストから破棄
void SquadManager::UnregisterMember(Allie* member)
{
	if (!member)
	{
		LOG_ERROR({ u8"部隊管理" }, u8"UnregisterMember: 無効なメンバーが渡されました。");
		return;
	}

	//リスト内の該当オブジェクトの検索
	for (auto it = members.begin(); it != members.end(); ++it)
	{
		if (*it == member)
		{
			//メンバーの削除
			members.erase(it);
			break;
		}
	}

	for (auto it = member_objects.begin(); it != member_objects.end(); ++it)
	{
		if (*it == member)
		{
			member_objects.erase(it);
			return;
		}
	}
	LOG_WARNING({ u8"検索" }, u8"汎用部隊リストと味方部隊リストで同期ズレが起きています");
}

//目標座標を伝達
void SquadManager::CommandMode(const DirectX::XMFLOAT3& target_pos)
{
	if (members.empty())
	{
		return;
	}

	for (auto* member : members)
	{
		if (!member)
		{
			LOG_WARNING({ u8"部隊管理" }, u8"CommandMode: リスト内に無効なポインタを検出しました。");
			continue;
		}
		member->SetTargetPosition(target_pos);
		member->SetHasTarget(true);
	}
}

//陣形指定での目標座標を伝達
void SquadManager::CommandFormation(const std::vector<DirectX::XMFLOAT3>& target_positions)
{
	if (members.empty() || target_positions.empty())
	{
		LOG_WARNING({ u8"部隊管理" }, u8"部隊メンバーまたは目標座標リストが空です");
		return;
	}

	if (target_positions.size() != members.size())
	{
		LOG_WARNING({ u8"部隊管理" }, u8"部隊数と目標座標数が一致しません");
	}

	size_t loop_count = (std::min)(members.size(), target_positions.size());

	for (int i = 0; i < loop_count; ++i)
	{
		if (!members[i])
		{
			LOG_WARNING({ u8"部隊管理" }, u8"対象のメンバーがnullです");
			continue;
		}

		members[i]->SetTargetPosition(target_positions[i]);
		members[i]->SetHasTarget(true);
	}
}

//シーン開始時に初期ヘイト値を登録
void SquadManager::DistributeInitialHate(float initial_hate)
{
	if (is_initial)return;
	std::vector<uint32_t> allies_list = {};
	std::vector<uint32_t> enamys_list = {};
	//陣営ごとのID収集
	for (const auto& obj : ObjectManager::Instance().GetGameObjects())
	{
		if (!obj || !obj->IsActive())continue;
		GameObjectTag tag = obj->GetTag();
		switch (tag)
		{
		case GameObjectTag::Allies:
			allies_list.push_back(obj->GetObjectId());
			break;
		case GameObjectTag::Enemys:
			enamys_list.push_back(obj->GetObjectId());
			break;
		}
	}

	//共有ヘイトへの一斉登録
	if (allies_list.empty() || enamys_list.empty())return;
	for (int allie = 0; allie < allies_list.size(); ++allie)
	{
		enemys_hate->AddHate(allies_list[allie], initial_hate);
	}
	for (int enemy = 0; enemy < enamys_list.size();++enemy)
	{
		allies_hate->AddHate(enamys_list[enemy], initial_hate);
	}
	is_initial = true;
}

//移動目標を持つメンバーが存在するか確認
bool SquadManager::HasActiveTarget() const
{
	//部隊リストを走査して移動中のメンバーを検索
	for (const auto* member : members)
	{
		if (!member)continue;
		if (member->GetHasTarget())
		{
			return true;
		}
	}
	return false;
}

//特定の部隊リストを取得
const std::vector<GameObject*>& SquadManager::GetSquadMembers(uint32_t squad_id) const
{
	const auto found = squad_groups.find(squad_id);
	if (found == squad_groups.end())
	{
		static const std::vector<GameObject*>empty_groups = {};
		return empty_groups;
	}
	return found->second;
}

//部隊指示を設定
void SquadManager::SetTacticalAction(TacticalAction action)
{
	tactical_action = action;
}

//部隊指示の取得
TacticalAction SquadManager::GetTacticalAction() const
{
	return tactical_action;
}

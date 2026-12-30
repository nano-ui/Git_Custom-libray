#include "Allie.h"
#include "Gameplay\GameObjects\ObjectFactory.h"
#include "Gameplay\GameObjects\GameObjectTag.h"
#include "Gameplay\Components\Tactics\SquadManager.h"
#include "Gameplay\Components\Tactics\TacticalTypes.h"
#include "Gameplay\Components\Transform\TransformComponent.h"
#include "Gameplay\Components\AI\HateComponent.h"
#include "Gameplay\Components\AI\PerceptionComponent.h"
#include "Gameplay\Components\AI\TargetSelectorComponent.h"
#include "Gameplay\Components\AI\HearsayComponent.h"
#include "Gameplay\Components\AI\Utility\UtilityAIComponent.h"
#include "Gameplay\Components\AI\Utility\UtilityAIDebugComponent.h"
#include "Gameplay\Components\AI\SoldierThoughts\SoldierThoughtsComponent.h"
#include "Gameplay\Components\AI\SoldierThoughts\SoldierThoughtsTypes.h"
#include "Gameplay\Components\AI\Situation\SituationBattleComponent.h"
#include "Gameplay\Components\Sensor\VisionSensorComponent.h"
#include "Gameplay\Components\Sensor\SquadSensorComponent.h"
#include "Gameplay\Components\Movement\Move\LinearMove.h"
#include "Gameplay\Components\Movement\MovementComponent.h"
#include "Gameplay\Components\Movement\Behavior\MovementBehaviorComponent.h"
#include "Gameplay\Components\Movement\Behavior\ChaseBehaviorComponent.h"
#include "Gameplay\Components\Movement\Behavior\WithdrawBehaviorComponent.h"
#include "Gameplay\Components\Movement\Behavior\CircumventionBehaviorComponent.h"
#include "Gameplay\Components\Combat\CombatComponent.h"
#include "Gameplay\Components\Debug\OverheadTextComponent.h"
#include "Gameplay\Common\Blackboard.h"
#include "Engine\Core\Log\Log.h"

static AutoRegister<Allie> auto_register_class("Allie");
static constexpr float DEFAULT_STOP_DISTANCE = 1.5f;

namespace
{
	constexpr float STOP_VELOCITY = 0.0f;
	constexpr float EPSILON_DISTANCE = 1.0E-4F;
	constexpr DirectX::XMFLOAT3 STOP_DIRECTION = { 0.0f,0.0f,0.0f };
}

//コンストラクタ
Allie::Allie()
{
	SetClassName("Allie");
	SetTag(GameObjectTag::Allies);
	linear_move = std::make_unique<LinearMove>();
	weight = 10.0f;
}

//デストラクタ
Allie::~Allie()
{
	SquadManager::Instance().UnregisterMember(this);
	SquadManager::Instance().UnregisterFromSquad(ALLY_SQUAD_ID, this);
}

//初期化処理
void Allie::Initialize()
{
	//基底クラスとコンポーネントの初期化
	SetupComponent();
	Character::Initialize();

	//部隊への登録と移動関連パラメータの初期化
	SquadManager::Instance().RegisterMember(this);
	SquadManager::Instance().RegisterToSquad(ALLY_SQUAD_ID, this);
	target_position = { 0.0f,0.0f,0.0f };
	has_target = false;
	stop_distance = DEFAULT_STOP_DISTANCE;
	perception->SetTargetTag(GameObjectTag::Enemys);
	combat_component->SetAttackPower(10.0f);
}

//更新処理
void Allie::Update(float elapsed_time)
{
	//基底クラスの更新と目標情報の取得
	Character::Update(elapsed_time);
	if (!target_selector || !blackboard)
	{
		LOG_WARNING({ u8"取得" }, u8"Allieの更新に必要なコンポーネントまたはブラックボードがnullです");
		return;
	}
	target_transform = target_selector->GetTransformComponent();

	//ブラックボードから現在の戦術行動を取得
	int int_action = static_cast<int>(TacticalAction::None);
	int_action = blackboard->GetValue(current_tactical_action, int_action);
	TacticalAction tactical_action = static_cast<TacticalAction>(int_action);
	//デバッグ用に仮でNoneを入れる
	tactical_action = TacticalAction::None;

	//目標座標が設定されている場合は戦術に関わらず移動を最優先する
	//if (has_target)
	//{
	//	MoveTarget(elapsed_time);
	//	return;
	//}
	
	//戦術行動に応じた移動処理の分岐
	switch (tactical_action)
	{
	case TacticalAction::None:
	{
		//Character::Move(elapsed_time, 0.0f, 0.0f);
		int soldier = static_cast<int>(SoldierThougths::Attack);
		soldier = blackboard->GetValue(soldier_thouger, soldier);
		SoldierThougths thoughts = static_cast<SoldierThougths>(soldier);
		switch (thoughts)
		{
		case SoldierThougths::None:
			break;
		case SoldierThougths::Attack:
			break;
		case SoldierThougths::Withdraw:
			break;
		default:
			break;
		}
		break;
	}
	case TacticalAction::Formation:
	{
		break;
	}
	case TacticalAction::TargetPoint:
	{
		Character::Move(elapsed_time, 0.0f, 0.0f);
		break;
	}
	case TacticalAction::Automous:
	{
		break;
	}
	}
}

//衝突処理
void Allie::OnCollisionHit(const CollisionResult& result)
{
	Character::OnCollisionHit(result);
}

//描画処理
void Allie::Render(ID3D11DeviceContext* context)
{
	Character::Render(context);
}

//デバッグ描画
void Allie::RenderDebug(ShapeRenderer* renderer)
{
	Character::RenderDebug(renderer);
	vision_sensor->RenderDebug(renderer);
	battle_situation->RenderDebug(renderer);
	squad_sensor->RenderDebug(renderer);
	if (overhead_text)overhead_text->RenderDebug(renderer);
}

// シリアライズ登録
void Allie::SetupSerialization()
{
	Character::SetupSerialization();
}

//インスペクター登録
void Allie::SetupInspector()
{
	Character::SetupInspector();
}

//コンポーネントの設定
void Allie::SetupComponent()
{
	Character::SetupComponent();

	//視界部品を設定
	vision_sensor = GetComponent<VisionSensorComponent>();
	if (!vision_sensor) vision_sensor = AddComponent<VisionSensorComponent>();
	vision_sensor->SetTransformComponent(transform_component);

	//ヘイト部品を設定
	hate_component = GetComponent<HateComponent>();
	if (!hate_component) hate_component = AddComponent<HateComponent>();
	
	//知覚部品を設定
	perception = GetComponent<PerceptionComponent>();
	if (!perception)perception = AddComponent<PerceptionComponent>();
	perception->SetHate(hate_component);
	perception->SetVisionSensor(vision_sensor);

	//ユーティリティAI部品を設定
	utility_ai = GetComponent<UtilityAIComponent>();
	if (!utility_ai)utility_ai = AddComponent<UtilityAIComponent>();

#ifdef _DEBUG
	//デバッグビルドのときだけ、判断の可視化部品を付ける（製品版には記録も描画も入らない）
	std::shared_ptr<UtilityAIDebugComponent> utility_ai_debug = GetComponent<UtilityAIDebugComponent>();
	if (!utility_ai_debug)utility_ai_debug = AddComponent<UtilityAIDebugComponent>();
	utility_ai_debug->SetUtilityAiComponent(utility_ai);
#endif
	//部隊の感覚器を設定
	squad_sensor = GetComponent<SquadSensorComponent>();
	if (!squad_sensor)squad_sensor = AddComponent<SquadSensorComponent>();
	squad_sensor->SetMyTransform(transform_component);
	squad_sensor->SetObjectId(object_id);
	squad_sensor->SetSquadId(ALLY_SQUAD_ID);

	//情報伝達部品を設定
	hearsay_component = GetComponent<HearsayComponent>();
	if (!hearsay_component)hearsay_component = AddComponent<HearsayComponent>();
	hearsay_component->SetHateComponent(hate_component);
	hearsay_component->SetSquadSensorComponent(squad_sensor);

	//対象選択部品を設定
	target_selector = GetComponent<TargetSelectorComponent>();
	if (!target_selector)target_selector = AddComponent<TargetSelectorComponent>();
	target_selector->SetTargetTransform(target_transform.lock());
	target_selector->SetHateComponent(hate_component);
	target_selector->SetSquadSensorComponent(squad_sensor);

	//戦闘場面部品を設定
	battle_situation = GetComponent<SituationBattleComponent>();
	if (!battle_situation) battle_situation = AddComponent<SituationBattleComponent>();
	battle_situation->SetMyTransform(transform_component);
	battle_situation->SetTargetSelector(target_selector);
	battle_situation->SetHealthComponent(health_component);
	battle_situation->SetSquadSensorComponent(squad_sensor);

	//兵士の思考部品を設定
	solder_thoughts = GetComponent<SoldierThoughtsComponent>();
	if (!solder_thoughts)solder_thoughts = AddComponent<SoldierThoughtsComponent>();
	solder_thoughts->SetBlackboard(blackboard);
	solder_thoughts->SetUtilityAiComponent(utility_ai);
	solder_thoughts->SetSituationBattleComponent(battle_situation);

#ifdef _DEBUG
	//デバッグビルドのときだけ、頭上に思考を出す部品を付ける
	overhead_text = GetComponent<OverheadTextComponent>();
	if (!overhead_text)overhead_text = AddComponent<OverheadTextComponent>();
	overhead_text->SetTransformComponent(transform_component);
	solder_thoughts->SetOverheadTextComponent(overhead_text);
#endif

	//移動の振る舞い部品を設定
	MovementBehaviorContext new_movement_behavior_context = {};
	new_movement_behavior_context.blackboard = blackboard;
	new_movement_behavior_context.movement_component = movement_component;
	new_movement_behavior_context.target_selector_component = target_selector;
	new_movement_behavior_context.transform_component = transform_component;
	movement_behavior = GetComponent<ChaseBehaviorComponent>();
	if (!movement_behavior) movement_behavior = AddComponent<ChaseBehaviorComponent>();
	movement_behavior->SetMovementBehaviorContext(new_movement_behavior_context);
	movement_behavior->SetActivationCondition(soldier_thouger, static_cast<int>(SoldierThougths::Attack));
	//退避の振る舞い（退く部品の型で受け取り、向き方の条件も設定する）
	std::shared_ptr<WithdrawBehaviorComponent> withdraw_behavior = GetComponent<WithdrawBehaviorComponent>();
	if (!withdraw_behavior) withdraw_behavior = AddComponent<WithdrawBehaviorComponent>();
	withdraw_behavior->SetMovementBehaviorContext(new_movement_behavior_context);
	withdraw_behavior->SetActivationCondition(soldier_thouger, static_cast<int>(SoldierThougths::Withdraw));
	withdraw_behavior->SetFaceTargetCondition(withdraw_thouger, static_cast<int>(SoldierWithdrawThoughts::WaitAndSee));
	withdraw_behavior->SetHasMeetingPoint(has_metting_point_key);
	withdraw_behavior->SetMeetingPointPosition(metting_point_position_key);
	//回り込みの振る舞い
	std::shared_ptr<CircumventionBehaviorComponent> circumvention_behavior = GetComponent<CircumventionBehaviorComponent>();
	if (!circumvention_behavior) circumvention_behavior = AddComponent<CircumventionBehaviorComponent>();
	circumvention_behavior->SetMovementBehaviorContext(new_movement_behavior_context);
	circumvention_behavior->SetActivationCondition(soldier_thouger, static_cast<int>(SoldierThougths::Circumvention));
}


//ブラックボードに登録・初期化
void Allie::SetupBlackboard()
{
	Character::SetupBlackboard();
	blackboard->BindVariable(u8"対象との座標", [this]()
		{
			static constexpr DirectX::XMFLOAT3 dummy_pos = { FLT_MAX,FLT_MAX,FLT_MAX };
			std::shared_ptr<TransformComponent>transform = target_selector->GetTransformComponent();
			return (transform) ? transform->GetPosition() : dummy_pos;
		}
	);
	blackboard->BindVariable(soldier_thouger, [this]()
		{
			return solder_thoughts->GetCurrentThougths();
		}
	);
	blackboard->BindVariable(withdraw_thouger, [this]()
		{
			return solder_thoughts->GetWithdrawThoughts();
		}
	);
	blackboard->BindVariable(has_metting_point_key, [this]()
		{
			return squad_sensor->HasMember();
		}
	);
	blackboard->BindVariable(metting_point_position_key, [this]()
		{
			return (squad_sensor->GetWithinRadiusMemberCount() > 0) ? squad_sensor->GetCenterMassMembers() : squad_sensor->GetClosestMemberPosition();
		}
	);
}

//アニメーション終了イベント
void Allie::OnAnimationEnd(uint32_t state_key)
{

}

//目標地点に向けて進む
void Allie::MoveTarget(float elapsed_time)
{
	static constexpr float STOP_DISTANCE = 0.001f;
	static constexpr float STOP_DISTANCE_SQ = STOP_DISTANCE * STOP_DISTANCE;
	if (!has_target)return;
	auto transform = GetComponent<TransformComponent>();
	if (!transform)return;
	DirectX::XMFLOAT3 my_pos = transform->GetPosition();
	DirectX::XMVECTOR v_my_pos = DirectX::XMLoadFloat3(&my_pos);
	DirectX::XMVECTOR v_target_pos = DirectX::XMLoadFloat3(&target_position);
	DirectX::XMVECTOR v = DirectX::XMVectorSubtract(v_target_pos, v_my_pos);
	DirectX::XMVECTOR v_distance = v;
	v = DirectX::XMVector3Normalize(v);
	float vector_x = DirectX::XMVectorGetX(v);
	float vector_z = DirectX::XMVectorGetZ(v);
	float distance_x = DirectX::XMVectorGetX(v_distance);
	float distance_z = DirectX::XMVectorGetZ(v_distance);
	float distance_sq = (distance_x * distance_x) + (distance_z * distance_z);
	if (distance_sq <= STOP_DISTANCE_SQ)
	{
		has_target = false;
		Character::Move(elapsed_time, 0.0f, 0.0f);
		return;
	}
	Character::Move(elapsed_time, vector_x, vector_z);
	Character::Tuen(elapsed_time, vector_x, vector_z);
}

//対象の位置を調べる
bool Allie::TryGetTargetLocation(DirectX::XMFLOAT3& position, float& distance_sq)
{
	//ガード処理
	std::shared_ptr<TransformComponent> target_transform = target_selector->GetTransformComponent();
	if (!target_transform)return false;
	//座標の取得
	DirectX::XMFLOAT3 my_position = transform_component->GetPosition();
	position = target_transform->GetPosition();
	position.y = my_position.y;
	//距離の算出
	DirectX::XMVECTOR my_vec = DirectX::XMLoadFloat3(&my_position);
	DirectX::XMVECTOR target_vec = DirectX::XMLoadFloat3(&position);
	DirectX::XMVECTOR distance_vec = DirectX::XMVectorSubtract(target_vec, my_vec);
	//長さの算出
	distance_vec = DirectX::XMVector3LengthSq(distance_vec);
	DirectX::XMStoreFloat(&distance_sq, distance_vec);
	return true;
}

//移動処理
void Allie::UpdateMove(
	float elapsed_time,
	DirectX::XMFLOAT3 move_velocity,
	DirectX::XMFLOAT3 turn_direction)
{
	//長さの算出
	float move_length = std::sqrtf((move_velocity.x * move_velocity.x) + (move_velocity.z * move_velocity.z));
	//長さのガード処理
	if (move_length <= EPSILON_DISTANCE)
	{
		Character::Move(elapsed_time, STOP_VELOCITY, STOP_VELOCITY);
	}
	else
	{
		//方向の正規化
		float move_direction_x = move_velocity.x / move_length;
		float move_direction_z = move_velocity.z / move_length;
		//移動・回転
		Character::Move(elapsed_time, move_direction_x, move_direction_z);
	}
	Character::Tuen(elapsed_time, turn_direction.x, turn_direction.z);
}

//デフォルトパスの取得
std::string Allie::GetDefaultModelPath() const
{
	LOG_NORMAL({ u8"設定" }, u8"デフォルトパスが設定されました");
	return "Data/Model/Character/Player/Greystone_WhiteTiger.gltf";
}

//接地時イベント
void Allie::OnLanding()
{
	
}

//被弾時イベント
void Allie::OnDamage(uint32_t attacker_id, float hate)
{
	hate_component->AddHate(attacker_id, hate);
}

//死亡時イベント
void Allie::OnDead()
{
	SquadManager::Instance().UnregisterMember(this);
	SquadManager::Instance().UnregisterFromSquad(ALLY_SQUAD_ID, this);
}



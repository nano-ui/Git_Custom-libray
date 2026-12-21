#include "Character.h"
#include "Gameplay\Common\Blackboard.h"
#include "Gameplay\Components\Editor\StateMachineComponent.h"
#include "Gameplay\Components\Editor\AttachmentColliderComponent.h"
#include "Gameplay\Components\Transform\TransformComponent.h"
#include "Gameplay\Components\Model\ModelComponent.h"
#include "Gameplay\Components\Movement\MovementComponent.h"
#include "Gameplay\Components\Status\HealthComponent.h"
#include "Gameplay\Components\Combat\CombatComponent.h"
#include "Gameplay\GameObjects\ObjectManager.h"
#include "Engine\Graphics\Resources\GltfModel\GltfModel.h"
#include "Engine\Graphics\Resources\AnimationManager.h"

#include "Engine\Core\Log\Log.h"

#include <imgui.h>
#include <cmath>
#include <Engine\Core\MacroTracy.h>

//コンストラクタ
Character::Character()
{
	blackboard = std::make_shared<Blackboard>();
	state_machine_component = std::make_unique<StateMachineComponent>();
	root_motion_component = std::make_unique<RootMotionComponent>();
	inner_radius = 0.0f;
	outer_radius = 0.0f;
	weight = 10.0f;
}

//デストラクタ
Character::~Character() = default;

//初期化処理
void Character::Initialize()
{
	is_active = true;

	//モデルパスの確認
	if (model_component->GetModelPath().empty())
	{
		const std::string default_path = GetDefaultModelPath();
		if (!default_path.empty())
		{
			model_component->LoadModel(default_path);
		}
		else
		{
			LOG_ERROR({ "Character", "Model" }, u8"Initialize: デフォルトモデルパスが設定されていません。");
		}
	}

	if (!model_component->GetModel())
	{
		LOG_ERROR({ "Character", "Model" }, u8"Initialize: モデルデータのロードに失敗したため、後続の初期化を中止します。");
		return;
	}

	//全コンポーネントの初期化実行
	GameObject::Initialize();

	SetupBlackboard();

	if (model_component->GetModel())
	{
		std::filesystem::path path_obj(model_component->GetModelPath());
		std::string model_name = path_obj.stem().string();

		sequencer_component = std::make_shared<AnimationSequencerComponent>(model_component);
		sequencer_component->Initialize(model_component->GetModelPath());

		if (root_motion_component && model_component->GetModelData())
		{
			root_motion_component->Initialize(model_component->GetModelData());
		}

		//アタッチメントコライダーコンポーネントの生成と初期化
		if (attachment_collider_component)
		{
			attachment_collider_component->Initializa(
				model_component->GetModelPath(),
				model_component,
				transform_component
			);

			//生成されたコライダーをGameObjectのコライダー配列に登録
			for (const auto& capsule : attachment_collider_component->GetRuntimeCollider())
			{
				if (capsule)
				{
					capsule->listener = this;
					capsule->owner_id = object_id;
					capsule->weight = weight;
					AddCollider(capsule.get());
				}
			}

			model_component->SetAutoAnimationUpdate(false);
			model_component->SetCpuAnimationEnabled(true);
		}

		if (state_machine_component)
		{
			state_machine_component->SetModelName(model_name);
		}

		AnimationManager::Instance().Register(object_id, sequencer_component, model_component, 0);
	}

	if (state_machine_component && blackboard)
	{
		state_machine_component->Initialize(blackboard.get());
	}

	SetupSerialization();
	SetupInspector();

	DirectX::XMFLOAT3 pos = transform_component->GetPosition();

}

//更新処理
void Character::Update(float elapsed_time)
{
	BS_PROFILE_FUNCTION();

	// GameObject::Update で MovementComponent などの全コンポーネントが更新される
	GameObject::Update(elapsed_time);

	bool is_anim_finished = sequencer_component ? sequencer_component->IsAnimationFinished() : false;

	if (state_machine_component)
	{
		state_machine_component->Update(elapsed_time, blackboard.get(), is_anim_finished);

		std::string target_anim_name = state_machine_component->GetCurrentAnimationName();
		if (!target_anim_name.empty() && previous_animation_name != target_anim_name)
		{
			belnd_time = state_machine_component->GetCurrentBlendTime();
			constexpr float min_blend_time = 0.0f;
			if (belnd_time < min_blend_time)
			{
				LOG_WARNING({ "Character", "Animation" }, u8"Update: 取得したブレンド時間が負の値(%.2f)のため、0.0fに補正しました。", belnd_time);
				belnd_time = min_blend_time;
			}

			if (sequencer_component)
			{
				sequencer_component->ChangeAnimation(target_anim_name, belnd_time);
				std::shared_ptr<AttackHitRegistry> attack_hit_registry = combat_component->GetAttackHitRegistry();
				attack_hit_registry->ClearAll();
			}

			if (root_motion_component && model_component && model_component->GetModelData())
			{
				int anim_idx = model_component->GetModelData()->GetAnimationIndex(target_anim_name);
				if (anim_idx >= 0)
				{
					root_motion_component->OnAnimationChaanged(static_cast<size_t>(anim_idx));
				}
			}
			current_animation_name = target_anim_name;
			previous_animation_name = target_anim_name;
		}
	}

	if (sequencer_component)
	{
		bool is_loop = state_machine_component->GetAnimationLoop();;
		sequencer_component->Update(elapsed_time, is_loop);
		current_animation_time = sequencer_component->GetCurrentSequenceTime();

		if (model_component)
		{
			GltfModel* gltf_model = model_component->GetModel();
			if (gltf_model)
			{
				gltf_model->SetPlaybackTimeOnly(current_animation_time);
			}
			else
			{
				OutputDebugStringA("[Character エラー] Update: GltfModel が nullptr のためボーン姿勢を更新できません。\n");
			}
		}
	}
	else
	{
		OutputDebugStringA("[Character 警告] Update: sequencer_component が nullptr です。\n");
	}

	bool is_rm_enabled = state_machine_component ? state_machine_component->IsCurrentRootMotionEnbled() : false;
	debug_root_motion_enabled = is_rm_enabled;

	if (root_motion_component)
	{
		root_motion_component->SetEnable(is_rm_enabled);
		if (is_rm_enabled)
		{
			float model_time = sequencer_component ? sequencer_component->GetPlaybackState().current_model_time : current_animation_time;
			root_motion_component->Update(model_time);
			UpdateRootMotion();
		}
		else
		{
			debug_root_motion_delta = { 0.0f, 0.0f, 0.0f };
		}
	}

	UpdateColliderSequencer();

	//移動固定フラグの設定
	bool fixed = (state_machine_component->GetCurrentActionCategory() == ActionCategory::Attack);
	movement_component->SetFixed(fixed);
}

//衝突処理
void Character::OnCollisionHit(const CollisionResult& result)
{
	BS_PROFILE_FUNCTION();

	if (!movement_component)
	{
		LOG_WARNING({ "Character", "Collision" }, u8"OnCollisionHit: movement_component が存在しないため衝突解決をスキップします。");
		return;
	}

	//衝突した自身のコライダー実体を取得
	Collider* self_collider = result.self_collider;
	if (!self_collider)
	{
		LOG_WARNING({ "Character", "Collision" }, u8"OnCollisionHit: self_collider が nullptr のため衝突処理を中断します。");
		return;
	}

	//地形との当たり判定
	if ((result.hit_attribute & ColliderAttribute::Stage) != ColliderAttribute::None)
	{
		movement_component->ResolveStageCollision(result, self_collider);
	}
	// 動的オブジェクト衝突（他キャラなど）
	else if ((result.hit_attribute & ColliderAttribute::Collision) != ColliderAttribute::None)
	{
		movement_component->ResolveDynamicCollision(result, self_collider);
	}
	// 攻撃判定の被弾処理
	else if ((result.hit_attribute & ColliderAttribute::Attack) != ColliderAttribute::None)
	{
		if (result.hit_collider)
		{
			GameObject* attack_obj = nullptr;
			for (const auto& obj : ObjectManager::Instance().GetGameObjects())
			{
				if (!obj || !obj->IsActive())continue;
				if (result.hit_collider->owner_id == obj->GetObjectId())
				{
					attack_obj = obj.get();
				}
			}
			if (!attack_obj || this->GetTag() == attack_obj->GetTag())return;
			std::shared_ptr<CombatComponent> attacker_combat = attack_obj->GetComponent<CombatComponent>();
			if (!attacker_combat)return;
			std::shared_ptr<AttackHitRegistry> attack_hit_registry = attacker_combat->GetAttackHitRegistry();
			if (attack_hit_registry->TryRegister(result.hit_collider, GetObjectId()))
			{
				std::shared_ptr<CombatComponent> attack = attack_obj->GetComponent<CombatComponent>();
				if (!attack)return;
				bool is_damage = health_component->ApplyDamage(attack->GetAttackPower());
				if (is_damage)
				{
					if (health_component->GetHealth() > 0.0f)OnDamage(attack_obj->GetObjectId(), attack->GetAttackPower());
					else OnDead();
				}
			}
		}
		else
		{
			LOG_WARNING({ "Character", "Collision" }, u8"OnCollisionHit: hit_collider が nullptr のため被弾処理を中断しました。");
		}
	}
}

//描画処理
void Character::Render(ID3D11DeviceContext* context)
{
	BS_PROFILE_FUNCTION();

	GameObject::Render(context);
}

//デバッグ描画
void Character::RenderDebug(ShapeRenderer* renderer)
{
	BS_PROFILE_FUNCTION();
	if (attachment_collider_component)
	{
		attachment_collider_component->RenderDebug(renderer);
	}
	DirectX::XMFLOAT4 ring_color = { 0.2f,0.7f,0.1f,1.0f };
	DirectX::XMFLOAT3 pos = transform_component->GetPosition();
	pos.y += 0.3f;
	renderer->DrawRing(pos, inner_radius, outer_radius, transform_component->GetQuaternion(), ring_color, ShapeDrawMode::Wireframe);
}

//シリアライザに登録
void Character::SetupSerialization()
{
	BS_PROFILE_FUNCTION();

	GameObject::SetupSerialization();

	if (serializer)
	{
		serializer->RegisterVariable(u8"内径", &inner_radius, SerializeTarget::Detail);
		serializer->RegisterVariable(u8"外径", &outer_radius, SerializeTarget::Detail);
	}
	else
	{
		LOG_WARNING({ "Character", "Serialization" }, u8"SetupSerialization: serializer が nullptr です。");
	}
}

void Character::SetupInspector()
{
	BS_PROFILE_FUNCTION();

	GameObject::SetupInspector();

	if (inspector)
	{
		inspector->RegisterText(u8"ステートツリーエディタパス", &state_machine_component->GetStateMachinePath());
		inspector->RegisterVariable(u8"内径", &inner_radius, u8"リングデバッグ");
		inspector->RegisterVariable(u8"外径", &outer_radius, u8"リングデバッグ");
		inspector->RegisterText(u8"現在のアニメーション", &current_animation_name, u8"アニメーションモニター");
		inspector->RegisterText(u8"アニメーション再生時間", &current_animation_time, u8"アニメーションモニター");
		inspector->RegisterText(u8"ルートモーション有効", &debug_root_motion_enabled, u8"ルートモーション");
		inspector->RegisterText(u8"ルートモーション差分", &debug_root_motion_delta, u8"ルートモーション");
	}
	else
	{
		LOG_WARNING({ "Character", "Inspector" }, u8"SetupInspector: inspector が nullptr です。");
	}
}
//コンポーネントの設定
void Character::SetupComponent()
{
	//TransformComponent の取得・生成
	if (transform_component) transform_component = GetComponent<TransformComponent>();
	else transform_component = AddComponent<TransformComponent>();

	//ModelComponent の取得・生成
	if (model_component) model_component = GetComponent<ModelComponent>();
	else model_component = AddComponent<ModelComponent>();
	model_component->SetTransformComponent(transform_component);

	//MovementComponent の取得・生成
	if (movement_component) movement_component = GetComponent<MovementComponent>();
	else movement_component = AddComponent<MovementComponent>();
	movement_component->SetTransformComponent(transform_component);

	//AttachmentColliderComponent の取得・生成
	if (attachment_collider_component) attachment_collider_component = GetComponent<AttachmentColliderComponent>();
	else attachment_collider_component = AddComponent<AttachmentColliderComponent>();

	//HealthComponentの取得・生成
	if (health_component)health_component = GetComponent<HealthComponent>();
	else health_component = AddComponent<HealthComponent>();

	//CombatComponentの取得・生成
	if (combat_component) combat_component = GetComponent<CombatComponent>();
	else combat_component = AddComponent<CombatComponent>();
}

//ブラックボードに登録・初期化
void Character::SetupBlackboard()
{
	BS_PROFILE_FUNCTION();

	blackboard->BindVariable(u8"体力", [this]() {return health_component->GetHealth(); });
	blackboard->BindVariable(u8"ダメージフラグ", [this]() {return health_component->GetIsDamage(); });
	blackboard->BindVariable(u8"座標", [this]() {return transform_component->GetPosition(); });
	blackboard->BindVariable(u8"接地フラグ", [this]() {return movement_component->IsGround(); });
	blackboard->BindVariable(u8"移動速度", [this]() {return movement_component->GetMoveSpeed(); });
	blackboard->BindVariable(u8"前後の方向", [this]() {return movement_component->GetForwardAndBackwardDirection(); });
	blackboard->BindVariable(u8"左右の方向", [this]() {return movement_component->GetLeftAndRightDirections(); });
}

//移動方向の設定
void Character::Move(float elapsed_time, float vx, float vz)
{
	BS_PROFILE_FUNCTION();

	movement_component->Move(vx, vz);
}

//旋回処理
void Character::Tuen(float elapsed_time, float vx, float vz)
{
	BS_PROFILE_FUNCTION();
	movement_component->Turn(elapsed_time, vx, vz);
}

//ジャンプ処理
void Character::Jump(float speed)
{
	BS_PROFILE_FUNCTION();

	if (movement_component) movement_component->Jump(speed);
}

//ルートモーション更新
void Character::UpdateRootMotion()
{
	BS_PROFILE_FUNCTION();

	if (!model_component || !model_component->GetModel() || !transform_component)
	{
		LOG_WARNING({ "Character", "RootMotion" }, u8"UpdateRootMotion: 必要なコンポーネントまたは Model が nullptr です。");
		return;
	}

	DirectX::XMFLOAT3 delta_pos = root_motion_component->GetDeltaPosition();
	debug_root_motion_delta = delta_pos;

	DirectX::XMMATRIX world_transform = transform_component->GetWorldMatrix();
	DirectX::XMVECTOR axis_x = DirectX::XMVector3Normalize(world_transform.r[0]);
	DirectX::XMVECTOR axis_y = DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
	DirectX::XMVECTOR axis_z = DirectX::XMVector3Normalize(world_transform.r[2]);

	DirectX::XMMATRIX rotation_only = DirectX::XMMATRIX(
		axis_x,
		axis_y,
		axis_z,
		DirectX::XMVectorSet(0.0f, 0.0f, 0.0f, 1.0f)
	);

	DirectX::XMVECTOR local_move = DirectX::XMVectorSet(delta_pos.x, 0.0f, delta_pos.z, 0.0f);
	DirectX::XMVECTOR world_translation = DirectX::XMVector3TransformNormal(local_move, rotation_only);

	DirectX::XMFLOAT3 final_movement = {};
	DirectX::XMStoreFloat3(&final_movement, world_translation);

	DirectX::XMFLOAT3 pos = transform_component->GetPosition();
	pos.x += final_movement.x;
	pos.y += final_movement.y;
	pos.z += final_movement.z;
	transform_component->SetPosition(pos);
}

//アニメーションシーケンス時間に合わせて当たり判定の有効状態を更新
void Character::UpdateColliderSequencer()
{
	BS_PROFILE_FUNCTION();

	if (!attachment_collider_component || !sequencer_component)return;

	//攻撃判定コライダーをすべて非アクティブ
	attachment_collider_component->SetAllColluderActive(true);
	attachment_collider_component->SetAttackCollidersActive(false);

	//現在のアニメーションシーケンスデータを取得
	const auto* sequence_data = sequencer_component->GetCurrentSequenceData();
	if (!sequence_data || sequence_data->collider_tracks.empty())
	{
		//LOG_WARNING({ u8"取得" }, u8"シーケンサ情報が取得できませんでした(パス:%s)", sequencer_component->GetSequenceFilePath().c_str());
		return;
	}

	//有効時間帯に入っているコライダーのみをアクティブ化
	for (const auto& track : sequence_data->collider_tracks)
	{
		bool is_in_range = (current_animation_time >= track.start_time && current_animation_time <= track.end_time);
		if (is_in_range)
		{
			attachment_collider_component->SetColliderActive(track.collider_name, true);
			if (attachment_collider_component->IsJustActivated(track.collider_name))
			{
				Collider* col = attachment_collider_component->GetCollider(track.collider_name);
				if (!col)return;
				std::shared_ptr<AttackHitRegistry> attack_hit_registry = combat_component->GetAttackHitRegistry();
				attack_hit_registry->Clear(col);
			}
		}
	}
}

//ブラックボードを取得
Blackboard* Character::GetBlackboard()const
{
	return blackboard.get();
}
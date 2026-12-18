#pragma once
#include "Gameplay\Components\Base\Component.h"

#include <vector>
#include <cstdint>
#include <memory>

class JsonSerializer;
class AttackHitRegistry;

class CombatComponent :public Component
{
public:
	//ƒRƒ“ƒXƒgƒ‰ƒNƒ^
	CombatComponent();

	//ƒfƒXƒgƒ‰ƒNƒ^
	~CombatComponent()override;

	//‰Šú‰»ˆ—
	void Initialize()override;

	//XVˆ—
	void Update(float elapsed_time)override;

	//Gui•`‰æ
	void RenderGui()override;

	//JSON•Û‘¶—p•Ï”“o˜^
	void SetupSerialization(JsonSerializer* serializer)override;

public:
	//“o˜^Ï‚İ‚Ì”»’è‚©Šm”F
	bool TryRegisterHit(uint32_t attack_id);

public:
	//UŒ‚—Í‚Ìæ“¾
	float GetAttackPower()const { return attack_power; }

	//UŒ‚—Í‚Ìİ’è
	void SetAttackPower(float power) { attack_power = power; }

private:
	std::unique_ptr<AttackHitRegistry> attack_hit_register;	//ÚG‚µ‚½UŒ‚‚Ì“o˜^

private:
	float attack_power;						//UŒ‚—Í
	std::vector<uint32_t> current_hit_ids;	//¡‰ñ‚ÌÚGIDƒŠƒXƒg
	std::vector<uint32_t> previous_hit_ids;	//‘O‰ñ‚ÌÚGIDƒŠƒXƒg
};
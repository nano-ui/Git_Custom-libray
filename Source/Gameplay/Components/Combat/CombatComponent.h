#pragma once
#include "Gameplay\Components\Base\Component.h"
#include "Gameplay\Components\Combat\AttackHitRegistry.h"

#include <vector>
#include <cstdint>
#include <memory>

class JsonSerializer;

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
	//UŒ‚—Í‚Ìæ“¾
	float GetAttackPower()const { return attack_power; }

	//UŒ‚—Í‚Ìİ’è
	void SetAttackPower(float power) { attack_power = power; }

	//AttackHitRegistry‚Ìæ“¾
	std::shared_ptr<AttackHitRegistry> GetAttackHitRegistry();

private:
	std::shared_ptr<AttackHitRegistry> attack_hit_registry;	//ÚG‚µ‚½UŒ‚‚Ì“o˜^

private:
	float attack_power;						//UŒ‚—Í
};
#include "BehaviorTreeNodeRegistrar.h"
#include "NodeCatalog.h"

//コンストラクタ
EditorGraph::BehaviorTreeNodeRegistrar::BehaviorTreeNodeRegistrar() = default;

//デストラクタ
EditorGraph::BehaviorTreeNodeRegistrar::~BehaviorTreeNodeRegistrar() = default;

//登録
void EditorGraph::BehaviorTreeNodeRegistrar::RegisterAll(NodeCatalog& catalog)
{
	RegistrarRootNode(catalog);
	RegistrarCompositeNode(catalog);
	RegistrarActionNode(catalog);
	RegistrarAnimationNode(catalog);
}

//ルートノード登録
void EditorGraph::BehaviorTreeNodeRegistrar::RegistrarRootNode(NodeCatalog& catalog)
{
	NodeDefinition new_root = {};
	new_root.target_graphs = GraphTypeMask::BehaviorTree;
	new_root.pin_rule.max_input_pins = 0;
	new_root.pin_rule.min_input_pins = 0;
	new_root.pin_rule.max_output_pins = 1;
	new_root.pin_rule.min_output_pins = 1;
	new_root.display_name = "Root";
	new_root.type_name = "Root";
	new_root.category = "Root";
	new_root.description = u8"ルートノード";
	catalog.Register(new_root);
}

//中間ノード登録
void EditorGraph::BehaviorTreeNodeRegistrar::RegistrarCompositeNode(NodeCatalog& catalog)
{
	RegistrarSelectorNode(catalog);
	RegisterWeightedNode(catalog);
}

//優先順位ノード登録
void EditorGraph::BehaviorTreeNodeRegistrar::RegistrarSelectorNode(NodeCatalog& catalog)
{
	NodeDefinition new_selector = {};
	int unlimited = new_selector.pin_rule.UnlimitedConnections;
	new_selector.target_graphs = GraphTypeMask::BehaviorTree;
	new_selector.pin_rule.max_input_pins = 1;
	new_selector.pin_rule.min_input_pins = 1;
	new_selector.pin_rule.max_output_pins = unlimited;
	new_selector.pin_rule.min_output_pins = 1;
	new_selector.display_name = "Selector";
	new_selector.type_name = "Selector";
	new_selector.category = "Composite";
	new_selector.description = u8"優先順位ノード";
	catalog.Register(new_selector);
}

//重み付きノード登録
void EditorGraph::BehaviorTreeNodeRegistrar::RegisterWeightedNode(NodeCatalog& catalog)
{
	NodeDefinition new_weight = {};
	int unlimited = new_weight.pin_rule.UnlimitedConnections;
	new_weight.target_graphs = GraphTypeMask::BehaviorTree;
	new_weight.pin_rule.max_input_pins = 1;
	new_weight.pin_rule.min_input_pins = 1;
	new_weight.pin_rule.max_output_pins = unlimited;
	new_weight.pin_rule.min_output_pins = 1;
	new_weight.display_name = "Weighted";
	new_weight.type_name = "Weighted";
	new_weight.category = "Composite";
	new_weight.description = u8"重み付きノード";
	catalog.Register(new_weight);
}

//アクションノード登録
void EditorGraph::BehaviorTreeNodeRegistrar::RegistrarActionNode(NodeCatalog& catalog)
{
	NodeDefinition new_action = {};
	new_action.target_graphs = GraphTypeMask::BehaviorTree;
	new_action.pin_rule.max_input_pins = 1;
	new_action.pin_rule.min_input_pins = 1;
	new_action.pin_rule.max_output_pins = 0;
	new_action.pin_rule.min_output_pins = 0;
	new_action.display_name = "Action";
	new_action.type_name = "Action";
	new_action.category = "Action";
	new_action.description = u8"アクションノード";
	catalog.Register(new_action);
}

//アニメーションノード登録
void EditorGraph::BehaviorTreeNodeRegistrar::RegistrarAnimationNode(NodeCatalog& catalog)
{
	NodeDefinition new_animation = {};
	new_animation.target_graphs = GraphTypeMask::BehaviorTree | GraphTypeMask::StateMachine;
	new_animation.pin_rule.max_input_pins = 1;
	new_animation.pin_rule.min_input_pins = 1;
	new_animation.pin_rule.max_output_pins = 0;
	new_animation.pin_rule.min_output_pins = 0;
	new_animation.default_params[u8"アニメーション名"] = "";
	new_animation.default_params[u8"ブレンド時間"] = 0.2f;
	new_animation.default_params[u8"ルートモーション"] = false;
	new_animation.display_name = "PlayAnimation";
	new_animation.type_name = "Animation";
	new_animation.category = "Animation";
	new_animation.description = u8"アニメーションノード";
	catalog.Register(new_animation);
}

#include "StateMachineNodeRegistrar.h"
#include "NodeCatalog.h"
#include "Editor\StateMachineBehavior\Data\Catalog\StateMachineNodeNames.h"

//コンストラクタ
EditorGraph::StateMachineNodeRegistrar::StateMachineNodeRegistrar() = default;

//デストラクタ
EditorGraph::StateMachineNodeRegistrar::~StateMachineNodeRegistrar() = default;

//登録
void EditorGraph::StateMachineNodeRegistrar::RegisterAll(NodeCatalog& catalog)
{
	RegisterTopNode(catalog);
	RegisterStateNode(catalog);
	RegisterSubStateNode(catalog);
	RegisterEntryExitNode(catalog);
}

//最上位(開始)ノードの登録
void EditorGraph::StateMachineNodeRegistrar::RegisterTopNode(NodeCatalog& catalog)
{
	NodeDefinition new_definition = {};
	//int unlimited = new_definition.pin_rule.UnlimitedConnections;
	new_definition.target_graphs = GraphTypeMask::StateMachine;
	new_definition.pin_rule.max_input_pins = 0;
	new_definition.pin_rule.min_input_pins = 0;
	new_definition.pin_rule.max_output_pins = 0;
	new_definition.pin_rule.min_output_pins = 0;
	new_definition.display_name = StateContainerName;
	new_definition.type_name = StateContainerName;
	new_definition.category = StateContainerName;
	new_definition.description = u8"ステートマシンの最上位の入れ物";
	catalog.Register(new_definition);
}

//ステートノードの登録
void EditorGraph::StateMachineNodeRegistrar::RegisterStateNode(NodeCatalog& catalog)
{
	NodeDefinition new_definition = {};
	int unlimited = new_definition.pin_rule.UnlimitedConnections;
	new_definition.target_graphs = GraphTypeMask::StateMachine;
	new_definition.pin_rule.max_input_pins = unlimited;
	new_definition.pin_rule.min_input_pins = 0;
	new_definition.pin_rule.max_output_pins = unlimited;
	new_definition.pin_rule.min_output_pins = 0;
	new_definition.default_params[u8"ビヘイビアID"] = NodeGraph::InvalidAssetId;
	new_definition.display_name = "NewState";
	new_definition.type_name = "State";
	new_definition.category = "State";
	new_definition.description = u8"ステートノード";
	catalog.Register(new_definition);
}

//サブステートノードの登録
void EditorGraph::StateMachineNodeRegistrar::RegisterSubStateNode(NodeCatalog& catalog)
{
	NodeDefinition new_definition = {};
	int unlimited = new_definition.pin_rule.UnlimitedConnections;
	new_definition.target_graphs = GraphTypeMask::StateMachine;
	new_definition.pin_rule.max_input_pins = unlimited;
	new_definition.pin_rule.min_input_pins = 0;
	new_definition.pin_rule.max_output_pins = unlimited;
	new_definition.pin_rule.min_output_pins = 0;
	new_definition.default_params[u8"ビヘイビアID"] = NodeGraph::InvalidAssetId;
	new_definition.display_name = "NewSubState";
	new_definition.type_name = "SubState";
	new_definition.category = "SubState";
	new_definition.description = u8"サブステートノード";
	catalog.Register(new_definition);
}

//入退出ノードの登録
void EditorGraph::StateMachineNodeRegistrar::RegisterEntryExitNode(NodeCatalog& catalog)
{
	NodeDefinition new_entry = {};
	new_entry.target_graphs = GraphTypeMask::StateMachine;
	new_entry.pin_rule.min_input_pins = 0;
	new_entry.pin_rule.max_input_pins = 0;
	new_entry.pin_rule.min_output_pins = 1;
	new_entry.pin_rule.max_output_pins = 1;
	new_entry.display_name = "Entry";
	new_entry.type_name = "Entry";
	new_entry.category = "Entry";
	new_entry.description = u8"入口ノード";
	catalog.Register(new_entry);

	NodeDefinition new_exit = {};
	int unlimited = new_exit.pin_rule.UnlimitedConnections;
	new_exit.target_graphs = GraphTypeMask::StateMachine;
	new_exit.pin_rule.min_input_pins = 1;
	new_exit.pin_rule.max_input_pins = unlimited;
	new_exit.pin_rule.min_output_pins = 0;
	new_exit.pin_rule.max_output_pins = 0;
	new_exit.display_name = "Exit";
	new_exit.type_name = "Exit";
	new_exit.category = "Exit";
	new_exit.description = u8"出口ノード";
	catalog.Register(new_exit);
}

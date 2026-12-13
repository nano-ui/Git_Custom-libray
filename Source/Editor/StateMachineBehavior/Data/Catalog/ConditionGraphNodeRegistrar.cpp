#include "ConditionGraphNodeRegistrar.h"
#include "NodeCatalog.h"

//ÉRÉìÉXÉgÉâÉNÉ^
EditorGraph::ConditionGraphNodeRegistrar::ConditionGraphNodeRegistrar() = default;

//ÉfÉXÉgÉâÉNÉ^
EditorGraph::ConditionGraphNodeRegistrar::~ConditionGraphNodeRegistrar() = default;

//ìoò^
void EditorGraph::ConditionGraphNodeRegistrar::RegisterAll(NodeCatalog& catalog)
{
	RegisterBaseCondition(catalog);
	RegisterTypeNodes(catalog);
	RegisterCompartNodes(catalog);
	RegisterJudgmentNodes(catalog);
}

//äÓñ{èåèìoò^
void EditorGraph::ConditionGraphNodeRegistrar::RegisterBaseCondition(NodeCatalog& catalog)
{
	RegisterResult(catalog);
	RegisterAnd(catalog);
	RegisterOR(catalog);
	RegisterNot(catalog);
}

//ResultÉmÅ[Éhìoò^
void EditorGraph::ConditionGraphNodeRegistrar::RegisterResult(NodeCatalog& catalog)
{
	NodeDefinition new_result = {};
	new_result.target_graphs = GraphTypeMask::ConditionGraph;
	new_result.type_name = "Result";
	new_result.display_name = "Result";
	new_result.category = "BaseCondition";
	new_result.description = u8"èoóÕåãâ ";
	new_result.pin_rule.max_input_pins = 1;
	new_result.pin_rule.min_input_pins = 1;
	new_result.pin_rule.max_output_pins = 0;
	new_result.pin_rule.min_output_pins = 0;
	catalog.Register(new_result);
}

//ANDÉmÅ[Éhìoò^
void EditorGraph::ConditionGraphNodeRegistrar::RegisterAnd(NodeCatalog& catalog)
{
	NodeDefinition new_and_node = {};
	int unlimited = new_and_node.pin_rule.UnlimitedConnections;
	new_and_node.target_graphs = GraphTypeMask::ConditionGraph;
	new_and_node.type_name = "AND";
	new_and_node.display_name = "AND";
	new_and_node.category = "BaseCondition";
	new_and_node.description = u8"ANDèåè";
	new_and_node.pin_rule.min_input_pins = 2;
	new_and_node.pin_rule.max_input_pins = unlimited;
	new_and_node.pin_rule.min_output_pins = 1;
	new_and_node.pin_rule.max_output_pins = unlimited;
	catalog.Register(new_and_node);
}

//ORÉmÅ[Éhìoò^
void EditorGraph::ConditionGraphNodeRegistrar::RegisterOR(NodeCatalog& catalog)
{
	NodeDefinition new_or_node = {};
	int unlimited = new_or_node.pin_rule.UnlimitedConnections;
	new_or_node.target_graphs = GraphTypeMask::ConditionGraph;
	new_or_node.type_name = "OR";
	new_or_node.display_name = "OR";
	new_or_node.category = "BaseCondition";
	new_or_node.description = u8"ORèåè";
	new_or_node.pin_rule.min_input_pins = 2;
	new_or_node.pin_rule.max_input_pins = unlimited;
	new_or_node.pin_rule.min_output_pins = 1;
	new_or_node.pin_rule.max_output_pins = unlimited;
	catalog.Register(new_or_node);
}

//NOTÉmÅ[Éhìoò^
void EditorGraph::ConditionGraphNodeRegistrar::RegisterNot(NodeCatalog& catalog)
{
	NodeDefinition new_not_node = {};
	int unlimited = new_not_node.pin_rule.UnlimitedConnections;
	new_not_node.target_graphs = GraphTypeMask::ConditionGraph;
	new_not_node.type_name = "NOT";
	new_not_node.display_name = "NOT";
	new_not_node.category = "BaseCondition";
	new_not_node.description = u8"îΩì]èåè";
	new_not_node.pin_rule.min_input_pins = 1;
	new_not_node.pin_rule.max_input_pins = 1;
	new_not_node.pin_rule.min_output_pins = 1;
	new_not_node.pin_rule.max_output_pins = unlimited;
	catalog.Register(new_not_node);
}

//å^ÉmÅ[Éhìoò^
void EditorGraph::ConditionGraphNodeRegistrar::RegisterTypeNodes(NodeCatalog& catalog)
{
	RegisterTypeInt(catalog);
	RegisterTypeFloat(catalog);
	RegisterTypeBool(catalog);
}

//IntÉmÅ[Éhìoò^
void EditorGraph::ConditionGraphNodeRegistrar::RegisterTypeInt(NodeCatalog& catalog)
{
	NodeDefinition new_difiniton = {};
	new_difiniton.target_graphs = GraphTypeMask::ConditionGraph;
	new_difiniton.category = "Variable";
	new_difiniton.type_name = "Int";
	new_difiniton.display_name = "Int";
	new_difiniton.description = u8"Intå^ÉmÅ[Éh";
	new_difiniton.default_params[u8"ïœêîñº"] = "";
	new_difiniton.default_params[u8"íl"] = 0;
	int unlimited = new_difiniton.pin_rule.UnlimitedConnections;
	new_difiniton.pin_rule.min_input_pins = 0;
	new_difiniton.pin_rule.max_input_pins = 0;
	new_difiniton.pin_rule.min_output_pins = 1;
	new_difiniton.pin_rule.max_output_pins = unlimited;
	catalog.Register(new_difiniton);
}

//Floatå^ÉmÅ[Éhìoò^
void EditorGraph::ConditionGraphNodeRegistrar::RegisterTypeFloat(NodeCatalog& catalog)
{
	NodeDefinition new_difiniton = {};
	new_difiniton.target_graphs = GraphTypeMask::ConditionGraph;
	new_difiniton.category = "Variable";
	new_difiniton.type_name = "Float";
	new_difiniton.display_name = "Float";
	new_difiniton.description = u8"Floatå^ÉmÅ[Éh";
	new_difiniton.default_params[u8"ïœêîñº"] = "";
	new_difiniton.default_params[u8"íl"] = 0.0f;
	int unlimited = new_difiniton.pin_rule.UnlimitedConnections;
	new_difiniton.pin_rule.min_input_pins = 0;
	new_difiniton.pin_rule.max_input_pins = 0;
	new_difiniton.pin_rule.min_output_pins = 1;
	new_difiniton.pin_rule.max_output_pins = unlimited;
	catalog.Register(new_difiniton);
}

//Boolå^ÉmÅ[Éhìoò^
void EditorGraph::ConditionGraphNodeRegistrar::RegisterTypeBool(NodeCatalog& catalog)
{
	NodeDefinition new_difiniton = {};
	new_difiniton.target_graphs = GraphTypeMask::ConditionGraph;
	new_difiniton.category = "Variable";
	new_difiniton.type_name = "Bool";
	new_difiniton.display_name = "Bool";
	new_difiniton.description = u8"Boolå^ÉmÅ[Éh";
	new_difiniton.default_params[u8"ïœêîñº"] = "";
	new_difiniton.default_params[u8"íl"] = false;
	int unlimited = new_difiniton.pin_rule.UnlimitedConnections;
	new_difiniton.pin_rule.min_input_pins = 0;
	new_difiniton.pin_rule.max_input_pins = 0;
	new_difiniton.pin_rule.min_output_pins = 1;
	new_difiniton.pin_rule.max_output_pins = unlimited;
	catalog.Register(new_difiniton);
}

//î‰ärââéZéqÉmÅ[Éhìoò^
void EditorGraph::ConditionGraphNodeRegistrar::RegisterCompartNodes(NodeCatalog& catalog)
{
	NodeDefinition new_difiniton = {};
	new_difiniton.target_graphs = GraphTypeMask::ConditionGraph;
	new_difiniton.category = "Compare";
	new_difiniton.type_name = "Compare";
	new_difiniton.display_name = "Compare";
	new_difiniton.description = u8"î‰ärââéZéqÉmÅ[Éh";
	new_difiniton.default_params[u8"î‰ärââéZéq"] = "==";
	int unlimited = new_difiniton.pin_rule.UnlimitedConnections;
	new_difiniton.pin_rule.min_input_pins = 2;
	new_difiniton.pin_rule.max_input_pins = 2;
	new_difiniton.pin_rule.min_output_pins = 1;
	new_difiniton.pin_rule.max_output_pins = unlimited;
	catalog.Register(new_difiniton);
}

//îªíËÉmÅ[Éhìoò^
void EditorGraph::ConditionGraphNodeRegistrar::RegisterJudgmentNodes(NodeCatalog& catalog)
{
	RegisterDistanceJudgment(catalog);
	RegisterRatioJudgment(catalog);
}

//ãóó£îªíËÉmÅ[Éhìoò^
void EditorGraph::ConditionGraphNodeRegistrar::RegisterDistanceJudgment(NodeCatalog& catalog)
{
	NodeDefinition new_distance_node = {};
	new_distance_node.target_graphs = GraphTypeMask::ConditionGraph;
	new_distance_node.category = "JudgmentCondition";
	new_distance_node.type_name = "DistanceJudgment";
	new_distance_node.display_name = "DistanceJudgment";
	new_distance_node.description = u8"ãóó£îªíË";
	int unlimited = new_distance_node.pin_rule.UnlimitedConnections;
	new_distance_node.pin_rule.min_input_pins = 1;
	new_distance_node.pin_rule.max_input_pins = 2;
	new_distance_node.pin_rule.min_output_pins = 1;
	new_distance_node.pin_rule.max_output_pins = unlimited;
	catalog.Register(new_distance_node);
}

//äÑçáîªíËÉmÅ[Éhìoò^
void EditorGraph::ConditionGraphNodeRegistrar::RegisterRatioJudgment(NodeCatalog& catalog)
{
	NodeDefinition new_difiniton = {};
	new_difiniton.target_graphs = GraphTypeMask::ConditionGraph;
	new_difiniton.category = "JudgmentCondition";
	new_difiniton.type_name = "RatioJudgment";
	new_difiniton.display_name = "RatioJudgment";
	new_difiniton.description = u8"äÑçáîªíË";
	int unlimited = new_difiniton.pin_rule.UnlimitedConnections;
	new_difiniton.pin_rule.min_input_pins = 1;
	new_difiniton.pin_rule.max_input_pins = 2;
	new_difiniton.pin_rule.min_output_pins = 1;
	new_difiniton.pin_rule.max_output_pins = unlimited;
	catalog.Register(new_difiniton);
}


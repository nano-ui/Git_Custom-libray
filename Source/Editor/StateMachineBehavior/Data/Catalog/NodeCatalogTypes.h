#pragma once
#include "Editor\NodeGraph\Data\NodeGraphIdTypes.h"
#include "Editor\NodeGraph\Data\NodeGraphParamTypes.h"
#include "Editor\StateMachineBehavior\Data\Document\GraphTypes.h"
#include <string>

namespace EditorGraph
{
	//接続制約情報
	struct NodePinRule
	{
		static constexpr int UnlimitedConnections = -1;	//接続無制限値
		int min_input_pins;		//最小入力ピン数
		int max_input_pins;		//最大入力ピン数
		int min_output_pins;	//最小出力ピン数
		int max_output_pins;	//最大出力ピン数

		NodePinRule()
		{
			min_input_pins = 0;
			max_input_pins = UnlimitedConnections;
			min_output_pins = 0;
			max_output_pins = UnlimitedConnections;
		}
	};


	//ノード定義情報
	struct NodeDefinition
	{
		NodeGraph::NodeTypeId type_id;			//識別ID
		std::string type_name;					//識別名
		std::string display_name;				//表示名
		std::string category;					//メニュー階層
		std::string description;				//説明文
		GraphType target_graph;					//対象のグラフ種類
		NodePinRule pin_rule;					//ピンの最小・最大数
		NodeGraph::ParamMap default_params;				//初期パラメータ

		NodeDefinition()
		{
			type_id = 0;
			type_name = "";
			display_name = "";
			category = "";
			description = "";
			target_graph = EditorGraph::GraphType::StateMachine;
			pin_rule = {};
			default_params = {};
		}
	};
}
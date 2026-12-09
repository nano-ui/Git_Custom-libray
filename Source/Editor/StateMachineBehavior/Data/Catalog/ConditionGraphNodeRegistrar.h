#pragma once

namespace EditorGraph
{
	class NodeCatalog;

	class ConditionGraphNodeRegistrar
	{
	public:
		//ƒRƒ“ƒXƒgƒ‰ƒNƒ^
		ConditionGraphNodeRegistrar();

		//ƒfƒXƒgƒ‰ƒNƒ^
		~ConditionGraphNodeRegistrar();

		//“o˜^
		static void RegisterAll(NodeCatalog& catalog);

	private:
		//Šî–{ðŒ“o˜^
		static void RegisterBaseCondition(NodeCatalog& catalog);

		//Resultƒm[ƒh“o˜^
		static void RegisterResult(NodeCatalog& catalog);

		//ANDƒm[ƒh“o˜^
		static void RegisterAnd(NodeCatalog& catalog);

		//ORƒm[ƒh“o˜^
		static void RegisterOR(NodeCatalog& catalog);

		//NOTƒm[ƒh“o˜^
		static void RegisterNot(NodeCatalog& catalog);

	private:
		//Œ^ƒm[ƒh“o˜^
		static void RegisterTypeNodes(NodeCatalog& catalog);

		//Intƒm[ƒh“o˜^
		static void RegisterTypeInt(NodeCatalog& catalog);

		//FloatŒ^ƒm[ƒh“o˜^
		static void RegisterTypeFloat(NodeCatalog& catalog);

		//BoolŒ^ƒm[ƒh“o˜^
		static void RegisterTypeBool(NodeCatalog& catalog);

	private:
		//”äŠr‰‰ŽZŽqƒm[ƒh“o˜^
		static void RegisterCompartNodes(NodeCatalog& catalog);

		//”äŠr‰‰ŽZŽq
		//enum class CompareOperator
		//{
		//	Equal,			//“™‚µ‚¢(==)
		//	NotEqual,		//“™‚µ‚­‚È‚¢(!=)
		//	Greater,		//‚æ‚è‘å‚«‚¢(>)
		//	Less,			//–¢–ž(<)
		//	GreaterEqual,	//ˆÈã(>=)
		//	LessEqual,		//ˆÈ‰º(<=)
		//};

	private:
		//”»’èƒm[ƒh“o˜^
		static void RegisterJudgmentNodes(NodeCatalog& catalog);


		//‹——£”»’èƒm[ƒh“o˜^
		static void RegisterDistanceJudgment(NodeCatalog& catalog);

		//Š„‡”»’èƒm[ƒh“o˜^
		static void RegisterRatioJudgment(NodeCatalog& catalog);

	};
}

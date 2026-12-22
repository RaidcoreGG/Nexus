///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Notifier.cpp
/// Description  :  Base classes for strongly typed engine notifications.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Notifier.h"

#include <cassert>
#include <unordered_map>
#include <unordered_set>

#include "Core/Logging/LogApi.h"

namespace Raidcore::Engine
{
	constexpr const char* CH_NOTIFIER = "Notifier";

	enum class EVisitState
	{
		None,
		Visiting,
		Visited
	};

	struct Vertex_t
	{
		std::vector<size_t>          Nodes;
		std::vector<std::type_index> Predecessors;
		EVisitState                  State = EVisitState::None;
	};

	using Graph_t = std::unordered_map<std::type_index, Vertex_t>;

	static void Visit(Graph_t& aGraph, std::type_index aType, std::vector<size_t>& aOrder)
	{
		Vertex_t& vertex = aGraph[aType];

		if (vertex.State == EVisitState::Visited)
		{
			return;
		}

		if (vertex.State == EVisitState::Visiting)
		{
			Core::LogCritical(CH_NOTIFIER, "Subscriber dependency cycle at %s.", aType.name());
			assert(false && "Subscriber dependency cycle.");
			return;
		}

		vertex.State = EVisitState::Visiting;

		for (std::type_index predecessor : vertex.Predecessors)
		{
			Visit(aGraph, predecessor, aOrder);
		}

		vertex.State = EVisitState::Visited;
		aOrder.insert(aOrder.end(), vertex.Nodes.begin(), vertex.Nodes.end());
	}

	static Graph_t BuildGraph(const std::vector<NotifyNode_t>& aNodes)
	{
		Graph_t graph;

		for (size_t i = 0; i < aNodes.size(); i++)
		{
			const NotifyNode_t& node = aNodes[i];

			Vertex_t& vertex = graph[node.Type];
			vertex.Nodes.push_back(i);

			for (const std::type_info* predecessor : node.After)
			{
				vertex.Predecessors.push_back(*predecessor);
			}

			for (const std::type_info* successor : node.Before)
			{
				graph[*successor].Predecessors.push_back(node.Type);
			}
		}

		return graph;
	}

	static bool DependsOn(const Graph_t& aGraph, std::type_index aType, std::type_index aTarget, std::unordered_set<std::type_index>& aVisited)
	{
		auto it = aGraph.find(aType);

		if (it == aGraph.end() || !aVisited.insert(aType).second)
		{
			return false;
		}

		for (std::type_index predecessor : it->second.Predecessors)
		{
			if (predecessor == aTarget || DependsOn(aGraph, predecessor, aTarget, aVisited))
			{
				return true;
			}
		}

		return false;
	}

	static std::string GetMissing(const std::vector<NotifyNode_t>& aNodes)
	{
		std::unordered_set<std::type_index> known;

		for (const NotifyNode_t& node : aNodes)
		{
			known.insert(node.Type);
		}

		std::string text;

		for (const NotifyNode_t& node : aNodes)
		{
			for (const std::vector<const std::type_info*>* types : { &node.After, &node.Before })
			{
				for (const std::type_info* type : *types)
				{
					if (!known.insert(*type).second) { continue; }

					text += text.empty() ? "" : ", ";
					text += Diagnostics::GetTypeName(*type);
				}
			}
		}

		return text;
	}

	/* Registries are statics and never leave the list. */
	static std::mutex s_RegistriesMutex;
	static std::vector<CNotifyRegistryBase*> s_Registries;

	CNotifyRegistryBase::CNotifyRegistryBase(std::string aName)
		: Name(std::move(aName))
	{
		const std::lock_guard<std::mutex> lock(s_RegistriesMutex);
		s_Registries.push_back(this);
	}

	void LogNotifyOrder()
	{
		std::vector<CNotifyRegistryBase*> registries;

		/* Not held below: a registry can be created while another one is locked. */
		{
			const std::lock_guard<std::mutex> lock(s_RegistriesMutex);
			registries = s_Registries;
		}

		for (CNotifyRegistryBase* registry : registries)
		{
			const std::lock_guard<std::recursive_mutex> lock(registry->Mutex);

			const std::vector<NotifyNode_t>& nodes = registry->Nodes;

			const std::string missing = GetMissing(nodes);

			if (nodes.size() < 2 && missing.empty()) { continue; }

			const Graph_t graph = BuildGraph(nodes);

			std::string text;
			const NotifyNode_t* previous = nullptr;

			for (size_t index : SortNotifyNodes(nodes))
			{
				const NotifyNode_t& node = nodes[index];

				if (previous)
				{
					std::unordered_set<std::type_index> visited;
					text += DependsOn(graph, node.Type, previous->Type, visited) ? " > " : ", ";
				}

				text += node.Name;
				previous = &node;
			}

			if (!missing.empty())
			{
				text += " (not attached: " + missing + ")";
			}

			Core::LogInfo(CH_NOTIFIER, "%s: %s", registry->Name.c_str(), text.c_str());
		}
	}

	std::vector<size_t> SortNotifyNodes(const std::vector<NotifyNode_t>& aNodes)
	{
		Graph_t graph = BuildGraph(aNodes);

		std::vector<size_t> order;
		order.reserve(aNodes.size());

		for (const NotifyNode_t& node : aNodes)
		{
			Visit(graph, node.Type, order);
		}

		return order;
	}
}

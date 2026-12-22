///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Notifier.h
/// Description  :  Base classes for strongly typed engine notifications.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <memory>
#include <mutex>
#include <string>
#include <type_traits>
#include <typeindex>
#include <typeinfo>
#include <utility>
#include <vector>

#include "Engine/Diagnostics/Profiler.h"
#include "Engine/Diagnostics/ProfileNames.h"

namespace Raidcore::Engine
{
	///----------------------------------------------------------------------------------------------------
	/// NOTIFY_CONSUMED:
	/// 	Returned by a subscriber to stop propagation. Any other value passes the notification on.
	///----------------------------------------------------------------------------------------------------
#define NOTIFY_CONSUMED 0

	///----------------------------------------------------------------------------------------------------
	/// NotifyAfter Struct
	/// 	Passed to Attach: the subscriber runs after every subscriber of these types.
	///----------------------------------------------------------------------------------------------------
	template<typename... TSubscribers>
	struct NotifyAfter {};

	///----------------------------------------------------------------------------------------------------
	/// NotifyBefore Struct
	/// 	Passed to Attach: the subscriber runs before every subscriber of these types.
	///----------------------------------------------------------------------------------------------------
	template<typename... TSubscribers>
	struct NotifyBefore {};

	///----------------------------------------------------------------------------------------------------
	/// NotifyNode_t Struct
	/// 	A subscriber in the dependency graph: its type and the types it runs after and before.
	///----------------------------------------------------------------------------------------------------
	struct NotifyNode_t
	{
		std::type_index                    Type;
		std::vector<const std::type_info*> After;
		std::vector<const std::type_info*> Before;
		std::string                        Name;
	};

	///----------------------------------------------------------------------------------------------------
	/// SortNotifyNodes:
	/// 	Returns the indices of aNodes in dependency order, otherwise in the given order. Types without
	/// 	a node still connect the nodes that name them. A dependency cycle asserts.
	///----------------------------------------------------------------------------------------------------
	std::vector<size_t> SortNotifyNodes(const std::vector<NotifyNode_t>& aNodes);

	///----------------------------------------------------------------------------------------------------
	/// LogNotifyOrder:
	/// 	Logs the order of every notification with several subscribers. ">" separates neighbors that
	/// 	depend on each other, "," neighbors that are only in attach order. Subscribers that are named
	/// 	as a dependency but not attached are listed too, also for a single subscriber.
	///----------------------------------------------------------------------------------------------------
	void LogNotifyOrder();

	///----------------------------------------------------------------------------------------------------
	/// CNotifyRegistryBase Class
	/// 	The part of a registry that does not depend on its notify interface. Known to LogNotifyOrder.
	///----------------------------------------------------------------------------------------------------
	class CNotifyRegistryBase
	{
		protected:
		explicit CNotifyRegistryBase(std::string aName);
		~CNotifyRegistryBase() = default;

		CNotifyRegistryBase(CNotifyRegistryBase const&) = delete;
		void operator=(CNotifyRegistryBase const&) = delete;

		std::string               Name;
		std::recursive_mutex      Mutex;
		std::vector<NotifyNode_t> Nodes; /* In attach order. */

		private:
		friend void LogNotifyOrder();
	};

	template<typename TNotify>
	class INotifyHandler;

	///----------------------------------------------------------------------------------------------------
	/// NotifyHandlerRegistry Class
	/// 	Attached subscribers of one notify interface, in dependency order.
	///----------------------------------------------------------------------------------------------------
	template<typename TNotify>
	class NotifyHandlerRegistry : private CNotifyRegistryBase
	{
		public:
		struct Entry
		{
			INotifyHandler<TNotify>* Base;
			TNotify*                 Subscriber;
		};

		///----------------------------------------------------------------------------------------------------
		/// View Class
		/// 	Holds the lock while iterating, so detaching on another thread waits for the notification.
		/// 	The lock is recursive and a snapshot is iterated, so subscribers may (de)attach from within.
		///----------------------------------------------------------------------------------------------------
		class View
		{
			public:
			View(NotifyHandlerRegistry& aRegistry)
				: Lock(aRegistry.Mutex)
				, Entries(aRegistry.Entries)
			{}

			auto begin() const { return this->Entries->begin(); }
			auto end() const { return this->Entries->end(); }

			private:
			std::unique_lock<std::recursive_mutex>    Lock;
			std::shared_ptr<const std::vector<Entry>> Entries;
		};

		static NotifyHandlerRegistry& Get()
		{
			static NotifyHandlerRegistry s_Registry{};
			return s_Registry;
		}

		void Add(INotifyHandler<TNotify>* aBase, TNotify* aSubscriber, std::vector<const std::type_info*> aAfter, std::vector<const std::type_info*> aBefore)
		{
			const std::lock_guard<std::recursive_mutex> lock(this->Mutex);

			this->Attached.push_back(Entry{ aBase, aSubscriber });
			this->Nodes.push_back(NotifyNode_t{ typeid(*aSubscriber), std::move(aAfter), std::move(aBefore), Diagnostics::GetTypeName(*aSubscriber) });

			std::shared_ptr<std::vector<Entry>> entries = std::make_shared<std::vector<Entry>>();
			entries->reserve(this->Attached.size());

			for (size_t index : SortNotifyNodes(this->Nodes))
			{
				entries->push_back(this->Attached[index]);
			}

			this->Entries = entries;
		}

		void Remove(INotifyHandler<TNotify>* aBase)
		{
			const std::lock_guard<std::recursive_mutex> lock(this->Mutex);

			for (size_t i = this->Attached.size(); i-- > 0;)
			{
				if (this->Attached[i].Base == aBase)
				{
					this->Attached.erase(this->Attached.begin() + i);
					this->Nodes.erase(this->Nodes.begin() + i);
				}
			}

			std::shared_ptr<std::vector<Entry>> entries = std::make_shared<std::vector<Entry>>(*this->Entries);

			std::erase_if(*entries, [aBase](const Entry& aEntry)
			{
				return aEntry.Base == aBase;
			});

			this->Entries = entries;
		}

		bool Contains(INotifyHandler<TNotify>* aBase)
		{
			const std::lock_guard<std::recursive_mutex> lock(this->Mutex);

			return std::any_of(this->Entries->begin(), this->Entries->end(), [aBase](const Entry& aEntry)
			{
				return aEntry.Base == aBase;
			});
		}

		private:
		NotifyHandlerRegistry()
			: CNotifyRegistryBase(Diagnostics::GetTypeName(typeid(TNotify)))
		{}

		std::vector<Entry>                        Attached; /* Parallel to Nodes. */
		std::shared_ptr<const std::vector<Entry>> Entries = std::make_shared<const std::vector<Entry>>();
	};

	///----------------------------------------------------------------------------------------------------
	/// INotifyHandler Class
	/// 	Subscriber base. The subscriber decides when it receives notifications.
	///----------------------------------------------------------------------------------------------------
	template<typename TNotify>
	class INotifyHandler
	{
		protected:
		INotifyHandler() = default;

		~INotifyHandler()
		{
			assert(!NotifyHandlerRegistry<TNotify>::Get().Contains(this) && "Detach before destruction.");
		}

		///----------------------------------------------------------------------------------------------------
		/// Attach:
		/// 	Starts receiving notifications. Call at the end of the subscriber's own constructor.
		/// 	Takes a NotifyAfter and a NotifyBefore, both optional, naming the subscribers it depends on.
		///----------------------------------------------------------------------------------------------------
		template<typename... TOrder>
		void Attach()
		{
			std::vector<const std::type_info*> after;
			std::vector<const std::type_info*> before;

			(INotifyHandler::Collect(TOrder{}, after, before), ...);

			NotifyHandlerRegistry<TNotify>::Get().Add(this, static_cast<TNotify*>(this), std::move(after), std::move(before));
		}

		///----------------------------------------------------------------------------------------------------
		/// Detach:
		/// 	Stops receiving notifications. Waits for notifications running on other threads.
		///----------------------------------------------------------------------------------------------------
		void Detach()
		{
			NotifyHandlerRegistry<TNotify>::Get().Remove(this);
		}

		private:
		template<typename... TSubscribers>
		static void Collect(NotifyAfter<TSubscribers...>, std::vector<const std::type_info*>& aAfter, std::vector<const std::type_info*>&)
		{
			static_assert((std::is_base_of_v<TNotify, TSubscribers> && ...), "NotifyAfter names a type that does not subscribe to this notification.");
			(aAfter.push_back(&typeid(TSubscribers)), ...);
		}

		template<typename... TSubscribers>
		static void Collect(NotifyBefore<TSubscribers...>, std::vector<const std::type_info*>&, std::vector<const std::type_info*>& aBefore)
		{
			static_assert((std::is_base_of_v<TNotify, TSubscribers> && ...), "NotifyBefore names a type that does not subscribe to this notification.");
			(aBefore.push_back(&typeid(TSubscribers)), ...);
		}
	};

	///----------------------------------------------------------------------------------------------------
	/// INotifier Class
	/// 	Source base.
	///----------------------------------------------------------------------------------------------------
	template<typename TNotify>
	class INotifier
	{
		protected:
		///----------------------------------------------------------------------------------------------------
		/// Subscribers:
		/// 	Attached subscribers in dependency order. Keep the view only for the duration of one notification.
		///----------------------------------------------------------------------------------------------------
		typename NotifyHandlerRegistry<TNotify>::View Subscribers() const
		{
			return typename NotifyHandlerRegistry<TNotify>::View(NotifyHandlerRegistry<TNotify>::Get());
		}
	};
}

///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ComponentRegistry.h
/// Description  :  Contains the registry that creates the runtime's components in dependency order.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <atomic>
#include <cassert>
#include <cstddef>
#include <functional>
#include <memory>
#include <typeinfo>
#include <unordered_map>
#include <vector>

namespace Raidcore::Engine
{
	class CComponentRegistry;

	///----------------------------------------------------------------------------------------------------
	/// CResolver Class
	/// 	Passed to a component's factory to get the components it needs.
	///----------------------------------------------------------------------------------------------------
	class CResolver
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// Get:
		/// 	Returns the component, created first if it was not yet.
		///----------------------------------------------------------------------------------------------------
		template<typename T>
		T* Get();

		private:
		friend class CComponentRegistry;

		explicit CResolver(CComponentRegistry& aRegistry)
			: Registry(aRegistry)
		{}

		CComponentRegistry& Registry;
	};

	///----------------------------------------------------------------------------------------------------
	/// CComponentRegistry Class
	/// 	Owns the registered components: creates them in dependency order, destroys them in reverse.
	/// 	Knows no specific component; components wait for the environment through notifications.
	///----------------------------------------------------------------------------------------------------
	class CComponentRegistry
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// Factory_t:
		/// 	Builds a component; gets its dependencies through the resolver.
		///----------------------------------------------------------------------------------------------------
		template<typename T>
		using Factory_t = std::function<std::unique_ptr<T>(CResolver&)>;

		CComponentRegistry() = default;
		CComponentRegistry(CComponentRegistry const&) = delete;
		void operator=(CComponentRegistry const&) = delete;

		///----------------------------------------------------------------------------------------------------
		/// dtor
		/// 	Destroys the components in reverse construction order, if Destroy was not called.
		///----------------------------------------------------------------------------------------------------
		~CComponentRegistry();

		///----------------------------------------------------------------------------------------------------
		/// Register:
		/// 	Stores the factory of a component; nothing is created yet. Only before Create, once per type.
		///----------------------------------------------------------------------------------------------------
		template<typename T>
		void Register(Factory_t<T> aFactory)
		{
			assert(this->State.load() == EState::Registering && "Register before Create.");
			assert(aFactory && "Factory is null.");
			assert(!this->Indices.contains(TypeId<T>()) && "Component registered twice.");

			this->Indices.emplace(TypeId<T>(), this->Entries.size());
			this->Entries.push_back(Entry_t{
				typeid(T).name(),
				[factory = std::move(aFactory)](CResolver& aResolver) -> Instance_t
				{
					std::unique_ptr<T> instance = factory(aResolver);
					assert(instance && "Factory returned null.");
					return Instance_t(instance.release(), [](void* aInstance) { delete static_cast<T*>(aInstance); });
				}
			});
		}

		///----------------------------------------------------------------------------------------------------
		/// Create:
		/// 	Creates every component in registration order; a component a factory gets through the
		/// 	resolver is created first. A dependency cycle asserts. Once.
		///----------------------------------------------------------------------------------------------------
		void Create();

		///----------------------------------------------------------------------------------------------------
		/// Get:
		/// 	Returns the component. Only between Create and Destroy; takes no lock, safe from any thread.
		///----------------------------------------------------------------------------------------------------
		template<typename T>
		T* Get() const
		{
			assert(this->State.load() == EState::Created && "Get between Create and Destroy.");

			const Entry_t* entry = this->Find(TypeId<T>());
			return entry ? static_cast<T*>(entry->Instance.get()) : nullptr;
		}

		///----------------------------------------------------------------------------------------------------
		/// Destroy:
		/// 	Destroys every component in exact reverse construction order. Once; nothing before Create.
		///----------------------------------------------------------------------------------------------------
		void Destroy();

		private:
		friend class CResolver;

		///----------------------------------------------------------------------------------------------------
		/// TypeId_t:
		/// 	Identifies a component type, see TypeId.
		///----------------------------------------------------------------------------------------------------
		using TypeId_t   = const void*;

		///----------------------------------------------------------------------------------------------------
		/// Instance_t:
		/// 	Owns a component of any type; the deleter remembers the type to destroy it correctly.
		///----------------------------------------------------------------------------------------------------
		using Instance_t = std::unique_ptr<void, void(*)(void*)>;

		///----------------------------------------------------------------------------------------------------
		/// EState:
		/// 	Lifetime of the registry, guards the order Register, Create, Get, Destroy.
		///----------------------------------------------------------------------------------------------------
		enum class EState
		{
			Registering,
			Creating,
			Created,
			Destroyed
		};

		///----------------------------------------------------------------------------------------------------
		/// EEntryState:
		/// 	Lifetime of one component; Constructing while its factory runs, to detect cycles.
		///----------------------------------------------------------------------------------------------------
		enum class EEntryState
		{
			Registered,
			Constructing,
			Constructed
		};

		///----------------------------------------------------------------------------------------------------
		/// Entry_t:
		/// 	A registered component: its name for logging, its factory and, once created, its instance.
		///----------------------------------------------------------------------------------------------------
		struct Entry_t
		{
			const char*                           Name;
			std::function<Instance_t(CResolver&)> Factory;
			Instance_t                            Instance{ nullptr, nullptr };
			EEntryState                           State = EEntryState::Registered;
		};

		///----------------------------------------------------------------------------------------------------
		/// TypeId:
		/// 	Returns a unique id per type: the address of a static that exists once for every T.
		///----------------------------------------------------------------------------------------------------
		template<typename T>
		static TypeId_t TypeId()
		{
			static const char s_Id{};
			return &s_Id;
		}

		///----------------------------------------------------------------------------------------------------
		/// Find:
		/// 	Returns the entry of a type, null if it was not registered.
		///----------------------------------------------------------------------------------------------------
		const Entry_t* Find(TypeId_t aType) const;

		///----------------------------------------------------------------------------------------------------
		/// Resolve:
		/// 	Returns the instance of a type for a factory, constructing it first if needed.
		///----------------------------------------------------------------------------------------------------
		void* Resolve(TypeId_t aType);

		///----------------------------------------------------------------------------------------------------
		/// Construct:
		/// 	Runs the factory of an entry unless it is built, and records the construction order.
		///----------------------------------------------------------------------------------------------------
		void Construct(size_t aIndex);

		std::atomic<EState>                  State = EState::Registering;
		std::vector<Entry_t>                 Entries; /* In registration order.               */
		std::unordered_map<TypeId_t, size_t> Indices; /* Type to its index in Entries.        */
		std::vector<size_t>                  Order;   /* Entry indices in construction order. */
	};

	template<typename T>
	T* CResolver::Get()
	{
		return static_cast<T*>(this->Registry.Resolve(CComponentRegistry::TypeId<T>()));
	}
}

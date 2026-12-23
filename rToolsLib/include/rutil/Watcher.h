#pragma once

#include "types.h"

#include <memory>
#include <list>

namespace rutil
{
	template <typename T>
	class Watcher
	{
		std::list<std::weak_ptr<T>> _watchers;

	public:
		~Watcher( ) = default;
		Watcher( )  = default;

		NONCOPYABLE(Watcher);
		NONMOVABLE(Watcher);

		void clear() { _watchers.clear(); }

		void add(std::weak_ptr<T>);
		void del(std::weak_ptr<T>);

		template <typename... Args>
		void callback(void ( T::*call )( Args... ), Args... args);
	};

	template <typename T>
	void Watcher<T>::add(std::weak_ptr<T> watcher)
	{
		if (watcher.lock( ))
			_watchers.push_back(watcher);
	}

	template <typename T>
	void Watcher<T>::del(std::weak_ptr<T> watcher)
	{
		if ( !watcher.lock( ) )
			return;

		auto it = std::find_if(_watchers.begin( ), _watchers.end( ), [watcher](std::weak_ptr<T> awatcher)
		{
			if (auto sharedCallBack = awatcher.lock( ))
				return sharedCallBack.get( ) == watcher.lock( ).get( );

			return false;
		});

		if ( it != _watchers.end( ) )
			_watchers.erase( it );
	}

	template <typename T>
	template <typename... Args>
	void Watcher<T>::callback(void ( T::*call )( Args... ), Args... args)
	{
		for ( auto & watcher : _watchers )
			if ( auto callBack = watcher.lock() )
				( callBack.get( )->*call )( args... );
	}
}
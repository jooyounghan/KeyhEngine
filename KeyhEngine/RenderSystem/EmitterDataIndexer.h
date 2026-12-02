#pragma once

namespace keyh
{
	class EmitterData;

	class EmitterDataIndexer
	{
	public:
		EmitterDataIndexer();
		~EmitterDataIndexer() = default;

	private:
		Mutex _mutex;
		Queue<uint32>       _emitterDataIndexQueue;
	
	public:
		void allocateEmitterData(EmitterData* emitterData);
		void deallocateEmitterData(EmitterData* emitterData);
	};
}


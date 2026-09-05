#include "CommonBasePch.h"
#include "DynamicBuffer.h"

namespace keyh
{
	template<typename T>
	void DynamicBuffer<T>::allocateInner(size_t size)
	{
		T* newBuffer = new T[size];
		const size_t copyCount = (_offset < size) ? _offset : (size - 1);
		if (_buffer != nullptr && copyCount > 0)
			memcpy(static_cast<void*>(newBuffer), static_cast<void*>(_buffer), copyCount * sizeof(T));
		if (_buffer != nullptr)
			delete[] _buffer;
		_capacity = size;
		_buffer = newBuffer;
		if (_offset >= _capacity)
			_offset = _capacity - 1;
		_buffer[_offset] = T();
	}	

	template<typename T>
	void DynamicBuffer<T>::allocate(size_t capacity)
	{
		if (capacity <= _capacity)
			return;
		
		allocateInner(capacity);
	}

	template<typename T>
	void DynamicBuffer<T>::shrinkToFit()
	{
		if (_offset == _capacity)
			return;

		allocateInner(_offset + 1);
	}

	template<typename T>
	void DynamicBuffer<T>::writeBytes(const void* input, size_t size)
	{
		if (size == 0)
			return;

		KEYH_ASSERT_DEV(size % sizeof(T) == 0, "Size must be a multiple of element size");

		const size_t requiredCapacity = _offset + (size / sizeof(T)) + 1;
		if (requiredCapacity > _capacity)
		{
			size_t newCapacity = (_capacity > 0) ? _capacity : 1;
			while (newCapacity < requiredCapacity)
				newCapacity *= MemoryUtil::kCapacityGrowthFactor;
			allocate(newCapacity);
		}

		Base::writeBytes(input, size);
	}

	template<typename T>
	void DynamicBuffer<T>::resetImpl()
	{
		if (_buffer)
		{
			delete[] _buffer;
			_buffer = nullptr;
		}
	}

	template class DynamicBuffer<char>;
	template class DynamicBuffer<wchar_t>;
}
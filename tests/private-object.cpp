#include <com/core.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <thread>
#include <type_traits>

namespace nt_test
{
	struct IValue : cw32::nt::IObject
	{
		virtual int Value() noexcept = 0;
	};

	struct IIdentity : cw32::nt::IObject
	{
		virtual int Identity() noexcept = 0;
	};

	class ValueObject : public cw32::nt::Implement<ValueObject, cw32::nt::Chain<IValue>, IIdentity>
	{
	public:
		int Value() noexcept override { return 42; }
		int Identity() noexcept override { return 7; }
	};
}

static_assert(!std::is_base_of_v<cw32::nt::IWeakReferenceSource,
	 cw32::nt::WeakHeapObject<nt_test::ValueObject>>);

int main()
{
	auto object = cw32::nt::make_weak<nt_test::ValueObject>();
	auto weak = cw32::nt::downgrade(static_cast<nt_test::IValue*>(object.get()));
	auto value = weak.lock();
	if (!value || value->Value() != 42)
		return 1;

	void* identity = nullptr;
	if (!value->QueryInterface(cw32::nt::interface_key<nt_test::IIdentity>(), &identity))
		return 2;
	auto* typedIdentity = static_cast<nt_test::IIdentity*>(identity);
	const bool valid = typedIdentity->Identity() == 7;
	typedIdentity->Release();

	void* weakSourceValue = nullptr;
	if (!value->QueryInterface(cw32::nt::interface_key<cw32::nt::IWeakReferenceSource>(), &weakSourceValue))
		return 3;
	auto* weakSource = static_cast<cw32::nt::IWeakReferenceSource*>(weakSourceValue);
	void* canonicalObjectValue = nullptr;
	const bool hasCanonicalObject = weakSource->QueryInterface(
		cw32::nt::interface_key<cw32::nt::IObject>(), &canonicalObjectValue);
	const bool canonicalObjectMatches = hasCanonicalObject && canonicalObjectValue ==
		static_cast<cw32::nt::IObject*>(static_cast<nt_test::IValue*>(object.get()));
	if (canonicalObjectValue)
		static_cast<cw32::nt::IObject*>(canonicalObjectValue)->Release();
	weakSource->Release();
	if (!canonicalObjectMatches)
		return 4;

	value.reset();
	object.reset();
	if (!valid || weak.lock())
		return 5;

	constexpr std::size_t workerCount = 8;
	std::array<std::thread, workerCount> workers;
	std::atomic<std::size_t> ready = 0;
	std::atomic<std::size_t> successfulLocks = 0;
	std::atomic<std::size_t> invalidValues = 0;
	std::atomic<bool> start = false;
	std::atomic<bool> stop = false;
	auto stressObject = cw32::nt::make_weak<nt_test::ValueObject>();
	auto stressWeak = cw32::nt::downgrade(static_cast<nt_test::IValue*>(stressObject.get()));
	for (auto& worker : workers)
	{
		worker = std::thread([&]
		{
			ready.fetch_add(1, std::memory_order_release);
			ready.notify_one();
			start.wait(false, std::memory_order_acquire);
			while (!stop.load(std::memory_order_acquire))
			{
				auto locked = stressWeak.lock();
				if (locked)
				{
					if (locked->Value() != 42)
						invalidValues.fetch_add(1, std::memory_order_relaxed);
					successfulLocks.fetch_add(1, std::memory_order_relaxed);
				}
			}
		});
	}
	while (ready.load(std::memory_order_acquire) != workerCount)
	{
		const auto observed = ready.load(std::memory_order_acquire);
		if (observed != workerCount)
			ready.wait(observed, std::memory_order_acquire);
	}
	start.store(true, std::memory_order_release);
	start.notify_all();
	while (successfulLocks.load(std::memory_order_relaxed) < 10000)
		std::this_thread::yield();
	stressObject.reset();
	stop.store(true, std::memory_order_release);
	for (auto& worker : workers)
		worker.join();
	return invalidValues.load(std::memory_order_relaxed) == 0 && !stressWeak.lock() ? 0 : 6;
}
